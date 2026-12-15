#include "CoreTestSupport.h"

#include <iostream>
#include <limits>
#include <tuple>

namespace kitchen::test {
namespace {

bool sameOrder(const OrderView& a, const OrderView& b) {
    return std::tie(a.id, a.recipe, a.spawnMs, a.deadlineMs, a.remainingMs) ==
           std::tie(b.id, b.recipe, b.spawnMs, b.deadlineMs, b.remainingMs);
}

bool sameStation(const StationView& a, const StationView& b) {
    return same(a.pos, b.pos) && sameItem(a.item, b.item) &&
           std::tie(a.id, a.kind, a.process, a.processElapsedMs, a.processTotalMs, a.burnRemainingMs) ==
           std::tie(b.id, b.kind, b.process, b.processElapsedMs, b.processTotalMs, b.burnRemainingMs);
}

bool sameRecipe(const RecipeInfo& a, const RecipeInfo& b) {
    return a.id == b.id && a.name == b.name && a.baseScore == b.baseScore &&
           std::equal(a.requirements.begin(), a.requirements.end(),
                      b.requirements.begin(), b.requirements.end(),
                      [](Ingredient left, Ingredient right) { return same(left, right); });
}

bool sameStats(const GameStats& a, const GameStats& b) {
    return std::tie(a.score, a.targetScore, a.servedCount, a.expiredCount, a.comboCount,
                    a.lastComboBonus, a.comboRemainingMs, a.comboEnabled, a.targetReached) ==
           std::tie(b.score, b.targetScore, b.servedCount, b.expiredCount, b.comboCount,
                    b.lastComboBonus, b.comboRemainingMs, b.comboEnabled, b.targetReached);
}

bool sameSnapshot(const GameSnapshot& a, const GameSnapshot& b) {
    return std::tie(a.phase, a.levelId, a.levelName, a.grid, a.elapsedMs, a.remainingMs) ==
           std::tie(b.phase, b.levelId, b.levelName, b.grid, b.elapsedMs, b.remainingMs) &&
           same(a.player.pos, b.player.pos) && sameItem(a.player.held, b.player.held) &&
           a.player.facing == b.player.facing && a.player.facingStationId == b.player.facingStationId &&
           std::equal(a.stations.begin(), a.stations.end(), b.stations.begin(), b.stations.end(), sameStation) &&
           std::equal(a.orders.begin(), a.orders.end(), b.orders.begin(), b.orders.end(), sameOrder) &&
           std::equal(a.recipes.begin(), a.recipes.end(), b.recipes.begin(), b.recipes.end(), sameRecipe) &&
           sameStats(a.stats, b.stats);
}

bool sameEvent(const GameEvent& a, const GameEvent& b) {
    return std::tie(a.type, a.atMs, a.stationId, a.orderId, a.recipe, a.scoreDelta, a.comboCount, a.comboBonus) ==
           std::tie(b.type, b.atMs, b.stationId, b.orderId, b.recipe, b.scoreDelta, b.comboCount, b.comboBonus);
}

void visitStations(IGameSession& game, const LevelConfig& level) {
    CHECK(game.startLevel(level).code == ResultCode::Ok);
    const auto initial = game.getSnapshot();
    CHECK(initial.grid == level.grid && initial.stations.size() == 10);
    CHECK(same(initial.player.pos, level.spawn) && initial.player.facing == level.spawnFacing);
    for (std::size_t i = 0; i < initial.stations.size(); ++i) {
        const auto& current = initial.stations[i];
        CHECK(current.id == i + 1);
        if (i != 0) {
            const auto previous = initial.stations[i - 1].pos;
            CHECK(std::tie(previous.y, previous.x) < std::tie(current.pos.y, current.pos.x));
        }
        face(game, current.kind);
        CHECK(game.getSnapshot().player.facingStationId == current.id);
    }
}

void finishRoute(IGameSession& game, const LevelConfig& level, int servedCount) {
    const auto reached = game.getSnapshot();
    CHECK(reached.stats.score == level.targetScore && reached.stats.targetReached);
    CHECK(reached.stats.servedCount == servedCount && reached.phase == GamePhase::Running);
    CHECK(!reached.stats.comboEnabled && reached.stats.comboCount == 0);
    CHECK(reached.stats.lastComboBonus == 0 && reached.stats.comboRemainingMs == 0);
    const auto ending = game.update(reached.remainingMs);
    CHECK(!ending.events.empty() && ending.events.back().type == EventType::LevelFinished);
    const auto ended = game.getSnapshot();
    CHECK(ended.phase == GamePhase::Finished && ended.elapsedMs == level.durationMs && ended.remainingMs == 0);
    CHECK(ended.stats.score == level.targetScore && ended.stats.targetReached);

    const auto restarted = game.restart();
    CHECK(restarted.code == ResultCode::Ok && restarted.events.size() == 3);
    CHECK(restarted.events[0].type == EventType::LevelRestarted);
    CHECK(restarted.events[1].orderId == 1 && restarted.events[2].orderId == 2);
    const auto reset = game.getSnapshot();
    CHECK(reset.elapsedMs == 0 && reset.stats.score == 0 && reset.stats.servedCount == 0);
    CHECK(reset.stats.expiredCount == 0 && !reset.stats.targetReached);
}

} // namespace

void maps() {
    auto game = createGameSession();
    visitStations(*game, levelOne());
    visitStations(*game, levelTwo());
    use(*game, StationKind::TomatoSupply);
    CHECK(game->update(1234).changed);
    const auto before = game->getSnapshot();
    const auto invalid = [&](auto edit) {
        auto level = levelTwo();
        edit(level);
        const auto result = game->startLevel(level);
        expectRejected(result, ResultCode::InvalidLevel);
        CHECK(!result.diagnostic.empty());
        CHECK(sameSnapshot(game->getSnapshot(), before));
    };

    invalid([](LevelConfig& level) { level.grid.clear(); });
    invalid([](LevelConfig& level) { level.grid[1].pop_back(); });
    invalid([](LevelConfig& level) { level.grid[2][4] = 'P'; });
    invalid([](LevelConfig& level) { level.grid[0][4] = '.'; });
    invalid([](LevelConfig& level) { level.grid[1][7] = '.'; }); // required trash station
    invalid([](LevelConfig& level) {
        level.grid[1][6] = '#';
        level.grid[2][7] = '#'; // keeps X present and isolates its neighboring tiles
    });
    invalid([](LevelConfig& level) { level.spawn = {-1, 2}; });
    invalid([](LevelConfig& level) { level.spawn = {3, 3}; });
    invalid([](LevelConfig& level) { level.spawnFacing = static_cast<Direction>(99); });
    invalid([](LevelConfig& level) { level.id.clear(); });
    invalid([](LevelConfig& level) { level.name.clear(); });
    invalid([](LevelConfig& level) { level.durationMs = 0; });
    invalid([](LevelConfig& level) { level.targetScore = 0; });
    invalid([](LevelConfig& level) { level.schedule[0].spawnMs = -1; });
    invalid([](LevelConfig& level) { level.schedule[0].spawnMs = level.durationMs; });
    invalid([](LevelConfig& level) { level.schedule[0].lifetimeMs = 0; });
    invalid([](LevelConfig& level) { level.schedule[0].recipe = RecipeId::None; });
    invalid([](LevelConfig& level) { std::swap(level.schedule[1], level.schedule[2]); });
    invalid([](LevelConfig& level) { level.schedule.back().lifetimeMs = std::numeric_limits<Millis>::max(); });

    auto another = createGameSession();
    CHECK(another->getSnapshot().phase == GamePhase::NotStarted);
    CHECK(another->startLevel(withoutOrders()).code == ResultCode::Ok);
    CHECK(another->getSnapshot().orders.empty() && another->getSnapshot().elapsedMs == 0);
    auto editedSnapshot = another->getSnapshot();
    editedSnapshot.grid.clear();
    editedSnapshot.stations.clear();
    CHECK(!another->getSnapshot().grid.empty() && another->getSnapshot().stations.size() == 10);
    CHECK(sameSnapshot(game->getSnapshot(), before));
}

void orderQueue() {
    auto game = createGameSession();
    auto level = levelOne();
    level.schedule = {{0, RecipeId::R1, 20000}, {0, RecipeId::R1, 10000}, {0, RecipeId::R1, 10000},
                      {0, RecipeId::R2, 90000}, {9000, RecipeId::R3, 90000}};
    const auto started = game->startLevel(level);
    CHECK(started.events.size() == 5 && started.events[0].type == EventType::LevelStarted);
    for (OrderId id = 1; id <= 3; ++id) {
        CHECK(started.events[id].type == EventType::OrderCreated && started.events[id].orderId == id);
    }
    CHECK(started.events[4].type == EventType::OrderSkipped && started.events[4].recipe == RecipeId::R2);
    CHECK(started.events[4].orderId == kNoOrder);
    const auto orders = game->getSnapshot().orders;
    CHECK(orders.size() == 3 && orders[0].id == 2 && orders[1].id == 3 && orders[2].id == 1);
    CHECK(orders[0].remainingMs == 10000 && orders[2].remainingMs == 20000);

    makeSalad(*game);
    CHECK(serve(*game, RecipeId::R1, 100).orderId == 2);
    const auto remaining = game->getSnapshot().orders;
    CHECK(remaining.size() == 2 && remaining[0].id == 3 && remaining[1].id == 1);
    CHECK(remaining[0].remainingMs == 6000 && remaining[1].remainingMs == 16000);
    makeSalad(*game);
    CHECK(serve(*game, RecipeId::R1, 100).orderId == 3);
    const auto spawned = game->update(1000);
    CHECK(spawned.events.size() == 1 && spawned.events[0].type == EventType::OrderCreated);
    CHECK(spawned.events[0].orderId == 4 && spawned.events[0].atMs == 9000);
    makeSalad(*game);
    CHECK(serve(*game, RecipeId::R1, 100).orderId == 1);
    const auto done = game->getSnapshot();
    CHECK(done.orders.size() == 1 && done.orders[0].id == 4);
    CHECK(done.stats.score == 300 && done.stats.servedCount == 3 && done.stats.expiredCount == 0);
}

void deadlines() {
    auto level = oneSalad();
    level.schedule[0].lifetimeMs = 10000;
    auto before = createGameSession();
    CHECK(before->startLevel(level).code == ResultCode::Ok);
    makeSalad(*before);
    CHECK(before->update(5999).events.empty());
    CHECK(serve(*before, RecipeId::R1, 100).atMs == 9999);
    CHECK(before->update(1).events.empty());

    auto onDeadline = createGameSession();
    CHECK(onDeadline->startLevel(level).code == ResultCode::Ok);
    makeSalad(*onDeadline);
    const auto expired = onDeadline->update(6000);
    CHECK(expired.events.size() == 1 && expired.events[0].type == EventType::OrderExpired);
    CHECK(expired.events[0].atMs == 10000 && expired.events[0].orderId == 1);
    const auto plate = onDeadline->getSnapshot().player.held;
    expectRejected(interactAt(*onDeadline, StationKind::Serving), ResultCode::NoActiveOrder);
    CHECK(sameItem(onDeadline->getSnapshot().player.held, plate));
    CHECK(onDeadline->getSnapshot().stats.expiredCount == 1 && onDeadline->getSnapshot().stats.score == 0);

    level.schedule = {{0, RecipeId::R1, 2000}, {0, RecipeId::R2, 2000}, {0, RecipeId::R3, 90000},
                      {2000, RecipeId::R2, 90000}};
    CHECK(onDeadline->startLevel(level).code == ResultCode::Ok);
    use(*onDeadline, StationKind::LettuceSupply);
    use(*onDeadline, StationKind::Cutting);
    const auto simultaneous = onDeadline->update(2000);
    CHECK(simultaneous.events.size() == 4);
    CHECK(simultaneous.events[0].type == EventType::OrderExpired && simultaneous.events[0].orderId == 1);
    CHECK(simultaneous.events[1].type == EventType::OrderExpired && simultaneous.events[1].orderId == 2);
    CHECK(simultaneous.events[2].type == EventType::ProcessingCompleted);
    CHECK(simultaneous.events[3].type == EventType::OrderCreated && simultaneous.events[3].orderId == 4);
    for (const auto& event : simultaneous.events) {
        CHECK(event.atMs == 2000);
    }
    CHECK(onDeadline->getSnapshot().stats.expiredCount == 2);
}

void pauseTimers() {
    auto game = createGameSession();
    auto level = levelOne();
    level.schedule = {{0, RecipeId::R1, 20000}, {3500, RecipeId::R2, 30000}};
    CHECK(game->startLevel(level).code == ResultCode::Ok);
    chop(*game, StationKind::ChickenSupply);
    use(*game, StationKind::Heating);
    use(*game, StationKind::LettuceSupply);
    use(*game, StationKind::Cutting);
    CHECK(game->update(999).events.empty());

    const auto paused = game->pause();
    CHECK(paused.code == ResultCode::Ok && paused.events.size() == 1);
    CHECK(paused.events[0].type == EventType::LevelPaused && paused.events[0].atMs == 2999);
    const auto saved = game->getSnapshot();
    CHECK(saved.phase == GamePhase::Paused && saved.orders.size() == 1);
    CHECK(saved.orders[0].remainingMs == 17001);
    CHECK(station(saved, StationKind::Cutting).processElapsedMs == 999);
    CHECK(station(saved, StationKind::Heating).processElapsedMs == 999);
    const auto tick = game->update(100000);
    CHECK(tick.code == ResultCode::Ok && !tick.changed && tick.events.empty());
    expectRejected(game->movePlayer(Direction::Left), ResultCode::NotRunning);
    expectRejected(game->interact(), ResultCode::NotRunning);
    expectRejected(game->pause(), ResultCode::NotRunning);
    expectRejected(game->update(-1), ResultCode::InvalidDelta);
    CHECK(sameSnapshot(game->getSnapshot(), saved));

    const auto resumed = game->resume();
    CHECK(resumed.code == ResultCode::Ok && resumed.events.size() == 1);
    CHECK(resumed.events[0].type == EventType::LevelResumed && resumed.events[0].atMs == 2999);
    CHECK(game->update(500).events.empty());
    const auto spawned = game->update(1);
    CHECK(spawned.events.size() == 1 && spawned.events[0].type == EventType::OrderCreated);
    CHECK(spawned.events[0].atMs == 3500 && spawned.events[0].orderId == 2);
    const auto cut = game->update(500);
    CHECK(cut.events.size() == 1 && cut.events[0].type == EventType::ProcessingCompleted);
    CHECK(cut.events[0].atMs == 4000);
    CHECK(game->update(2999).events.empty());
    const auto cooked = game->update(1);
    CHECK(cooked.events.size() == 1 && cooked.events[0].type == EventType::ProcessingCompleted);
    CHECK(cooked.events[0].atMs == 7000);
}

void finishAndRestart() {
    auto game = createGameSession();
    auto level = oneSalad();
    level.durationMs = 7000;
    level.schedule[0].lifetimeMs = 7000;
    const auto started = game->startLevel(level);
    CHECK(started.code == ResultCode::Ok && started.events.size() == 2);
    const auto initial = game->getSnapshot();

    chop(*game, StationKind::ChickenSupply);
    use(*game, StationKind::Heating);
    CHECK(game->update(3000).events.empty());
    use(*game, StationKind::TomatoSupply);
    use(*game, StationKind::Cutting);
    const auto finish = game->update(std::numeric_limits<Millis>::max());
    CHECK(finish.events.size() == 1 && finish.events[0].type == EventType::LevelFinished);
    CHECK(finish.events[0].atMs == 7000);
    const auto ended = game->getSnapshot();
    CHECK(ended.phase == GamePhase::Finished && ended.remainingMs == 0);
    CHECK(ended.orders.size() == 1 && ended.orders[0].remainingMs == 0);
    CHECK(station(ended, StationKind::Heating).process == ProcessState::Heating);
    CHECK(station(ended, StationKind::Heating).processElapsedMs == 5000);
    CHECK(station(ended, StationKind::Cutting).process == ProcessState::Cutting);
    CHECK(ended.stats.expiredCount == 0 && ended.stats.score == 0 && !ended.stats.targetReached);
    expectRejected(game->interact(), ResultCode::NotRunning);
    expectRejected(game->movePlayer(Direction::Up), ResultCode::NotRunning);
    expectRejected(game->resume(), ResultCode::NotPaused);
    const auto tick = game->update(999);
    CHECK(tick.code == ResultCode::Ok && !tick.changed && tick.events.empty());
    CHECK(sameSnapshot(game->getSnapshot(), ended));

    const auto reset = game->restart();
    CHECK(reset.code == ResultCode::Ok && reset.events.size() == 2);
    CHECK(reset.events[0].atMs == 0 && reset.events[0].type == EventType::LevelRestarted);
    CHECK(sameEvent(started.events[1], reset.events[1]));
    CHECK(sameSnapshot(game->getSnapshot(), initial));

    // A valid deadline at the maximum representable time still uses terminal precedence.
    level.durationMs = std::numeric_limits<Millis>::max();
    level.schedule = {{level.durationMs - 1, RecipeId::R2, 1}};
    CHECK(game->startLevel(level).code == ResultCode::Ok);
    const auto extreme = game->update(level.durationMs);
    CHECK(extreme.events.size() == 2 && extreme.events[0].type == EventType::OrderCreated);
    CHECK(extreme.events[0].atMs == level.durationMs - 1);
    CHECK(extreme.events[1].type == EventType::LevelFinished && extreme.events[1].atMs == level.durationMs);
    CHECK(game->getSnapshot().stats.expiredCount == 0);
}

void timeSlices() {
    const auto prepared = [] {
        auto game = createGameSession();
        auto level = levelOne();
        level.schedule = {{0, RecipeId::R1, 7000}, {0, RecipeId::R2, 11000}, {7000, RecipeId::R3, 20000}};
        CHECK(game->startLevel(level).code == ResultCode::Ok);
        chop(*game, StationKind::ChickenSupply);
        use(*game, StationKind::Heating);
        CHECK(game->update(3000).events.empty());
        use(*game, StationKind::LettuceSupply);
        use(*game, StationKind::Cutting);
        return game;
    };

    auto oneStep = prepared();
    auto several = prepared();
    const auto whole = oneStep->update(9000);
    std::vector<GameEvent> combined;
    for (const auto delta : {1999, 1, 3999, 1, 3000}) {
        const auto part = several->update(delta);
        combined.insert(combined.end(), part.events.begin(), part.events.end());
    }
    CHECK(sameSnapshot(oneStep->getSnapshot(), several->getSnapshot()));
    CHECK(std::equal(whole.events.begin(), whole.events.end(), combined.begin(), combined.end(), sameEvent));
    CHECK(whole.events.size() == 6);
    const auto cutter = station(oneStep->getSnapshot(), StationKind::Cutting);
    const auto heater = station(oneStep->getSnapshot(), StationKind::Heating);
    CHECK(whole.events[0].type == EventType::OrderExpired && whole.events[0].orderId == 1);
    CHECK(whole.events[1].type == EventType::ProcessingCompleted && whole.events[1].stationId == cutter.id);
    CHECK(whole.events[2].type == EventType::ProcessingCompleted && whole.events[2].stationId == heater.id);
    CHECK(whole.events[3].type == EventType::OrderCreated && whole.events[3].orderId == 3);
    CHECK(whole.events[4].type == EventType::OrderExpired && whole.events[4].orderId == 2);
    CHECK(whole.events[5].type == EventType::FoodBurnt && whole.events[5].stationId == heater.id);
    CHECK(whole.events[2].atMs == 7000 && whole.events[5].atMs == 11000);
}

void firstLevelRoute() {
    auto game = createGameSession();
    const auto level = levelOne();
    const auto start = game->startLevel(level);
    CHECK(start.code == ResultCode::Ok && start.events.size() == 3);
    CHECK(start.events[1].recipe == RecipeId::R1 && start.events[2].recipe == RecipeId::R2);
    makeSalad(*game, kMoveRepeatMs);
    const auto salad = serve(*game, RecipeId::R1, 100, kMoveRepeatMs);
    makeChickenPlate(*game, false, kMoveRepeatMs);
    const auto chicken = serve(*game, RecipeId::R2, 140, kMoveRepeatMs);
    finishRoute(*game, level, 2);
    std::cout << "level1: R1 at " << salad.atMs << "ms, R2 at " << chicken.atMs
              << "ms, final score 240\n";
}

void secondLevelRoute() {
    auto game = createGameSession();
    const auto level = levelTwo();
    const auto start = game->startLevel(level);
    CHECK(start.code == ResultCode::Ok && start.events.size() == 3);
    CHECK(start.events[1].recipe == RecipeId::R3 && start.events[2].recipe == RecipeId::R1);
    makeChickenPlate(*game, true, kMoveRepeatMs);
    const auto bowl = serve(*game, RecipeId::R3, 180, kMoveRepeatMs);
    makeSalad(*game, kMoveRepeatMs);
    const auto salad = serve(*game, RecipeId::R1, 100, kMoveRepeatMs);
    makeChickenPlate(*game, false, kMoveRepeatMs);
    const auto waitForOrder = 30000 - game->getSnapshot().elapsedMs;
    if (waitForOrder > 0) {
        CHECK(game->update(waitForOrder).code == ResultCode::Ok);
    }
    const auto chicken = serve(*game, RecipeId::R2, 140, kMoveRepeatMs);
    finishRoute(*game, level, 3);
    std::cout << "level2: R3 at " << bowl.atMs << "ms, R1 at " << salad.atMs
              << "ms, R2 at " << chicken.atMs << "ms, final score 420\n";
}

} // namespace kitchen::test
