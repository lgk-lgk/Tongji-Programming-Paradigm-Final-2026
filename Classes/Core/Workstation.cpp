#include "Core/Workstation.h"

#include "Core/CoreTypes.h"
#include "Core/RecipeBook.h"

#include <stdexcept>

namespace kitchen::core {
namespace {

Item rawIngredient(IngredientKind kind) {
    Item ingredient;
    ingredient.kind = ItemKind::Ingredient;
    ingredient.ingredient = {kind, IngredientState::Raw};
    return ingredient;
}

Item emptyPlate() {
    Item plate;
    plate.kind = ItemKind::Plate;
    return plate;
}

class SupplyStation final : public Workstation {
public:
    SupplyStation(StationPlacement placement, Item supply)
        : Workstation(placement), supply_(std::move(supply)) {}

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (!player.emptyHand()) {
            return ResultCode::HandOccupied;
        }
        player.receive(supply_);
        emit(EventType::ItemTaken, context.now, context.events);
        return ResultCode::Ok;
    }

private:
    const Item supply_;
};

class CuttingStation final : public Workstation {
public:
    using Workstation::Workstation;

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (player.emptyHand()) {
            if (item_.kind == ItemKind::None) {
                return ResultCode::StationEmpty;
            }
            if (process_ == ProcessState::Cutting) {
                return ResultCode::Processing;
            }
            process_ = ProcessState::Idle;
            return giveItem(player, context);
        }

        if (item_.kind != ItemKind::None) {
            return ResultCode::StationOccupied;
        }
        if (player.held().kind != ItemKind::Ingredient) {
            return ResultCode::InvalidItem;
        }
        if (player.held().ingredient.state != IngredientState::Raw) {
            return ResultCode::InvalidIngredientState;
        }
        takeItem(player, context);
        startedAt_ = context.now;
        process_ = ProcessState::Cutting;
        emit(EventType::ProcessingStarted, context.now, context.events);
        return ResultCode::Ok;
    }

    Millis nextBoundary() const override {
        return process_ == ProcessState::Cutting ? boundaryAfter(startedAt_, kCutMs) : kNoBoundary;
    }

    void advanceTo(Millis now, std::vector<GameEvent>& events) override {
        if (process_ == ProcessState::Cutting && now == nextBoundary()) {
            item_.ingredient.state = IngredientState::Chopped;
            process_ = ProcessState::Ready;
            emit(EventType::ProcessingCompleted, now, events);
        }
    }

    StationView snapshot(Millis now) const override {
        auto view = Workstation::snapshot(now);
        view.process = process_;
        if (process_ != ProcessState::Idle) {
            view.processTotalMs = kCutMs;
            view.processElapsedMs = std::min(kCutMs, now - startedAt_);
        }
        return view;
    }

private:
    ProcessState process_ = ProcessState::Idle;
    Millis startedAt_ = 0;
};

class PlatingStation final : public Workstation {
public:
    using Workstation::Workstation;

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (player.emptyHand()) {
            return item_.kind == ItemKind::None ? ResultCode::StationEmpty : giveItem(player, context);
        }

        if (item_.kind == ItemKind::None) {
            return player.held().kind == ItemKind::Plate ? takeItem(player, context) : ResultCode::PlateRequired;
        }
        if (player.held().kind == ItemKind::Plate) {
            return ResultCode::StationOccupied;
        }

        const auto ingredient = player.held().ingredient;
        if (!isFinishedIngredient(ingredient)) {
            return ResultCode::InvalidIngredientState;
        }
        if (!fitsRecipe(item_.plateContents, ingredient)) {
            return ResultCode::InvalidCombination;
        }
        item_.plateContents.push_back(ingredient);
        player.release();
        emit(EventType::IngredientAdded, context.now, context.events);
        return ResultCode::Ok;
    }
};

class ServingStation final : public Workstation {
public:
    using Workstation::Workstation;

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (player.emptyHand()) {
            return ResultCode::EmptyHand;
        }
        if (player.held().kind != ItemKind::Plate) {
            return ResultCode::PlateRequired;
        }
        const auto& plate = player.held().plateContents;
        if (containsBurnt(plate)) {
            return ResultCode::BurntDish;
        }
        const auto* recipe = matchRecipe(plate);
        if (!recipe) {
            return ResultCode::IncompleteDish;
        }
        const auto order = context.orders.serve(recipe->id);
        if (!order) {
            return ResultCode::NoActiveOrder;
        }

        player.release();
        incrementStat(context.stats.score, recipe->baseScore);
        incrementStat(context.stats.servedCount);
        auto event = eventAt(EventType::OrderServed, context.now, placement_.id);
        event.recipe = recipe->id;
        event.orderId = *order;
        event.scoreDelta = recipe->baseScore;
        context.events.push_back(event);
        return ResultCode::Ok;
    }
};

// M1 keeps the reserved station IDs visible while these interactions are in development.
class M2Station final : public Workstation {
public:
    using Workstation::Workstation;
    ResultCode interact(Player&, InteractionContext&) override { return ResultCode::InvalidItem; }
};

} // namespace

Millis Workstation::nextBoundary() const {
    return kNoBoundary;
}

void Workstation::advanceTo(Millis, std::vector<GameEvent>&) {}

StationView Workstation::snapshot(Millis) const {
    StationView view;
    view.id = placement_.id;
    view.kind = placement_.kind;
    view.pos = placement_.pos;
    view.item = item_;
    return view;
}

ResultCode Workstation::giveItem(Player& player, InteractionContext& context) {
    player.receive(std::exchange(item_, Item{}));
    emit(EventType::ItemTaken, context.now, context.events);
    return ResultCode::Ok;
}

ResultCode Workstation::takeItem(Player& player, InteractionContext& context) {
    item_ = player.release();
    emit(EventType::ItemPlaced, context.now, context.events);
    return ResultCode::Ok;
}

void Workstation::emit(EventType type, Millis now, std::vector<GameEvent>& events) const {
    events.push_back(eventAt(type, now, placement_.id));
}

std::unique_ptr<Workstation> makeWorkstation(StationPlacement placement) {
    switch (placement.kind) {
    case StationKind::LettuceSupply:
        return std::make_unique<SupplyStation>(placement, rawIngredient(IngredientKind::Lettuce));
    case StationKind::TomatoSupply:
        return std::make_unique<SupplyStation>(placement, rawIngredient(IngredientKind::Tomato));
    case StationKind::ChickenSupply:
        return std::make_unique<SupplyStation>(placement, rawIngredient(IngredientKind::Chicken));
    case StationKind::PlateSupply:
        return std::make_unique<SupplyStation>(placement, emptyPlate());
    case StationKind::Cutting:
        return std::make_unique<CuttingStation>(placement);
    case StationKind::Plating:
        return std::make_unique<PlatingStation>(placement);
    case StationKind::Serving:
        return std::make_unique<ServingStation>(placement);
    case StationKind::Heating:
    case StationKind::Counter:
    case StationKind::Trash:
        return std::make_unique<M2Station>(placement);
    }
    throw std::logic_error("Unknown station kind in validated map");
}

} // namespace kitchen::core
