#include "CoreTestSupport.h"

namespace kitchen::test {
namespace {

void expectBonus(const CommandResult& result, RecipeId recipe, int points, int streak, int bonus) {
    CHECK(result.code == ResultCode::Ok && result.changed && result.events.size() == 2);
    const auto& delivered = result.events[0];
    const auto& changed = result.events[1];
    CHECK(delivered.type == EventType::OrderServed && delivered.recipe == recipe);
    CHECK(delivered.scoreDelta == points && delivered.comboCount == streak && delivered.comboBonus == bonus);
    CHECK(changed.type == EventType::ComboChanged && changed.atMs == delivered.atMs);
    CHECK(changed.comboCount == streak && changed.comboBonus == bonus && changed.scoreDelta == 0);
}

} // namespace

void comboWindow() {
    auto level = withoutOrders();
    level.comboEnabled = true;
    level.schedule = {{0, RecipeId::R1, 150000}, {0, RecipeId::R1, 150000}, {0, RecipeId::R1, 150000}};
    auto game = createGameSession();
    CHECK(game->startLevel(level).code == ResultCode::Ok);
    CHECK(game->getSnapshot().stats.comboEnabled && game->getSnapshot().stats.comboCount == 0);

    makeSalad(*game);
    const auto first = interactAt(*game, StationKind::Serving);
    expectBonus(first, RecipeId::R1, 100, 1, 0);
    const Millis firstAt = first.events.front().atMs;
    CHECK(game->getSnapshot().stats.comboRemainingMs == kComboWindowMs);

    makeSalad(*game);
    game->update(firstAt + kComboWindowMs - game->getSnapshot().elapsedMs);
    CHECK(game->getSnapshot().stats.comboRemainingMs == 0 && game->getSnapshot().stats.comboCount == 1);
    CHECK(game->pause().code == ResultCode::Ok);
    CHECK(!game->update(60000).changed);
    CHECK(game->getSnapshot().elapsedMs == firstAt + kComboWindowMs);
    CHECK(game->resume().code == ResultCode::Ok);
    expectBonus(interactAt(*game, StationKind::Serving), RecipeId::R1, 120, 2, 20);

    makeSalad(*game);
    const auto third = interactAt(*game, StationKind::Serving);
    expectBonus(third, RecipeId::R1, 140, 3, 40);
    CHECK(game->getSnapshot().stats.score == 360);
    game->update(kComboWindowMs);
    CHECK(game->getSnapshot().stats.comboCount == 3 && game->getSnapshot().stats.comboRemainingMs == 0);
    const auto cleared = game->update(1);
    CHECK(cleared.events.size() == 1 && cleared.events[0].type == EventType::ComboChanged);
    CHECK(cleared.events[0].atMs == third.events[0].atMs + 30001);
    CHECK(cleared.events[0].comboCount == 0 && cleared.events[0].comboBonus == 0);
    CHECK(game->getSnapshot().stats.lastComboBonus == 0 && game->getSnapshot().stats.score == 360);

    CHECK(game->restart().code == ResultCode::Ok);
    const auto fresh = game->getSnapshot();
    CHECK(fresh.stats.comboEnabled && fresh.stats.score == 0 && fresh.stats.comboCount == 0);
    CHECK(fresh.stats.comboRemainingMs == 0 && fresh.orders.front().id == 1);
}

void comboInterruptions() {
    auto level = withoutOrders();
    level.comboEnabled = true;
    level.schedule = {{0, RecipeId::R1, 90000}, {0, RecipeId::R2, 12000}, {0, RecipeId::R3, 12000},
                      {12000, RecipeId::R2, 90000}};
    auto game = createGameSession();
    CHECK(game->startLevel(level).code == ResultCode::Ok);
    makeSalad(*game);
    expectBonus(interactAt(*game, StationKind::Serving), RecipeId::R1, 100, 1, 0);

    const auto boundary = game->update(12000 - game->getSnapshot().elapsedMs);
    CHECK(boundary.events.size() == 4);
    CHECK(boundary.events[0].type == EventType::OrderExpired && boundary.events[0].orderId == 2);
    CHECK(boundary.events[1].type == EventType::ComboChanged && boundary.events[1].comboCount == 0);
    CHECK(boundary.events[2].type == EventType::OrderExpired && boundary.events[2].orderId == 3);
    CHECK(boundary.events[3].type == EventType::OrderCreated && boundary.events[3].orderId == 4);

    makeChickenPlate(*game, false);
    expectBonus(interactAt(*game, StationKind::Serving), RecipeId::R2, 140, 1, 0);
    use(*game, StationKind::LettuceSupply);
    expectRejected(game->interact(), ResultCode::HandOccupied);
    CHECK(game->getSnapshot().stats.comboCount == 1);
    const auto wrong = interactAt(*game, StationKind::Serving);
    CHECK(wrong.code == ResultCode::PlateRequired && wrong.changed && wrong.events.size() == 1);
    CHECK(wrong.events[0].type == EventType::ComboChanged && wrong.events[0].comboCount == 0);
    CHECK(game->getSnapshot().player.held.kind == ItemKind::Ingredient);
    CHECK(game->getSnapshot().stats.score == 240);

    CHECK(game->restart().code == ResultCode::Ok);
    makeSalad(*game);
    expectBonus(interactAt(*game, StationKind::Serving), RecipeId::R1, 100, 1, 0);
    const auto empty = game->interact();
    CHECK(empty.code == ResultCode::EmptyHand && empty.changed && empty.events.size() == 1);
    CHECK(empty.events[0].type == EventType::ComboChanged && empty.events[0].comboCount == 0);
    expectRejected(game->interact(), ResultCode::EmptyHand);
}

} // namespace kitchen::test
