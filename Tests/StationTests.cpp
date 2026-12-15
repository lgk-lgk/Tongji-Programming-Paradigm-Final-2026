#include "CoreTestSupport.h"

namespace kitchen::test {
namespace {

constexpr auto kChicken = IngredientKind::Chicken;
constexpr auto kHeat = StationKind::Heating;
constexpr auto kPlate = StationKind::Plating;
constexpr auto kTrash = StationKind::Trash;
constexpr auto kCounter = StationKind::Counter;

void expectHeat(const IGameSession& game, ProcessState state, IngredientState ingredient,
                Millis progress, Millis untilBurn) {
    const auto heater = station(game.getSnapshot(), kHeat);
    CHECK(heater.item.kind == ItemKind::Ingredient);
    CHECK(same(heater.item.ingredient, {kChicken, ingredient}));
    CHECK(heater.process == state && heater.processElapsedMs == progress);
    CHECK(heater.processTotalMs == kCookMs && heater.burnRemainingMs == untilBurn);
}

} // namespace

void heating() {
    auto game = createGameSession();
    CHECK(game->startLevel(withoutOrders()).code == ResultCode::Ok);
    expectRejected(interactAt(*game, kHeat), ResultCode::StationEmpty);

    use(*game, StationKind::ChickenSupply);
    expectRejected(interactAt(*game, kHeat), ResultCode::InvalidIngredientState);
    CHECK(same(game->getSnapshot().player.held.ingredient, {kChicken, IngredientState::Raw}));
    use(*game, kTrash);

    chop(*game, StationKind::LettuceSupply);
    expectRejected(interactAt(*game, kHeat), ResultCode::InvalidItem);
    use(*game, kTrash);
    use(*game, StationKind::PlateSupply);
    expectRejected(interactAt(*game, kHeat), ResultCode::InvalidItem);
    use(*game, kTrash);

    chop(*game, StationKind::ChickenSupply);
    const auto started = interactAt(*game, kHeat);
    CHECK(started.code == ResultCode::Ok && started.events.size() == 2);
    CHECK(started.events[0].type == EventType::ItemPlaced);
    CHECK(started.events[1].type == EventType::ProcessingStarted);
    const auto placedAt = game->getSnapshot().elapsedMs;
    const auto heaterId = station(game->getSnapshot(), kHeat).id;
    for (const auto& event : started.events) {
        CHECK(event.atMs == placedAt && event.stationId == heaterId);
    }
    expectHeat(*game, ProcessState::Heating, IngredientState::Chopped, 0, 0);
    expectRejected(game->interact(), ResultCode::Processing);
    use(*game, StationKind::TomatoSupply);
    expectRejected(interactAt(*game, kHeat), ResultCode::StationOccupied);
    use(*game, kTrash);
    face(*game, kHeat);

    CHECK(game->update(4999).events.empty());
    expectHeat(*game, ProcessState::Heating, IngredientState::Chopped, 4999, 0);
    const auto cooked = game->update(1);
    CHECK(cooked.events.size() == 1 && cooked.events[0].type == EventType::ProcessingCompleted);
    CHECK(cooked.events[0].atMs == placedAt + 5000 && cooked.events[0].stationId == heaterId);
    expectHeat(*game, ProcessState::Ready, IngredientState::Cooked, 5000, 4000);

    CHECK(game->update(3999).events.empty());
    expectHeat(*game, ProcessState::Ready, IngredientState::Cooked, 5000, 1);
    const auto burnt = game->update(1);
    CHECK(burnt.events.size() == 1 && burnt.events[0].type == EventType::FoodBurnt);
    CHECK(burnt.events[0].atMs == placedAt + 9000 && burnt.events[0].stationId == heaterId);
    expectHeat(*game, ProcessState::Burnt, IngredientState::Burnt, 5000, 0);
}

void cleanup() {
    auto game = createGameSession();
    CHECK(game->startLevel(withoutOrders()).code == ResultCode::Ok);
    expectRejected(interactAt(*game, kCounter), ResultCode::StationEmpty);
    expectRejected(interactAt(*game, kTrash), ResultCode::EmptyHand);

    heatChicken(*game, 0, 9000);
    const auto burnt = game->getSnapshot().player.held;
    CHECK(burnt.kind == ItemKind::Ingredient);
    CHECK(same(burnt.ingredient, {kChicken, IngredientState::Burnt}));
    const auto emptyHeater = station(game->getSnapshot(), kHeat);
    CHECK(emptyHeater.item.kind == ItemKind::None && emptyHeater.process == ProcessState::Idle);
    CHECK(emptyHeater.processElapsedMs == 0 && emptyHeater.processTotalMs == 0);
    CHECK(emptyHeater.burnRemainingMs == 0);

    const auto placed = interactAt(*game, kCounter);
    CHECK(placed.code == ResultCode::Ok && placed.events.size() == 1);
    CHECK(placed.events[0].type == EventType::ItemPlaced);
    use(*game, StationKind::PlateSupply);
    expectRejected(interactAt(*game, kCounter), ResultCode::StationOccupied);
    CHECK(game->getSnapshot().player.held.kind == ItemKind::Plate);
    use(*game, kTrash);
    CHECK(game->update(45000).events.empty());

    const auto waiting = station(game->getSnapshot(), kCounter);
    CHECK(sameItem(waiting.item, burnt) && waiting.process == ProcessState::Idle);
    CHECK(waiting.processElapsedMs == 0 && waiting.processTotalMs == 0 && waiting.burnRemainingMs == 0);
    use(*game, kCounter);
    CHECK(sameItem(game->getSnapshot().player.held, burnt));
    const auto discarded = interactAt(*game, kTrash);
    CHECK(discarded.code == ResultCode::Ok && discarded.events.size() == 1);
    CHECK(discarded.events[0].type == EventType::ItemDiscarded);
    CHECK(discarded.events[0].stationId == station(game->getSnapshot(), kTrash).id);
    CHECK(game->getSnapshot().player.held.kind == ItemKind::None);
    CHECK(station(game->getSnapshot(), kTrash).item.kind == ItemKind::None);

    heatChicken(*game);
    const auto cooked = game->getSnapshot().player.held;
    CHECK(cooked.kind == ItemKind::Ingredient);
    CHECK(same(cooked.ingredient, {kChicken, IngredientState::Cooked}));
    use(*game, kCounter);
    CHECK(game->update(kBurnAfterCookMs + 1).events.empty());
    use(*game, kCounter);
    CHECK(sameItem(game->getSnapshot().player.held, cooked));
    expectRejected(interactAt(*game, kHeat), ResultCode::InvalidIngredientState);
}

void recipesAndPlating() {
    auto game = createGameSession();
    auto level = levelOne();
    level.schedule = {{0, RecipeId::R1, 90000}, {0, RecipeId::R2, 90000}, {0, RecipeId::R3, 90000}};
    CHECK(game->startLevel(level).code == ResultCode::Ok);
    auto recipes = game->getSnapshot().recipes;
    CHECK(recipes.size() == 3);
    CHECK(recipes[0].id == RecipeId::R1 && recipes[0].name == "田园沙拉" && recipes[0].baseScore == 100);
    CHECK(recipes[1].id == RecipeId::R2 && recipes[1].name == "香煎鸡排" && recipes[1].baseScore == 140);
    CHECK(recipes[2].id == RecipeId::R3 && recipes[2].name == "鸡肉能量碗" && recipes[2].baseScore == 180);

    expectRejected(interactAt(*game, kPlate), ResultCode::StationEmpty);
    use(*game, StationKind::LettuceSupply);
    expectRejected(interactAt(*game, kPlate), ResultCode::PlateRequired);
    use(*game, kTrash);
    placeEmptyPlate(*game);
    use(*game, StationKind::PlateSupply);
    expectRejected(interactAt(*game, kPlate), ResultCode::StationOccupied);
    use(*game, kTrash);
    use(*game, StationKind::TomatoSupply);
    expectRejected(interactAt(*game, kPlate), ResultCode::InvalidIngredientState);
    CHECK(station(game->getSnapshot(), kPlate).item.plateContents.empty());
    use(*game, kTrash);

    heatChicken(*game, 0, 9000);
    expectRejected(interactAt(*game, kPlate), ResultCode::InvalidIngredientState);
    CHECK(game->getSnapshot().player.held.ingredient.state == IngredientState::Burnt);
    use(*game, kTrash);

    // Assemble R1 with tomato first, independently of the recipe table's display order.
    chop(*game, StationKind::TomatoSupply);
    const auto added = interactAt(*game, kPlate);
    CHECK(added.code == ResultCode::Ok && added.events.size() == 1);
    CHECK(added.events[0].type == EventType::IngredientAdded);
    chop(*game, StationKind::TomatoSupply);
    expectRejected(interactAt(*game, kPlate), ResultCode::InvalidCombination);
    CHECK(station(game->getSnapshot(), kPlate).item.plateContents.size() == 1);
    use(*game, kTrash);
    chop(*game, StationKind::LettuceSupply);
    use(*game, kPlate);
    const auto salad = station(game->getSnapshot(), kPlate).item;
    heatChicken(*game);
    expectRejected(interactAt(*game, kPlate), ResultCode::InvalidCombination);
    CHECK(sameItem(station(game->getSnapshot(), kPlate).item, salad));
    use(*game, kTrash);
    use(*game, kPlate);
    CHECK(serve(*game, RecipeId::R1, 100).orderId == 1);

    makeChickenPlate(*game, false);
    CHECK(serve(*game, RecipeId::R2, 140).orderId == 2);

    // Set an R2 plate back on A and add lettuce to make R3.
    makeChickenPlate(*game, false);
    use(*game, kPlate);
    chop(*game, StationKind::LettuceSupply);
    use(*game, kPlate);
    use(*game, kPlate);
    CHECK(serve(*game, RecipeId::R3, 180).orderId == 3);
    const auto complete = game->getSnapshot();
    CHECK(complete.orders.empty() && complete.stats.score == 420 && complete.stats.servedCount == 3);
}

void deliveryFailures() {
    auto game = createGameSession();
    CHECK(game->startLevel(oneSalad()).code == ResultCode::Ok);
    constexpr auto serving = StationKind::Serving;
    expectRejected(interactAt(*game, serving), ResultCode::EmptyHand);
    use(*game, StationKind::LettuceSupply);
    expectRejected(interactAt(*game, serving), ResultCode::PlateRequired);
    CHECK(game->getSnapshot().player.held.kind == ItemKind::Ingredient);
    use(*game, kTrash);

    use(*game, StationKind::PlateSupply);
    const auto emptyPlate = game->getSnapshot().player.held;
    expectRejected(interactAt(*game, serving), ResultCode::IncompleteDish);
    CHECK(sameItem(game->getSnapshot().player.held, emptyPlate));
    use(*game, kPlate);
    chop(*game, StationKind::LettuceSupply);
    use(*game, kPlate);
    use(*game, kPlate);
    const auto partialPlate = game->getSnapshot().player.held;
    expectRejected(interactAt(*game, serving), ResultCode::IncompleteDish);
    CHECK(sameItem(game->getSnapshot().player.held, partialPlate));
    CHECK(game->getSnapshot().orders.size() == 1 && game->getSnapshot().stats.score == 0);

    use(*game, kPlate);
    chop(*game, StationKind::TomatoSupply);
    use(*game, kPlate);
    use(*game, kPlate);
    CHECK(serve(*game, RecipeId::R1, 100).orderId == 1);
    makeSalad(*game);
    const auto completePlate = game->getSnapshot().player.held;
    expectRejected(interactAt(*game, serving), ResultCode::NoActiveOrder);
    const auto state = game->getSnapshot();
    CHECK(sameItem(state.player.held, completePlate));
    CHECK(state.orders.empty() && state.stats.score == 100 && state.stats.servedCount == 1);
}

} // namespace kitchen::test
