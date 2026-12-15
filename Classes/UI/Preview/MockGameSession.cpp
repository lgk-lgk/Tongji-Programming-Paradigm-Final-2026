#include "MockGameSession.h"

#include <algorithm>

namespace kitchen {
namespace {

using Kind = StationKind;
const char stationTiles[] = "LTCKHDAWSX";
const Kind stationKinds[] = {
    Kind::LettuceSupply, Kind::TomatoSupply, Kind::ChickenSupply, Kind::Cutting,
    Kind::Heating, Kind::PlateSupply, Kind::Plating, Kind::Counter, Kind::Serving, Kind::Trash,
};

enum class Cue { Plate, Place, Lettuce, Tomato, Cut, Take, Add, Serve };
struct Prompt {
    Kind station;
    Cue action;
};

const Prompt salad[] = {
    {Kind::PlateSupply, Cue::Plate}, {Kind::Plating, Cue::Place},
    {Kind::LettuceSupply, Cue::Lettuce}, {Kind::Cutting, Cue::Cut},
    {Kind::Cutting, Cue::Take}, {Kind::Plating, Cue::Add},
    {Kind::TomatoSupply, Cue::Tomato}, {Kind::Cutting, Cue::Cut},
    {Kind::Cutting, Cue::Take}, {Kind::Plating, Cue::Add},
    {Kind::Plating, Cue::Take}, {Kind::Serving, Cue::Serve},
};

GridPos ahead(GridPos pos, Direction direction) {
    switch (direction) {
    case Direction::Up: --pos.y; break;
    case Direction::Down: ++pos.y; break;
    case Direction::Left: --pos.x; break;
    case Direction::Right: ++pos.x; break;
    }
    return pos;
}

CommandResult reject(ResultCode code) {
    CommandResult result;
    result.code = code;
    return result;
}

CommandResult changed() {
    CommandResult result;
    result.changed = true;
    return result;
}

GameEvent event(EventType type, Millis time) {
    GameEvent value;
    value.type = type;
    value.atMs = time;
    return value;
}

RecipeInfo recipe(RecipeId id, const char* name, int baseScore,
                  std::initializer_list<Ingredient> requirements) {
    RecipeInfo value;
    value.id = id;
    value.name = name;
    value.baseScore = baseScore;
    value.requirements = requirements;
    return value;
}

}

MockGameSession::MockGameSession() {
    state_.recipes = {
        recipe(RecipeId::R1, "田园沙拉", 100,
               {{IngredientKind::Lettuce, IngredientState::Chopped},
                {IngredientKind::Tomato, IngredientState::Chopped}}),
        recipe(RecipeId::R2, "香煎鸡排", 140,
               {{IngredientKind::Chicken, IngredientState::Cooked}}),
        recipe(RecipeId::R3, "鸡肉能量碗", 180,
               {{IngredientKind::Chicken, IngredientState::Cooked},
                {IngredientKind::Lettuce, IngredientState::Chopped}}),
    };
}

CommandResult MockGameSession::startLevel(const LevelConfig& config) {
    if (config.id.empty() || config.grid.empty() || config.durationMs <= 0) {
        return reject(ResultCode::InvalidLevel);
    }
    level_ = config;
    return reset(EventType::LevelStarted);
}

CommandResult MockGameSession::reset(EventType type) {
    const auto recipes = state_.recipes;
    state_ = {};
    state_.recipes = recipes;
    state_.phase = GamePhase::Running;
    state_.levelId = level_.id;
    state_.levelName = level_.name;
    state_.grid = level_.grid;
    state_.remainingMs = level_.durationMs;
    state_.stats.targetScore = level_.targetScore;
    state_.player.pos = level_.spawn;
    state_.player.facing = level_.spawnFacing;
    step_ = 0;
    cuttingId_ = kNoStation;
    cuttingSince_ = 0;
    for (std::size_t y = 0; y < state_.grid.size(); ++y) {
        for (std::size_t x = 0; x < state_.grid[y].size(); ++x) {
            const auto tile = std::find(std::begin(stationTiles), std::end(stationTiles) - 1, state_.grid[y][x]);
            if (tile == std::end(stationTiles) - 1) continue;
            StationView station;
            station.id = static_cast<StationId>(state_.stations.size() + 1);
            station.kind = stationKinds[tile - std::begin(stationTiles)];
            station.pos = {static_cast<int>(x), static_cast<int>(y)};
            state_.stations.push_back(station);
        }
    }
    refreshFacing();
    auto result = changed();
    result.events.push_back(event(type, 0));
    for (const auto& scheduled : level_.schedule) {
        if (scheduled.spawnMs != 0 || state_.orders.size() == kMaxActiveOrders) break;
        const auto id = static_cast<OrderId>(state_.orders.size() + 1);
        state_.orders.push_back({id, scheduled.recipe, 0, scheduled.lifetimeMs, scheduled.lifetimeMs});
        auto created = event(EventType::OrderCreated, 0);
        created.recipe = scheduled.recipe;
        created.orderId = id;
        result.events.push_back(created);
    }
    std::stable_sort(state_.orders.begin(), state_.orders.end(),
                     [](const OrderView& a, const OrderView& b) { return a.deadlineMs < b.deadlineMs; });
    return result;
}

void MockGameSession::refreshFacing() {
    const auto pos = ahead(state_.player.pos, state_.player.facing);
    state_.player.facingStationId = kNoStation;
    for (const auto& station : state_.stations) {
        if (station.pos.x == pos.x && station.pos.y == pos.y) {
            state_.player.facingStationId = station.id;
            break;
        }
    }
}

CommandResult MockGameSession::movePlayer(Direction direction) {
    if (level_.id.empty()) return reject(ResultCode::NoLevel);
    if (state_.phase != GamePhase::Running) return reject(ResultCode::NotRunning);
    switch (direction) {
    case Direction::Up: case Direction::Down: case Direction::Left: case Direction::Right: break;
    default: return reject(ResultCode::InvalidDirection);
    }
    const auto pos = ahead(state_.player.pos, direction);
    const bool turned = direction != state_.player.facing;
    state_.player.facing = direction;
    const bool walkable = pos.y >= 0 && pos.y < static_cast<int>(state_.grid.size()) &&
                          pos.x >= 0 && pos.x < static_cast<int>(state_.grid[pos.y].size()) &&
                          state_.grid[pos.y][pos.x] == '.';
    if (walkable) state_.player.pos = pos;
    refreshFacing();
    auto result = reject(walkable ? ResultCode::Ok : ResultCode::Blocked);
    result.changed = turned || walkable;
    if (walkable) result.events.push_back(event(EventType::PlayerMoved, state_.elapsedMs));
    return result;
}

CommandResult MockGameSession::interact() {
    if (level_.id.empty()) return reject(ResultCode::NoLevel);
    if (state_.phase != GamePhase::Running) return reject(ResultCode::NotRunning);
    const auto id = state_.player.facingStationId;
    if (id == kNoStation) return reject(ResultCode::NoStation);
    auto& station = state_.stations[id - 1];
    auto& hand = state_.player.held;
    if (station.process == ProcessState::Cutting) return reject(ResultCode::Processing);
    if (station.kind == Kind::Serving) {
        if (hand.kind == ItemKind::None) return reject(ResultCode::EmptyHand);
        if (hand.kind != ItemKind::Plate) return reject(ResultCode::PlateRequired);
    }
    if (step_ == sizeof(salad) / sizeof(salad[0]) || station.kind != salad[step_].station) {
        return reject(station.kind == Kind::Serving ? ResultCode::IncompleteDish : ResultCode::InvalidItem);
    }
    auto result = changed();
    auto feedback = event(EventType::ItemTaken, state_.elapsedMs);
    feedback.stationId = id;
    switch (salad[step_].action) {
    case Cue::Plate:
        hand.kind = ItemKind::Plate;
        break;
    case Cue::Place:
    case Cue::Cut:
        station.item = hand;
        hand = {};
        feedback.type = EventType::ItemPlaced;
        if (salad[step_].action == Cue::Cut) {
            cuttingId_ = id;
            cuttingSince_ = state_.elapsedMs;
            station.process = ProcessState::Cutting;
            station.processTotalMs = kCutMs;
        }
        break;
    case Cue::Lettuce:
    case Cue::Tomato:
        hand.kind = ItemKind::Ingredient;
        hand.ingredient.kind = salad[step_].action == Cue::Lettuce ? IngredientKind::Lettuce : IngredientKind::Tomato;
        break;
    case Cue::Take:
        hand = station.item;
        station.item = {};
        station.process = ProcessState::Idle;
        station.processElapsedMs = 0;
        station.processTotalMs = 0;
        break;
    case Cue::Add:
        station.item.plateContents.push_back(hand.ingredient);
        hand = {};
        feedback.type = EventType::IngredientAdded;
        break;
    case Cue::Serve: {
        const auto order = std::find_if(state_.orders.begin(), state_.orders.end(),
                                        [](const OrderView& value) { return value.recipe == RecipeId::R1; });
        if (order == state_.orders.end()) return reject(ResultCode::NoActiveOrder);
        feedback.type = EventType::OrderServed;
        feedback.orderId = order->id;
        feedback.recipe = order->recipe;
        feedback.scoreDelta = state_.recipes.front().baseScore;
        state_.stats.score += feedback.scoreDelta;
        state_.stats.targetReached = state_.stats.score >= state_.stats.targetScore;
        ++state_.stats.servedCount;
        state_.orders.erase(order);
        hand = {};
        break;
    }
    }
    result.events.push_back(feedback);
    if (salad[step_].action == Cue::Cut) {
        feedback.type = EventType::ProcessingStarted;
        result.events.push_back(feedback);
    }
    ++step_;
    return result;
}

CommandResult MockGameSession::update(Millis deltaMs) {
    if (deltaMs < 0) return reject(ResultCode::InvalidDelta);
    if (deltaMs == 0 || state_.phase != GamePhase::Running) return {};
    const Millis next = state_.elapsedMs + std::min(deltaMs, state_.remainingMs);
    auto result = changed();
    for (auto& order : state_.orders) {
        order.remainingMs = std::max<Millis>(0, order.deadlineMs - next);
    }
    const bool finishing = next == level_.durationMs;
    const auto remove = std::remove_if(state_.orders.begin(), state_.orders.end(), [&](const OrderView& order) {
        if (order.deadlineMs > next || (finishing && order.deadlineMs == next)) return false;
        auto expired = event(EventType::OrderExpired, order.deadlineMs);
        expired.orderId = order.id;
        expired.recipe = order.recipe;
        result.events.push_back(expired);
        ++state_.stats.expiredCount;
        return true;
    });
    state_.orders.erase(remove, state_.orders.end());
    if (cuttingId_ != kNoStation) {
        auto& station = state_.stations[cuttingId_ - 1];
        station.processElapsedMs = std::min(kCutMs, next - cuttingSince_);
        const Millis cutoff = cuttingSince_ + kCutMs;
        if (cutoff < next || (!finishing && cutoff == next)) {
            station.process = ProcessState::Ready;
            station.item.ingredient.state = IngredientState::Chopped;
            auto completed = event(EventType::ProcessingCompleted, cutoff);
            completed.stationId = cuttingId_;
            result.events.push_back(completed);
            cuttingId_ = kNoStation;
        }
    }
    state_.elapsedMs = next;
    state_.remainingMs = level_.durationMs - next;
    if (finishing) {
        state_.phase = GamePhase::Finished;
        for (auto& order : state_.orders) order.remainingMs = 0;
        result.events.push_back(event(EventType::LevelFinished, next));
    }
    std::stable_sort(result.events.begin(), result.events.end(),
                     [](const GameEvent& a, const GameEvent& b) { return a.atMs < b.atMs; });
    return result;
}

CommandResult MockGameSession::pause() {
    if (level_.id.empty()) return reject(ResultCode::NoLevel);
    if (state_.phase != GamePhase::Running) return reject(ResultCode::NotRunning);
    state_.phase = GamePhase::Paused;
    auto result = changed();
    result.events.push_back(event(EventType::LevelPaused, state_.elapsedMs));
    return result;
}

CommandResult MockGameSession::resume() {
    if (level_.id.empty()) return reject(ResultCode::NoLevel);
    if (state_.phase != GamePhase::Paused) return reject(ResultCode::NotPaused);
    state_.phase = GamePhase::Running;
    auto result = changed();
    result.events.push_back(event(EventType::LevelResumed, state_.elapsedMs));
    return result;
}

CommandResult MockGameSession::restart() {
    if (level_.id.empty()) return reject(ResultCode::NoLevel);
    return reset(EventType::LevelRestarted);
}

GameSnapshot MockGameSession::getSnapshot() const {
    return state_;
}

}
