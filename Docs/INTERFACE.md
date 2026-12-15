# 《今晚不打烊》公共接口与双人开发合同

> v1.0 执行基线 · 2026-12-15  
> A 李光楷：维护合同、实现真实核心、测试及集成。B 甘翔：只通过合同接入 UI、关卡配置与 Mock。  
> 配套：`README.md`、`GAME_DESIGN.md`、`ARCHITECTURE.md`。

## 0. 使用方式：先复制合同，再并行编码

A 将下方第 1 节完整 C++ 代码块原样保存为正式工程根目录下 `Classes/Shared/GameContract.h`，与三份设计文档一同提交共享基线。B 从同一提交拉取，不自己另写一套结构体或枚举。双方可在 M0 同时准备环境；合同进入共享基线后立刻分别开发，不必等待另一方完成全部功能。

这不是伪代码：下方是应当直接使用的公开声明，符合 C++11 及以上语法。所有公开名称、类型、字段、单位、返回语义以本文为准；实际编译标准仍以现有项目工具链为准。内部实现允许调整，公开合同变更须 A/B 同步更新文档和头文件。不要在共享头文件中引入 Cocos2d-x、第三方库或内部类。

## 1. 唯一共享头文件：`Classes/Shared/GameContract.h`

```cpp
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
```

C++11 下带默认成员初始化的结构体不一定支持聚合列表初始化；兼容写法为默认构造后逐字段赋值（若已验证使用 C++14/17 可采用合规的简写）。不要为简写而强制改变编译标准。`enum class` 通过显式转换/分支处理，不依赖枚举整数值作为存档格式。

## 2. 核心调用协议与返回语义

### 2.1 调用合同

| API | 合法调用 | 返回与行为 |
|---|---|---|
| `createGameSession()` | 任意 | 新建非空独立会话，初始 `NotStarted`；由 UI 持有 `unique_ptr`；不同会话不共享可变状态 |
| `startLevel(config)` | 任意阶段 | 先完整校验，再替换当前关卡；配置按值复制；合法则进入 Running、0ms 及初始订单；非法返回 InvalidLevel，旧会话不受影响 |
| `movePlayer(direction)` | Running | 更新朝向并尝试前进一格，成功 Ok；墙/工位/越界返回 Blocked，位置不变但朝向可能变化；非法枚举值 InvalidDirection |
| `interact()` | Running | 仅与面向前方一格工位交互；无工位返回 NoStation；结果码见第 5 节 |
| `update(deltaMs)` | 非负毫秒 | Running 时处理时间事件；0 为无操作；Paused/Finished/NotStarted 时非负输入为 Ok 空操作，不推进时间；负数 InvalidDelta |
| `pause()` | Running | 进入 Paused，产生 LevelPaused；未启动 NoLevel，其他非 Running 返回 NotRunning |
| `resume()` | Paused | 恢复 Running，产生 LevelResumed；未启动 NoLevel，其他非 Paused 返回 NotPaused |
| `restart()` | 已成功加载关卡 | 使用所存配置完全重置，进入 Running，产生 LevelRestarted 与初始订单事件；未加载 NoLevel |
| `getSnapshot()` | 任意 | 完整的值副本，无副作用；不消耗事件、不推进时钟；初始阶段默认快照含固定 recipes 表，见第 3.5 节 |

`movePlayer` 与 `interact` 在 NotStarted 返回 NoLevel，在 Paused 或 Finished 返回 NotRunning。所有校验先于状态修改；Block 转向和 E1 失败出餐重置连击是已约定的例外。

### 2.2 `CommandResult` 与事件消费

- `code == Ok` 表示该调用被接受，不代表一定改变状态；其他码表示操作拒绝。`changed` 表示公开游戏状态确实发生变化（包括仅转向、计时推进、E1 连击重置）。阻挡但转向时 code=Blocked 且 changed=true。
- `events` 仅包含本次调用按确定顺序生成的事件，无历史缓存，不会在下一次调用重复返回。UI 每次调用后消费该批事件一次并读取最新快照；失败也要处理 `code` 与 `events`，不能只处理成功。
- 一般失败无事件且 changed=false；Block 只更新朝向，不发 PlayerMoved；E1 错误出餐可能产生 ComboChanged。`diagnostic` 为开发诊断，正常中文提示由 UI 根据枚举映射，不解析诊断字符串来执行规则。
- 调用全为同步、主线程、不可重入；无后台更新、回调、事件总线或隐式定时器。

## 3. 数据约定

### 3.1 地图、坐标与 ID

网格为 `grid[y][x]`，左上角 (0,0)，x 向右、y 向下。Up=(0,-1)，Down=(0,+1)，Left=(-1,0)，Right=(+1,0)。只有 `.` 可通行；墙和全部工位不可通行。角色初始点单独存放，不能用地图字符 P 代替。`facingStationId` 每次快照根据当前格和朝向重新计算，0 表示前方无工位；不可据此断言本次交互一定合法。

| 字符 | StationKind | 说明 |
|---|---|---|
| # | 无 | 墙 |
| . | 无 | 地板 |
| L | LettuceSupply | 生菜箱 |
| T | TomatoSupply | 番茄箱 |
| C | ChickenSupply | 鸡肉箱 |
| K | Cutting | 切配台 |
| H | Heating | 加热台 |
| D | PlateSupply | 空盘供应 |
| A | Plating | 装盘台 |
| W | Counter | 普通台面 |
| S | Serving | 出餐口 |
| X | Trash | 垃圾桶 |

工位按 y 升序、x 升序扫描赋 ID，从 1 开始。快照 stations 按 ID 升序。ID 在同一张地图重开时保持一致，切换关卡不得假设跨关 ID 唯一。订单按实际生成顺序从 1 编号，跳过不占 ID；重开清零。订单快照只含有效订单，按 deadlineMs 升序、同值 ID 升序，以便 UI 稳定显示。

### 3.2 配置校验

`startLevel` 校验：非空 id/name；网格非空、矩形、合法字符，外围为墙；出生点为可达地板、朝向合法；所有 10 种工位至少各一个（允许多个），出生点通过四邻接地板可到达每个工位至少一个邻接位置；durationMs > 0、targetScore > 0；schedule 按 spawnMs 非递减排序，`0 <= spawnMs < durationMs`、lifetimeMs > 0、recipe 为 R1/R2/R3；加法不得溢出 Millis。正式两关严格按第 8 节，测试关可使用其他合法订单计划（包括 0 张或 1 张）。不得因不满足正式两关的订单数量或地图尺寸而拒绝合法测试配置。防御性限制（例如地图/时长上限）如确有需要由 A/B 明确同步，不能私自造成双方不一致。

A 校验所有工位可达不等于游戏难度已平衡；B 在真实游玩后评估是否达标可达。不要在正式游戏中为测试引入直接改分或跳过关卡的入口。

### 3.3 Item / Ingredient

`None`：空手或空台，plateContents 必须为空，ingredient 字段忽略。`Ingredient`：仅 ingredient 有效，plateContents 为空。`Plate`：仅 plateContents 有效，空 vector 为干净空盘，ingredient 忽略。任何渲染、比较及规则判断必须先看 kind，不能把默认 lettuce/raw 当成真的持有物。取/放/交付只在成功后转移物品，不能凭视觉动画复制。

食材合法链：Lettuce、Tomato 仅 Raw→Chopped；Chicken 为 Raw→Chopped→Cooked→Burnt。烧焦不会回到其他状态。盘中仅保存已经完成且符合某道菜配方子集的食材；配方忽略添加顺序，但严格比较种类、状态和数量。防御性校验仍拒绝异常盘中的烧焦食材。

### 3.4 `StationView` 状态及进度

- `item.kind` 是是否占用的唯一依据；供应、出餐、垃圾桶正常始终 None、Idle。普通台面或装盘台即使占用也可以是 Idle（无加工时钟）。
- 切配进行中：Cutting、processTotalMs=2000、elapsed 从 0 增长；完成后 Ready、elapsed=total，item 为 Chopped。取走后 Idle、两个时间字段为 0。
- 加热进行中：Heating、total=5000、elapsed 从 0 增长、burnRemainingMs=0；成熟后 Ready、elapsed=total、burnRemainingMs 从 4000 倒数；烧焦后 Burnt、elapsed=total、burnRemainingMs=0。取走后全部归零。
- 未加工工位的进度字段恒 0；UI 进度可用 `elapsed / total`（先检查 total > 0，浮点除法），成熟后额外显示剩余烧焦时间。Paused/Finished 时冻结快照。

### 3.5 快照与统计

`GameSnapshot` 是完整呈现数据，不是持久化文件。NotStarted 时除固定 recipes 表外其他字段为默认值（grid/订单/工位为空）；recipes 在所有阶段固定包含 R1、R2、R3，按此顺序返回。Running/Paused/Finished 均保留关卡地图、角色、工位与订单。关卡末刻剩余时间为 0，订单及加工状态按末刻优先规则冻结（有订单显示 remainingMs=0 但不另计超时；UI 在结算层无需继续显示可交付订单）。

`targetReached` = score >= targetScore（NotStarted 时 false）。基础版 comboEnabled=false，所有连击字段均为 0。E1 启用时 `lastComboBonus` 为最近一次正确出餐的连击额外分，连击清零时也归零；`comboRemainingMs` 为尚可连续交付的剩余时间（上次交付 +30000ms - elapsed，最小 0；恰好 0 时仍可接续一次，超过则清零）。数值不使用渲染帧来累计。

## 4. 时间推进与事件顺序（重要）

核心毫秒为单一逻辑时钟。`update(deltaMs)` 在 Running 下从当前时间推进到 min(关卡截止, 当前+deltaMs)，避免加法溢出。逐个处理经过的绝对时刻边界，而不是依赖调用帧频。所有加工时间由放入时刻计算，订单 deadline = spawn+lifetime，使用 `remaining = max(0, deadline-elapsed)`。

同一毫秒的顺序固定：

1. 到关卡截止：优先 Finished，发 LevelFinished，停止处理此时刻其他事件及之后时间。之前已经发生的事件保留。
2. 若仍 Running，移除到期有效订单，按 ID 升序发 OrderExpired，增加超时数；若 E1 开启且连击非零，第一次超时之后发 ComboChanged 清零。
3. 加工状态变化，按工位 ID 升序发 ProcessingCompleted 或 FoodBurnt。加热的成熟和烧焦分别发生在放入后 5000ms、9000ms，即使一次推进跨过两点也都应发出。
4. E1 到达超过 30000ms 的第一毫秒（+30001ms）时清零并发 ComboChanged（若仍非零）。
5. 按 schedule 顺序生成当刻订单；已有 3 张则发 OrderSkipped，不分配 ID，也不增加 expiredCount。成功生成则发 OrderCreated。
6. 以上全部完成后，UI 才可以在此逻辑时刻提交新玩家操作。所有已到期订单不得交付。

`startLevel`/`restart` 先发 LevelStarted/LevelRestarted，再按相同生成规则产生 0ms 初始订单。时间推进保持确定性：没有中间指令时，分段 update 与一次 update 的最终快照及事件顺序一致。暂停期间 update 为无操作，不累计待补偿时间；重开时清除所有旧状态和 ID。

### UI 帧循环与输入

B 将帧时间 seconds 转成整数毫秒，保留不足 1ms 的小数余量；同一帧先推进时间、消费事件，随后按 FIFO 处理本帧输入，再读取快照渲染。按键回调只入队，核心不得被多个节点重复 update。方向首次按下立即提交一次移动；按住每 150ms 重复一次（不做对角；最后按下的仍按住的方向优先）。可用独立的输入重复计时器，这属于输入而非游戏规则。长帧无需补发多次移动，避免一帧穿过大量格子；加工/订单时钟仍使用实际经过的逻辑时间。E 只在按下沿入队；Esc 根据 phase 暂停或继续。暂停/失焦/重开/离场清空移动及 E 输入队列、重复计时和小数余量，避免恢复后跳动；暂停菜单的继续/重开操作不受此限制。UI 可做移动插值，但快照格坐标立即生效。

## 5. 工位交互与失败码（统一验收口径）

表中所有操作前先检查 phase 与面向工位；每次只处理一个工位。失败优先顺序按各行从左至右的条件描述；不合法不丢物、不消耗额外时间、不加分。

| 工位 | 空手 | 持物 |
|---|---|---|
| L/T/C | 领取 Raw 对应食材 | HandOccupied |
| D | 领取空盘 | HandOccupied |
| K | 空台 StationEmpty；处理中 Processing；完成后取走 | 已占用 StationOccupied；不是食材 InvalidItem；非 Raw InvalidIngredientState；其余放入并开始切配 |
| H | 空台 StationEmpty；Heating 时 Processing；熟/焦取走 | 已占用 StationOccupied；非食材或非鸡肉 InvalidItem；鸡肉非 Chopped InvalidIngredientState；否则放入并开始加热 |
| A | 无盘 StationEmpty；有盘取走 | 无盘时仅 Plate 可放入，否则 PlateRequired；有盘时持 Plate 返回 StationOccupied；持食材先校验完成状态再判合法子集，失败 InvalidIngredientState 或 InvalidCombination，成功加入并清空持物 |
| W | 空台 StationEmpty；有物取走 | 有物 StationOccupied；空台放入整件物品 |
| S | EmptyHand | 非 Plate 返回 PlateRequired；盘含焦返回 BurntDish；非完整配方 IncompleteDish；无有效匹配订单 NoActiveOrder；其余成功出餐 |
| X | EmptyHand | 丢弃整件物品 |

说明：A 的合法完成状态为 Chopped 蔬菜或 Cooked Chicken；已完成但多余/重复/不能组成任何菜谱返回 InvalidCombination。S 的精确配方判定不依赖订单，先确定菜品再选订单。无匹配有效订单（可能已超时）返回 NoActiveOrder，不必维护历史订单判定；独立超时事件负责提示过期。成功交付消费餐盘及全部内容，失败保留原盘。E1 开启时，S 任何无效尝试（含空手）重置连击；其他无效交互不重置。若 E1 关闭，所有失败保持物品和分数不变。

### 5.1 反馈字典（B 映射；可微调措辞）

| ResultCode | 中文显示建议 |
|---|---|
| Ok | 无通用提示；根据事件显示 |
| Blocked | 前方不可通行（可仅短暂高亮，不刷屏） |
| InvalidDirection | 无效方向 |
| NoStation | 请面对相邻工位 |
| HandOccupied | 手上已有物品 |
| EmptyHand | 请先拿取物品 |
| StationOccupied | 工位已被占用 |
| StationEmpty | 工位上没有物品 |
| Processing | 加工尚未完成 |
| InvalidItem | 此工位不接受该物品 |
| InvalidIngredientState | 食材加工状态不符 |
| PlateRequired | 需要餐盘 |
| InvalidCombination | 该食材组合不符合菜谱 |
| IncompleteDish | 菜品不完整或配方不符 |
| BurntDish | 烧焦菜品不能出餐 |
| NoActiveOrder | 没有匹配的有效订单（可能已超时） |
| InvalidLevel | 关卡配置无效，详见诊断 |
| InvalidDelta | 时间参数无效（开发诊断） |
| NoLevel | 请先选择关卡 |
| NotRunning | 当前不能进行游戏操作 |
| NotPaused | 当前未暂停 |

## 6. EventType 载荷约定

所有事件的 atMs 为事件发生的核心绝对时刻。未列出的字段保持默认值（0 / None），不可赋予隐含含义。事件用于反馈，不用于重新计算游戏状态；最新快照为唯一权威。不存在事件的操作也必须按快照渲染。

| 事件 | 必填额外字段 | 用途 |
|---|---|---|
| LevelStarted / LevelRestarted | 无 | 初始化画面、初始订单随后到达 |
| LevelPaused / LevelResumed / LevelFinished | 无 | 更新流程 UI；最终统计从快照取 |
| PlayerMoved | 无 | 合法移动，位置从快照取 |
| ItemTaken / ItemPlaced / IngredientAdded / ItemDiscarded | stationId | 工位/持物反馈 |
| ProcessingStarted / ProcessingCompleted / FoodBurnt | stationId | 加工提示、成熟或烧焦提示 |
| OrderCreated / OrderExpired | orderId、recipe | 订单显示及超时提示 |
| OrderSkipped | recipe | 订单已满提示，orderId=0 |
| OrderServed | stationId、orderId、recipe、scoreDelta、comboCount、comboBonus | 单次结算，scoreDelta=基础分+额外分 |
| ComboChanged | comboCount、comboBonus | E1 独立连击状态变化；清零时两者为 0 |

成功开始加工的事件顺序为 ItemPlaced → ProcessingStarted；取料、取盘、取加工物均发 ItemTaken；普通放置/放空盘发 ItemPlaced；追加食材发 IngredientAdded；丢弃发 ItemDiscarded；正确交付仅发 OrderServed（E1 如改变连击，再发 ComboChanged，保证分数提示只播放一次）。B 不需要从事件恢复每个中间帧；跨大步的中间事件可按顺序给出简短反馈，最终画面依据快照。已结束后重开清除 UI 旧提示及旧动画。

## 7. 菜谱、计分与扩展开关

| ID | UTF-8 菜名 | requirements（顺序仅展示） | baseScore |
|---|---|---|---:|
| R1 | 田园沙拉 | Lettuce/Chopped, Tomato/Chopped | 100 |
| R2 | 香煎鸡排 | Chicken/Cooked | 140 |
| R3 | 鸡肉能量碗 | Chicken/Cooked, Lettuce/Chopped | 180 |

精确匹配的订单选择 deadline 最小者，同期限 ID 最小者；只消费一张订单，score 加 baseScore（E1 另加 bonus），servedCount +1。订单逾期计数只对真正生成且到期的有效订单；跳过不算超时。达标后继续游戏至计时结束；结算用 targetReached，不设置提前结束。UI 直接从 recipes 获取菜名、所需食材及状态，不能硬编码另一套分数；加工方式可依据需求展示“切配”或“先切配再加热”。

E1：默认 false，不影响 M1/M2。启用时首次出餐 comboCount=1、bonus=0，30s 内再次正确交付递增，第二次 bonus=20，第三次及以后 bonus=40；超时或 S 无效尝试清零；超过 30s 清零，正好 30s 可接续。每次奖励仅一次，暂停冻结、重开清零。E2 打包工位不开发；不添加预留的虚假功能。

## 8. B 的关卡数据合同（完整数值，勿擅自更改）

B 创建 `Classes/Levels/LevelCatalog.h`（include `../Shared/GameContract.h`，按实际目录可用等价 include）及对应 .cpp，暴露下列函数，返回两关值副本。它们仅负责数据，不处理碰撞、计分或订单逻辑。A 不需要此模块才能独立测试；正式 UI 和集成测试可使用。

```cpp
namespace kitchen {
std::vector<LevelConfig> makeLevels(); // index 0=街角小馆; 1=深夜食堂
}
```

### Level 1

id=`level1`，name=`街角小馆`，spawn=(4,4)，spawnFacing=Up，durationMs=180000，targetScore=240，comboEnabled=false。

```text
#########
#LTC.D.S#
#.......#
#K.....A#
#.......#
#H.W.X..#
#########
```

| spawnMs | recipe | lifetimeMs |
|---:|---|---:|
| 0 | R1 | 85000 |
| 0 | R2 | 85000 |
| 45000 | R1 | 75000 |
| 90000 | R2 | 75000 |
| 120000 | R3 | 65000 |

### Level 2

id=`level2`，name=`深夜食堂`，spawn=(4,2)，spawnFacing=Down，durationMs=210000，targetScore=420，comboEnabled=false。

```text
#########
#D.S...X#
#.......#
#L.K.H.A#
#.......#
#T.C.W..#
#########
```

| spawnMs | recipe | lifetimeMs |
|---:|---|---:|
| 0 | R3 | 85000 |
| 0 | R1 | 75000 |
| 30000 | R2 | 75000 |
| 60000 | R3 | 80000 |
| 90000 | R1 | 70000 |
| 120000 | R2 | 75000 |
| 150000 | R3 | 65000 |

第 8 节数值与 `GAME_DESIGN.md` 一致，只将秒换成毫秒。两关都是暂定平衡值；必须真实试玩后再共同调整，不等于已证实难度适中。中文源码与文档采用 UTF-8；MSVC 如有编码问题，基于现有构建统一 `/utf-8` 或经过验证的等效配置；字体需支持中文并随发布包提供合法资源。

## 9. A/B 接入方法与 Mock 规则

真实目标由 A 定义 `createGameSession()`，返回实现 `IGameSession` 的对象。B 的 GameScene 通过构造/初始化参数注入会话；正式入口调用真实工厂。B 另建 `MockGameSession : public IGameSession` 用于独立预览，必须实现完全相同的签名，可用脚本化快照模拟布局和反馈；禁止写同名真实工厂或直接 include Core 私有头文件。若 UI 预览独立目标不链接 Core，应在预览入口显式构造 Mock，且不引用真实工厂符号。正式构建不包含 Mock 源文件（或明确仅测试目标包含），缺少 Core 应构建失败而不是自动降级。合并后删除不必要的预览入口或保留为明确测试目标。

建议接入顺序（示意，非 Cocos API）：

```cpp
// B: after real Core is available; before it use a preview-only mock.
auto session = kitchen::createGameSession();
auto levels = kitchen::makeLevels(); // include LevelCatalog.h
if (!levels.empty()) {
    auto result = session->startLevel(levels[0]);
    // consume(result); render(session->getSnapshot());
}
// In each frame: update(ms), consume events; dispatch queued commands;
// then render a fresh snapshot. All calls on the UI main thread.
```

界面退出时销毁 session；重开直接调用 restart() 并清空表现状态；重新选关可创建新会话或 startLevel(config)，不得同时运行两个逻辑时钟。菜单返回时停止当前更新回调。不要将 `unique_ptr` 对象交给 Cocos 引用计数。

## 10. 最小对接验收脚本（人工/自动测试均可参考）

使用正式第一关，0ms 有 R1、R2。A 可以编写通过合法移动/交互构造状态的测试辅助函数，B 用相同流程实际操作。每一步读取快照，不能在生产代码中直接设置持物、分数或位置。

1. `startLevel(level1)`：Running、score=0、elapsed=0、player=(4,4)/Up、空手；先 LevelStarted，随后两个 OrderCreated。
2. 移动并面向 L，E 获取 Raw Lettuce；在持物时面对供料箱再 E，HandOccupied，原食材不丢失。
3. 面向 K，E 放入食材；空手再次 E 返回 Processing；`update(1999)` 尚未完成，`update(1)` 发 ProcessingCompleted，状态 Chopped。取走。
4. 用 W 暂存或先把空盘放入 A 后再处理蔬菜（注意单件持有）；在 A 盘中加入 Chopped Lettuce，再取料切配并加入 Chopped Tomato；顺序任意。取盘后 `ItemKind::Plate`，两份加工食材。
5. 面向 S，E 正确交付 R1：score=100、servedCount=1、只移除对应 R1 订单、持物 None，OrderServed 分差=100。其余订单仍有效（只要未超时）。
6. 按 Esc 暂停，记录所有剩余时间；调用 `update(10000)`，快照时钟与分数不变；继续，再推进 1000ms，时间正确扣减。
7. 重开：0ms、0分、空手、空工位、出生点与初始订单、ID 恢复；推进至关卡截止并尝试移动/交互，均拒绝，得分保持不变。

M2 追加 ARCHITECTURE 第 7 节 T01–T14 全套验收，重点覆盖鸡肉成熟/烧焦、清理、完整三道菜、两关达标、同类订单最早到期优先、跨多个计时边界、暂停与重开。测试通过前不得宣布课程基础功能全部完成。

## 11. 变更与交付

接口修改流程：发现真实阻塞 → 提出最小差异及理由 → 双方确认 → A 更新头文件及本文 → 同步到共享基线 → 各自编译测试。未经确认不得新增公共枚举、删除字段或改变含义。允许内部类名、私有函数及 UI 样式自由调整。若实际仓库工具链有冲突，优先保持公开合同和现有工程，记录最小兼容改动；不重新设计玩法。

提交时 A 负责 Core、Shared、Tests、共享构建及规则说明；B 负责 UI、Levels、资源与交互说明。分别保留真实 Git 提交及 AI 对话。本文的代码声明已经给出，核心实现、完整构建和 GUI 运行仍须由双方 Codex 在真实仓库中完成并验证。
