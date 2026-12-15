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

class ProcessingStation : public Workstation {
public:
    ResultCode interact(Player& player, InteractionContext& context) final {
        if (player.emptyHand()) {
            if (item_.kind == ItemKind::None) {
                return ResultCode::StationEmpty;
            }
            if (process_ == working_) {
                return ResultCode::Processing;
            }
            process_ = ProcessState::Idle;
            return giveItem(player, context);
        }

        if (item_.kind != ItemKind::None) {
            return ResultCode::StationOccupied;
        }
        if (player.held().kind != ItemKind::Ingredient || !acceptsKind(player.held().ingredient.kind)) {
            return ResultCode::InvalidItem;
        }
        if (player.held().ingredient.state != input_) {
            return ResultCode::InvalidIngredientState;
        }
        takeItem(player, context);
        startedAt_ = context.now;
        process_ = working_;
        emit(EventType::ProcessingStarted, context.now, context.events);
        return ResultCode::Ok;
    }

    Millis nextBoundary() const override {
        return process_ == working_ ? completedAt() : kNoBoundary;
    }

    void advanceTo(Millis now, std::vector<GameEvent>& events) override {
        if (process_ == working_ && now == completedAt()) {
            item_.ingredient.state = output_;
            process_ = ProcessState::Ready;
            emit(EventType::ProcessingCompleted, now, events);
        }
    }

    StationView snapshot(Millis now) const override {
        auto view = Workstation::snapshot(now);
        view.process = process_;
        if (process_ != ProcessState::Idle) {
            view.processTotalMs = duration_;
            view.processElapsedMs = std::min(duration_, now - startedAt_);
        }
        return view;
    }

protected:
    ProcessingStation(StationPlacement placement, ProcessState working, Millis duration,
                      IngredientState input, IngredientState output)
        : Workstation(placement), working_(working), duration_(duration), input_(input), output_(output) {}

    Millis completedAt() const { return boundaryAfter(startedAt_, duration_); }

    ProcessState process_ = ProcessState::Idle;

private:
    virtual bool acceptsKind(IngredientKind kind) const = 0;

    const ProcessState working_;
    const Millis duration_;
    const IngredientState input_;
    const IngredientState output_;
    Millis startedAt_ = 0;
};

class CuttingStation final : public ProcessingStation {
public:
    explicit CuttingStation(StationPlacement placement)
        : ProcessingStation(placement, ProcessState::Cutting, kCutMs,
                            IngredientState::Raw, IngredientState::Chopped) {}

private:
    bool acceptsKind(IngredientKind) const override { return true; }
};

class HeatingStation final : public ProcessingStation {
public:
    explicit HeatingStation(StationPlacement placement)
        : ProcessingStation(placement, ProcessState::Heating, kCookMs,
                            IngredientState::Chopped, IngredientState::Cooked) {}

    Millis nextBoundary() const override {
        return process_ == ProcessState::Ready ? burnAt() : ProcessingStation::nextBoundary();
    }

    void advanceTo(Millis now, std::vector<GameEvent>& events) override {
        if (process_ == ProcessState::Ready && now == burnAt()) {
            process_ = ProcessState::Burnt;
            item_.ingredient.state = IngredientState::Burnt;
            emit(EventType::FoodBurnt, now, events);
            return;
        }
        ProcessingStation::advanceTo(now, events);
    }

    StationView snapshot(Millis now) const override {
        auto view = ProcessingStation::snapshot(now);
        if (process_ == ProcessState::Ready) {
            view.burnRemainingMs = kBurnAfterCookMs - (now - completedAt());
        }
        return view;
    }

private:
    bool acceptsKind(IngredientKind kind) const override { return kind == IngredientKind::Chicken; }
    Millis burnAt() const { return boundaryAfter(completedAt(), kBurnAfterCookMs); }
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

class CounterStation final : public Workstation {
public:
    using Workstation::Workstation;

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (player.emptyHand()) {
            return item_.kind == ItemKind::None ? ResultCode::StationEmpty : giveItem(player, context);
        }
        return item_.kind == ItemKind::None ? takeItem(player, context) : ResultCode::StationOccupied;
    }
};

class TrashStation final : public Workstation {
public:
    using Workstation::Workstation;

    ResultCode interact(Player& player, InteractionContext& context) override {
        if (player.emptyHand()) {
            return ResultCode::EmptyHand;
        }
        player.release();
        emit(EventType::ItemDiscarded, context.now, context.events);
        return ResultCode::Ok;
    }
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
        return std::make_unique<HeatingStation>(placement);
    case StationKind::Counter:
        return std::make_unique<CounterStation>(placement);
    case StationKind::Trash:
        return std::make_unique<TrashStation>(placement);
    }
    throw std::logic_error("Unknown station kind in validated map");
}

} // namespace kitchen::core
