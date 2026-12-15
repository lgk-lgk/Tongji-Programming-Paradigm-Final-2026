# Core 实现与验收

## 模块职责

| 模块 | 实现 |
| --- | --- |
| `GameSession` | 实现 `IGameSession`，先校验关卡，再提交新状态。它推进规则时钟、协调命令并返回值快照 |
| `GridMap` / `Player` | 地图按行分配工位 ID，用四邻接广度优先搜索检查工位可达。玩家封装朝向、坐标及单件持有 |
| `Workstation` | 虚函数处理不同工位的交互和计时。会话用 `unique_ptr` 管理工位，切配与加热共享加工状态转移 |
| `RecipeBook` | 配方表统一提供中文名、食材与分数。装盘校验多重集合子集，出餐用 `std::is_permutation` 比较完整配方 |
| `OrderManager` | 按时间表生成订单，按 ID 顺序处理超时，并按截止时间和 ID 选取交付订单 |

`update` 依次处理经过的各个毫秒边界。同一时刻先判断关卡结束，再依次处理订单超时、工位状态变化与新订单。两次临界点之间只更新时钟。暂停冻结同一个时钟，重开用所存关卡配置重建状态及 ID。

## 复现

已在 Visual Studio 2026 Community、MSVC 19.50.35729（v145）、Windows SDK 10.0.26100.0 和 CMake 4.2.3-msvc3 上验证。C++17，编译器宿主 x64，目标 Win32。独立测试入口只需要 CMake 和 C++ 工具链。根工程使用既有 Cocos2d-x 3.17.2。

在仓库根目录用上述版本的 CMake 和 CTest 执行以下命令。

```powershell
cmake -S Tests -B build/core-m2 -G 'Visual Studio 18 2026' -A Win32 -T 'v145,host=x64' -DCMAKE_SYSTEM_VERSION:STRING=10.0.26100.0
cmake --build build/core-m2 --config Debug --parallel 1 -- /nr:false
ctest --test-dir build/core-m2 -C Debug --output-on-failure
cmake --build build/core-m2 --config Release --parallel 1 -- /nr:false
ctest --test-dir build/core-m2 -C Release --output-on-failure
ctest --test-dir build/core-m2 -C Release -R '_route$' --verbose
```

## 2026-12-15 验收结果

| 验收 | 对应测试 |
| --- | --- |
| 接口基线 | `kitchen_contract` |
| T01 地图校验、T02 移动、T03 单件持有、T04 切配 | `kitchen_t01_maps`、`kitchen_m1_interaction`、`kitchen_m1_cutting` |
| T05 加热、T06 清理和台面、T07 配方及装盘、T08 交付 | `kitchen_t05_heating` 至 `kitchen_t08_delivery`，另有 `kitchen_m1_salad` |
| T09 多订单、T10 截止顺序、T11 暂停、T12 结束和重开、T13 分段推进一致性 | `kitchen_t09_orders` 至 `kitchen_t13_time_slices`，另有 `kitchen_m1_lifecycle` |
| 两关达标路线 | `kitchen_level1_route`、`kitchen_level2_route` |

M0 的环境示例 Debug 构建成功，合同测试 1/1。M1 的独立 Debug 测试 5/5。M2 在新目录 `build/core-m2` 中从源码配置和构建，Debug、Release 各 17/17。根工程的环境示例 Debug 目标也已重新构建，根工程注册的同一套测试 17/17。Cocos2d-x 的旧版 CMake 声明产生弃用提示，现有构建脚本仍可成功完成构建。

| 关卡 | 通过公开 API 实际交付的菜品及发生时刻 | 结算 |
| --- | --- | ---: |
| 街角小馆 | R1 10,750 ms，R2 21,650 ms | 240 / 240 |
| 深夜食堂 | R3 14,550 ms，R1 24,550 ms，R2 35,150 ms | 420 / 420 |

路线测试使用 `INTERFACE.md` 第 8 节的数据副本。每步成功移动计入 150 ms，两关都推进到关卡截止并检查达标结算。测试在纯 C++ 会话中运行，正式 GUI 和成员 B 的关卡模块待联调。两关的连击开关均为 `false`，已检查基础分与零连击字段。启用连击及 T14 的奖励分支属于 M3 扩展。

本机日志位于仓库的 `logs/`，其中 `m2-core-ctest-Debug.log`、`m2-core-ctest-Release.log` 与 `m2-core-routes.log` 对应上述测试记录。
