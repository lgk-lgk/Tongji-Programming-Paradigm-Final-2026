#include "CoreTestSupport.h"

#include <iostream>
#include <limits>
#include <string_view>

namespace kitchen::test {

void maps();
void heating();
void cleanup();
void recipesAndPlating();
void deliveryFailures();
void orderQueue();
void deadlines();
void pauseTimers();
void finishAndRestart();
void timeSlices();
void firstLevelRoute();
void secondLevelRoute();
void comboWindow();
void comboInterruptions();

namespace {

void salad() {
    auto game = createGameSession();
    const auto started = game->startLevel(oneSalad());
    CHECK(started.code == ResultCode::Ok && started.changed);
    CHECK(started.events.size() == 2);
    CHECK(started.events[0].type == EventType::LevelStarted);
    CHECK(started.events[1].type == EventType::OrderCreated && started.events[1].orderId == 1);

    makeSalad(*game);
    const auto plate = game->getSnapshot().player.held;
    CHECK(plate.kind == ItemKind::Plate && plate.plateContents.size() == 2);
    const auto served = interactAt(*game, StationKind::Serving);
    CHECK(served.code == ResultCode::Ok && served.changed && served.events.size() == 1);
    const auto& event = served.events.front();
    CHECK(event.type == EventType::OrderServed && event.recipe == RecipeId::R1);
    CHECK(event.orderId == 1 && event.scoreDelta == 100 && event.atMs == 4000);

    const auto snapshot = game->getSnapshot();
    CHECK(snapshot.stats.score == 100 && snapshot.stats.servedCount == 1);
    CHECK(snapshot.orders.empty() && snapshot.player.held.kind == ItemKind::None);
}

void cutting() {
    auto game = createGameSession();
    CHECK(game->startLevel(oneSalad()).code == ResultCode::Ok);
    use(*game, StationKind::LettuceSupply);
    const auto placed = interactAt(*game, StationKind::Cutting);
    CHECK(placed.events.size() == 2);
    CHECK(placed.events[0].type == EventType::ItemPlaced);
    CHECK(placed.events[1].type == EventType::ProcessingStarted);
    CHECK(game->interact().code == ResultCode::Processing);

    CHECK(game->update(1999).events.empty());
    auto cutter = station(game->getSnapshot(), StationKind::Cutting);
    CHECK(cutter.process == ProcessState::Cutting && cutter.processElapsedMs == 1999);
    CHECK(cutter.processTotalMs == 2000 && cutter.item.ingredient.state == IngredientState::Raw);
    const auto completed = game->update(1);
    CHECK(completed.events.size() == 1 && completed.events[0].type == EventType::ProcessingCompleted);
    CHECK(completed.events[0].atMs == 2000 && completed.events[0].stationId == cutter.id);
    CHECK(game->update(1).events.empty());
    CHECK(game->interact().code == ResultCode::Ok);
    const auto done = game->getSnapshot();
    CHECK(done.player.held.ingredient.state == IngredientState::Chopped);
    cutter = station(done, StationKind::Cutting);
    CHECK(cutter.process == ProcessState::Idle && cutter.processElapsedMs == 0);
}

void interaction() {
    auto game = createGameSession();
    CHECK(game->startLevel(oneSalad()).code == ResultCode::Ok);
    CHECK(same(game->getSnapshot().player.pos, {4, 4}));
    CHECK(game->movePlayer(Direction::Up).code == ResultCode::Ok);
    CHECK(same(game->getSnapshot().player.pos, {4, 3}));
    CHECK(game->movePlayer(static_cast<Direction>(99)).code == ResultCode::InvalidDirection);

    const auto up = game->movePlayer(Direction::Up);
    CHECK(up.code == ResultCode::Ok && up.events.size() == 1 && up.events[0].type == EventType::PlayerMoved);
    CHECK(game->movePlayer(Direction::Up).code == ResultCode::Ok);
    const auto fixture = game->movePlayer(Direction::Right);
    CHECK(fixture.code == ResultCode::Blocked && fixture.changed && fixture.events.empty());
    auto player = game->getSnapshot().player;
    CHECK(same(player.pos, {4, 1}) && player.facing == Direction::Right);
    CHECK(player.facingStationId == station(game->getSnapshot(), StationKind::PlateSupply).id);
    const auto wall = game->movePlayer(Direction::Up);
    CHECK(wall.code == ResultCode::Blocked && wall.changed && wall.events.empty());
    player = game->getSnapshot().player;
    CHECK(same(player.pos, {4, 1}) && player.facing == Direction::Up && player.facingStationId == kNoStation);
    expectRejected(game->movePlayer(Direction::Up), ResultCode::Blocked);
    expectRejected(game->interact(), ResultCode::NoStation);


    use(*game, StationKind::LettuceSupply);
    const auto fullHand = interactAt(*game, StationKind::TomatoSupply);
    CHECK(fullHand.code == ResultCode::HandOccupied && !fullHand.changed && fullHand.events.empty());
    CHECK(game->getSnapshot().player.held.ingredient.kind == IngredientKind::Lettuce);
    use(*game, StationKind::Cutting);
    use(*game, StationKind::TomatoSupply);
    const auto fullCutter = interactAt(*game, StationKind::Cutting);
    CHECK(fullCutter.code == ResultCode::StationOccupied && !fullCutter.changed);
    const auto snapshot = game->getSnapshot();
    CHECK(snapshot.player.held.ingredient.kind == IngredientKind::Tomato);
    CHECK(station(snapshot, StationKind::Cutting).item.ingredient.kind == IngredientKind::Lettuce);
}

void lifecycle() {
    auto game = createGameSession();
    auto level = oneSalad();
    CHECK(game->getSnapshot().recipes.size() == 3);
    CHECK(game->restart().code == ResultCode::NoLevel);
    CHECK(game->movePlayer(Direction::Up).code == ResultCode::NoLevel);
    CHECK(game->update(-1).code == ResultCode::InvalidDelta);
    CHECK(game->startLevel(level).code == ResultCode::Ok);

    use(*game, StationKind::LettuceSupply);
    use(*game, StationKind::Cutting);
    CHECK(game->update(500).changed);
    CHECK(game->pause().code == ResultCode::Ok);
    auto failedConfig = level;
    failedConfig.grid[0][0] = '.';
    CHECK(game->startLevel(failedConfig).code == ResultCode::InvalidLevel);
    CHECK(!game->update(10000).changed);
    CHECK(game->getSnapshot().elapsedMs == 500 && game->getSnapshot().phase == GamePhase::Paused);
    CHECK(station(game->getSnapshot(), StationKind::Cutting).processElapsedMs == 500);
    CHECK(game->interact().code == ResultCode::NotRunning);
    CHECK(game->resume().code == ResultCode::Ok);
    const auto completed = game->update(1500);
    CHECK(completed.events.size() == 1 && completed.events[0].type == EventType::ProcessingCompleted);
    const auto finished = game->update(std::numeric_limits<Millis>::max());
    CHECK(!finished.events.empty() && finished.events.back().type == EventType::LevelFinished);
    CHECK(game->getSnapshot().phase == GamePhase::Finished);
    CHECK(game->interact().code == ResultCode::NotRunning);

    level.schedule.clear();
    const auto restarted = game->restart();
    CHECK(restarted.events.size() == 2 && restarted.events[0].type == EventType::LevelRestarted);
    CHECK(restarted.events[1].orderId == 1);
    const auto snapshot = game->getSnapshot();
    CHECK(snapshot.elapsedMs == 0 && snapshot.stats.expiredCount == 0);
    CHECK(snapshot.player.held.kind == ItemKind::None && same(snapshot.player.pos, {4, 4}));
}

} // namespace
} // namespace kitchen::test

int main(int argc, char** argv) {
    using namespace kitchen::test;
    const std::pair<std::string_view, void (*)()> tests[]{
        {"salad", salad}, {"cutting", cutting}, {"interaction", interaction}, {"lifecycle", lifecycle},
        {"maps", maps}, {"heating", heating}, {"cleanup", cleanup}, {"recipes", recipesAndPlating},
        {"delivery", deliveryFailures}, {"orders", orderQueue}, {"deadlines", deadlines},
        {"pause", pauseTimers}, {"finish", finishAndRestart}, {"slices", timeSlices},
        {"level1", firstLevelRoute}, {"level2", secondLevelRoute},
        {"combo-window", comboWindow}, {"combo-interruptions", comboInterruptions},
    };

    if (argc != 2) {
        std::cerr << "Usage: kitchen_core_tests <case>\n";
        return 2;
    }
    for (const auto& [name, run] : tests) {
        if (name != argv[1]) {
            continue;
        }
        try {
            run();
            std::cout << name << " passed\n";
            return 0;
        } catch (const std::exception& error) {
            std::cerr << name << " failed at " << error.what() << '\n';
            return 1;
        }
    }
    std::cerr << "Unknown test case\n";
    return 2;
}
