#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace kitchen {

using Millis = std::int64_t;
using StationId = std::uint32_t;
using OrderId = std::uint32_t;

constexpr StationId kNoStation = 0;
constexpr OrderId kNoOrder = 0;
constexpr Millis kCutMs = 2000;
constexpr Millis kCookMs = 5000;
constexpr Millis kBurnAfterCookMs = 4000;
constexpr Millis kMoveRepeatMs = 150;
constexpr Millis kComboWindowMs = 30000;
constexpr int kMaxActiveOrders = 3;

enum class Direction { Up, Down, Left, Right };
enum class GamePhase { NotStarted, Running, Paused, Finished };
enum class IngredientKind { Lettuce, Tomato, Chicken };
enum class IngredientState { Raw, Chopped, Cooked, Burnt };
enum class ItemKind { None, Ingredient, Plate };
enum class StationKind {
    LettuceSupply, TomatoSupply, ChickenSupply, Cutting,
    Heating, PlateSupply, Plating, Counter, Serving, Trash
};
enum class ProcessState { Idle, Cutting, Heating, Ready, Burnt };
enum class RecipeId { None, R1, R2, R3 };

enum class ResultCode {
    Ok, Blocked, InvalidDirection, NoStation, HandOccupied,
    EmptyHand, StationOccupied, StationEmpty, Processing,
    InvalidItem, InvalidIngredientState, PlateRequired,
    InvalidCombination, IncompleteDish, BurntDish, NoActiveOrder,
    InvalidLevel, InvalidDelta, NoLevel, NotRunning, NotPaused
};

enum class EventType {
    LevelStarted, LevelRestarted, LevelPaused, LevelResumed, LevelFinished,
    PlayerMoved, ItemTaken, ItemPlaced, IngredientAdded, ItemDiscarded,
    ProcessingStarted, ProcessingCompleted, FoodBurnt,
    OrderCreated, OrderExpired, OrderSkipped, OrderServed, ComboChanged
};

struct GridPos {
    int x = 0;
    int y = 0;
};

struct Ingredient {
    IngredientKind kind = IngredientKind::Lettuce;
    IngredientState state = IngredientState::Raw;
};

struct Item {
    ItemKind kind = ItemKind::None;
    Ingredient ingredient;                // meaningful only for Ingredient
    std::vector<Ingredient> plateContents; // meaningful only for Plate
};

struct RecipeInfo {
    RecipeId id = RecipeId::None;
    std::string name; // UTF-8 Chinese display name
    std::vector<Ingredient> requirements;
    int baseScore = 0;
};

struct ScheduledOrder {
    Millis spawnMs = 0;
    RecipeId recipe = RecipeId::None;
    Millis lifetimeMs = 0;
};

struct LevelConfig {
    std::string id; // stable ASCII key
    std::string name; // UTF-8
    std::vector<std::string> grid;
    GridPos spawn;
    Direction spawnFacing = Direction::Up;
    Millis durationMs = 0;
    int targetScore = 0;
    std::vector<ScheduledOrder> schedule;
    bool comboEnabled = false;
};

struct PlayerView {
    GridPos pos;
    Direction facing = Direction::Up;
    Item held;
    StationId facingStationId = kNoStation;
};

struct StationView {
    StationId id = kNoStation;
    StationKind kind = StationKind::Counter;
    GridPos pos;
    Item item;
    ProcessState process = ProcessState::Idle;
    Millis processElapsedMs = 0;
    Millis processTotalMs = 0;
    Millis burnRemainingMs = 0;
};

struct OrderView {
    OrderId id = kNoOrder;
    RecipeId recipe = RecipeId::None;
    Millis spawnMs = 0;
    Millis deadlineMs = 0;
    Millis remainingMs = 0;
};

struct GameStats {
    int score = 0;
    int targetScore = 0;
    int servedCount = 0;
    int expiredCount = 0;
    int comboCount = 0;
    int lastComboBonus = 0;
    Millis comboRemainingMs = 0;
    bool comboEnabled = false;
    bool targetReached = false;
};

struct GameSnapshot {
    GamePhase phase = GamePhase::NotStarted;
    std::string levelId;
    std::string levelName;
    std::vector<std::string> grid;
    Millis elapsedMs = 0;
    Millis remainingMs = 0;
    PlayerView player;
    std::vector<StationView> stations;
    std::vector<OrderView> orders;
    std::vector<RecipeInfo> recipes;
    GameStats stats;
};

struct GameEvent {
    EventType type = EventType::LevelStarted;
    Millis atMs = 0;
    StationId stationId = kNoStation;
    OrderId orderId = kNoOrder;
    RecipeId recipe = RecipeId::None;
    int scoreDelta = 0;
    int comboCount = 0;
    int comboBonus = 0;
};

struct CommandResult {
    ResultCode code = ResultCode::Ok;
    bool changed = false;
    std::vector<GameEvent> events;
    // Optional diagnostic, especially InvalidLevel; UI localizes code itself.
    std::string diagnostic;
};

class IGameSession {
public:
    virtual ~IGameSession() = default;
    virtual CommandResult startLevel(const LevelConfig& config) = 0;
    virtual CommandResult movePlayer(Direction direction) = 0;
    virtual CommandResult interact() = 0;
    virtual CommandResult update(Millis deltaMs) = 0;
    virtual CommandResult pause() = 0;
    virtual CommandResult resume() = 0;
    virtual CommandResult restart() = 0;
    virtual GameSnapshot getSnapshot() const = 0;
};

// A defines this symbol in the real Core target; never in UI or Mock.
std::unique_ptr<IGameSession> createGameSession();

} // namespace kitchen
