#pragma once

#include "Shared/GameContract.h"

#include <algorithm>
#include <array>
#include <optional>
#include <queue>
#include <stdexcept>
#include <utility>

namespace kitchen::test {

inline void check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("line " + std::to_string(line) + ": " + expression);
    }
}

#define CHECK(condition) ::kitchen::test::check((condition), #condition, __LINE__)

inline LevelConfig levelOne() {
    return {"level1", "街角小馆",
            {"#########", "#LTC.D.S#", "#.......#", "#K.....A#",
             "#.......#", "#H.W.X..#", "#########"},
            {4, 4}, Direction::Up, 180000, 240,
            {{0, RecipeId::R1, 85000}, {0, RecipeId::R2, 85000},
             {45000, RecipeId::R1, 75000}, {90000, RecipeId::R2, 75000},
             {120000, RecipeId::R3, 65000}},
            false};
}

inline LevelConfig levelTwo() {
    return {"level2", "深夜食堂",
            {"#########", "#D.S...X#", "#.......#", "#L.K.H.A#",
             "#.......#", "#T.C.W..#", "#########"},
            {4, 2}, Direction::Down, 210000, 420,
            {{0, RecipeId::R3, 85000}, {0, RecipeId::R1, 75000},
             {30000, RecipeId::R2, 75000}, {60000, RecipeId::R3, 80000},
             {90000, RecipeId::R1, 70000}, {120000, RecipeId::R2, 75000},
             {150000, RecipeId::R3, 65000}},
            false};
}

inline LevelConfig withoutOrders() {
    auto level = levelOne();
    level.schedule.clear();
    return level;
}

inline LevelConfig oneSalad() {
    auto level = levelOne();
    level.schedule = {{0, RecipeId::R1, 85000}};
    return level;
}

inline bool same(GridPos a, GridPos b) {
    return a.x == b.x && a.y == b.y;
}

inline bool same(Ingredient a, Ingredient b) {
    return a.kind == b.kind && a.state == b.state;
}

inline bool sameItem(const Item& a, const Item& b) {
    return a.kind == b.kind && same(a.ingredient, b.ingredient) &&
           std::equal(a.plateContents.begin(), a.plateContents.end(),
                      b.plateContents.begin(), b.plateContents.end(),
                      [](Ingredient left, Ingredient right) { return same(left, right); });
}

inline void expectRejected(const CommandResult& result, ResultCode code) {
    CHECK(result.code == code && !result.changed && result.events.empty());
}

inline StationView station(const GameSnapshot& snapshot, StationKind kind) {
    const auto found = std::find_if(snapshot.stations.begin(), snapshot.stations.end(),
                                    [kind](const StationView& view) { return view.kind == kind; });
    CHECK(found != snapshot.stations.end());
    return *found;
}

struct Move {
    Direction direction;
    int dx;
    int dy;
};

constexpr std::array<Move, 4> kMoves{{
    {Direction::Up, 0, -1}, {Direction::Down, 0, 1},
    {Direction::Left, -1, 0}, {Direction::Right, 1, 0},
}};

inline bool floor(const GameSnapshot& snapshot, GridPos p) {
    return p.x >= 0 && p.y >= 0 && p.y < static_cast<int>(snapshot.grid.size()) &&
           p.x < static_cast<int>(snapshot.grid[p.y].size()) && snapshot.grid[p.y][p.x] == '.';
}

inline std::optional<std::vector<Direction>> pathTo(const GameSnapshot& snapshot, GridPos finish) {
    if (!floor(snapshot, finish)) {
        return std::nullopt;
    }
    using SearchStep = std::pair<GridPos, std::vector<Direction>>;
    std::queue<SearchStep> frontier;
    std::vector<std::vector<bool>> visited(snapshot.grid.size(),
                                          std::vector<bool>(snapshot.grid.front().size()));
    const auto start = snapshot.player.pos;
    frontier.push({start, {}});
    visited[start.y][start.x] = true;
    while (!frontier.empty()) {
        auto [current, path] = std::move(frontier.front());
        frontier.pop();
        if (same(current, finish)) {
            return path;
        }
        for (const auto move : kMoves) {
            const GridPos next{current.x + move.dx, current.y + move.dy};
            if (floor(snapshot, next) && !visited[next.y][next.x]) {
                visited[next.y][next.x] = true;
                auto nextPath = path;
                nextPath.push_back(move.direction);
                frontier.push({next, std::move(nextPath)});
            }
        }
    }
    return std::nullopt;
}

inline void face(IGameSession& game, StationKind kind, Millis msPerStep = 0) {
    const auto snapshot = game.getSnapshot();
    const auto target = station(snapshot, kind);
    for (const auto move : kMoves) {
        const GridPos adjacent{target.pos.x - move.dx, target.pos.y - move.dy};
        const auto steps = pathTo(snapshot, adjacent);
        if (!steps) {
            continue;
        }
        for (const auto direction : *steps) {
            CHECK(game.movePlayer(direction).code == ResultCode::Ok);
            if (msPerStep) {
                CHECK(game.update(msPerStep).code == ResultCode::Ok);
            }
        }
        if (game.getSnapshot().player.facing != move.direction) {
            CHECK(game.movePlayer(move.direction).code == ResultCode::Blocked);
        }
        CHECK(game.getSnapshot().player.facingStationId == target.id);
        return;
    }
    throw std::runtime_error("No legal path to the selected station");
}

inline CommandResult interactAt(IGameSession& game, StationKind kind, Millis msPerStep = 0) {
    face(game, kind, msPerStep);
    return game.interact();
}

inline void use(IGameSession& game, StationKind kind, Millis msPerStep = 0) {
    CHECK(interactAt(game, kind, msPerStep).code == ResultCode::Ok);
}

inline void placeEmptyPlate(IGameSession& game, Millis msPerStep = 0) {
    use(game, StationKind::PlateSupply, msPerStep);
    use(game, StationKind::Plating, msPerStep);
}

inline void chop(IGameSession& game, StationKind supply, Millis msPerStep = 0) {
    use(game, supply, msPerStep);
    use(game, StationKind::Cutting, msPerStep);
    CHECK(game.update(kCutMs).code == ResultCode::Ok);
    use(game, StationKind::Cutting);
}

inline void makeSalad(IGameSession& game, Millis msPerStep = 0) {
    placeEmptyPlate(game, msPerStep);
    chop(game, StationKind::LettuceSupply, msPerStep);
    use(game, StationKind::Plating, msPerStep);
    chop(game, StationKind::TomatoSupply, msPerStep);
    use(game, StationKind::Plating, msPerStep);
    use(game, StationKind::Plating);
}

inline void heatChicken(IGameSession& game, Millis msPerStep = 0, Millis heatingMs = kCookMs) {
    chop(game, StationKind::ChickenSupply, msPerStep);
    use(game, StationKind::Heating, msPerStep);
    CHECK(game.update(heatingMs).code == ResultCode::Ok);
    use(game, StationKind::Heating);
}

inline void makeChickenPlate(IGameSession& game, bool withLettuce, Millis msPerStep = 0) {
    placeEmptyPlate(game, msPerStep);
    if (withLettuce) {
        chop(game, StationKind::LettuceSupply, msPerStep);
        use(game, StationKind::Plating, msPerStep);
    }
    heatChicken(game, msPerStep);
    use(game, StationKind::Plating, msPerStep);
    use(game, StationKind::Plating);
}

inline GameEvent serve(IGameSession& game, RecipeId recipe, int points, Millis msPerStep = 0) {
    const auto result = interactAt(game, StationKind::Serving, msPerStep);
    CHECK(result.code == ResultCode::Ok && result.changed && result.events.size() == 1);
    const auto& event = result.events[0];
    CHECK(event.type == EventType::OrderServed && event.recipe == recipe);
    CHECK(event.scoreDelta == points && event.comboCount == 0 && event.comboBonus == 0);
    const auto snapshot = game.getSnapshot();
    CHECK(event.atMs == snapshot.elapsedMs);
    CHECK(event.stationId == station(snapshot, StationKind::Serving).id && event.orderId != kNoOrder);
    CHECK(snapshot.player.held.kind == ItemKind::None);
    return event;
}

} // namespace kitchen::test
