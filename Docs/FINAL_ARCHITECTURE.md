# 正式版架构与类设计

## 从入口到一帧游戏

```mermaid
flowchart LR
    Bind[KitchenMain] --> View[KitchenScene]
    Input[InputController] --> View
    View --> Api[IGameSession]
    Api --> Core[GameSession]
    Core -->|快照与事件| View
```

`KitchenMain.cpp` 将 `createGameSession` 作为工厂传入 `makeKitchenScene`。正式版链接 `KitchenRushCore` 和 `KitchenRushView`。预览有独立的 CMake 入口和 `PreviewMain.cpp`，窗口验收目标复用正式版的两个库。

| 源码 | 职责、所有权及交互 |
| --- | --- |
| `Classes/Shared/GameContract.h` | 公开 `IGameSession`、配置、命令结果、事件和快照。快照按值返回，允许界面缓存 |
| `Classes/Levels/LevelCatalog.cpp` | `makeLevels` 返回两套原创网格、订单计划和目标。连击模式只改选中关卡的本局配置副本 |
| `Classes/UI/KitchenScene.cpp` | 管理场景、单个会话及菜单导航。用 `unique_ptr` 持有会话。Cocos 树拥有节点，成员中的绘制指针用于访问当前页面 |
| `Classes/UI/KitchenArt.cpp` | 用 DrawNode 绘制店面、两种厨房地面、工位和道具。场景创建时绘制墙地与工位，逐帧更新选中、加工、角色与道具，状态统一读取会话快照 |
| `Classes/UI/InputController.cpp` | 把按下沿和按住方向转换成队列中的指令。最后仍按住的方向优先，失焦与场景退出清除输入 |
| `Classes/Core/GameSession.cpp` | 组合地图、玩家、工位和订单。协调时钟、指令及结算。进入新关或重开时重建一局的可变状态 |
| `Classes/Core/GridMap.cpp`、`Player.h` | 网格校验、工位 ID、位置朝向和手持槽位。BFS 检查每种必要工位均有可走到的相邻格 |
| `Classes/Core/Workstation.cpp` | 取料、加工、装盘、出餐、暂存与清理派生工位。切配和加热复用加工状态机，加热额外维护熟后焦化边界 |
| `Classes/Core/RecipeBook.cpp`、`OrderManager.cpp` | 以食材状态及数量判定配方。多张同菜订单先按截止时刻、再按 ID 匹配。出餐只消费一盘和一张订单 |

键盘监听只入队。每帧保留不足 1 ms 的小数余量，再推进会话时钟及处理指令。角色的屏幕插值由场景处理，碰撞与朝向始终读逻辑坐标。切换页面延后到下一帧，场景退出取消调度、移除监听并释放会话。

## 规则时间与计分

工位时间由放入时间计算，切配边界为 2,000 ms，加热边界为 5,000 与 9,000 ms。订单由生成时刻加有效期计算截止。会话直接跳到最近边界，按终局、订单超时、工位加工、连击窗口、新订单的顺序处理，同毫秒相同类型事件使用稳定顺序。暂停冻结核心时钟。

基础分为 R1 100、R2 140、R3 180。连击开关默认关闭。开启时 `OrderServed` 的分差已含奖励，接着发一次 `ComboChanged`。30,000 ms 整仍可接续，30,001 ms 清零。无效出餐与订单超时中断连击，超时清零事件紧跟同刻首张超时订单。UI 总分读快照，加分提示读出餐事件。

## 课程 C++ 特性

| 特性 | 在本项目解决的问题 | 源码定位 |
| --- | --- | --- |
| 类与运行时多态 | 同一 `interact` 调度各类工位规则，真实场景依赖会话抽象接口 | `Workstation::interact`、`GameSession::interact`、`IGameSession` |
| STL 容器 | `vector` 持有工位、餐盘食材、事件及订单，`queue` 为地图邻接搜索提供先进先出遍历 | `GridMap::load`、`GameSnapshot`、`OrderManager` |
| 迭代器和标准算法 | 菜谱按多重集合匹配，过期订单从活跃容器批量移除 | `RecipeBook.cpp` 的 `std::is_permutation`、`OrderManager::expireAt` |
| RAII 与 `unique_ptr` | 会话随场景释放，重开时工位集合统一替换，避免界面承担工位所有权 | `KitchenScene::leave`、`GameSession::begin` |
| C++17 `std::optional` | 表达可能缺失的关卡、方向结果、地图和订单 ID，调用点明确校验 | `GameSession::startLevel`、`OrderManager::serve` |

增加菜谱通常先改 `RecipeBook` 和关卡订单配置，再增加装盘子集及交付测试。HUD 从 `RecipeInfo` 读配方和加工状态。新增工位时还需同步公共工位枚举、地图字符解码、工位工厂及界面显示。

核心设计与早期测试记录见 [CORE_DESIGN.md](CORE_DESIGN.md)。正式验收、包内容与人工复核见 [ACCEPTANCE_REPORT.md](ACCEPTANCE_REPORT.md)。
