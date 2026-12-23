# 《今晚不打烊》 Kitchen Rush

同济大学 2026 年《程序设计范式》期末项目。一款两关的单人限时餐厅游戏。

![《今晚不打烊》主菜单](Docs/screenshots/kitchen-rush-menu.png)

[查看实际厨房画面](Docs/screenshots/kitchen-rush-service.png)

## 开始游戏

在 Windows 10/11 上完整解压 Release 包，双击包内的 `KitchenRush.exe`。保留相邻的 DLL 与 `Resources`，其中包含中文字体。正式窗口使用真实游戏会话。

| 输入 | 操作 |
| --- | --- |
| WASD 或方向键 | 单格移动。按住方向约每 150 ms 移动一次。撞工位时仍可转向 |
| E | 对正前方一格的工位取料、放置、取走、装盘、交付或清理 |
| Esc | 暂停或继续。暂停时可重开本局或返回主菜单 |

街角小馆限时 180 秒，目标 240 分。深夜食堂限时 210 秒，目标 420 分。先取空盘并放到装盘台。沙拉需要切配生菜和番茄，鸡排需要切配后加热的鸡肉，鸡肉能量碗还需要一份切配生菜。鸡肉加热 5 秒成熟，再过 4 秒烧焦。焦物可取走并投入垃圾桶。

选关页的「连击奖励」默认关闭。开启后，30 秒内连续出餐在第 2 单加 20 分，从第 3 单起每单加 40 分。HUD 显示连击数、上次奖励和接续时间。

## 从源码构建正式游戏

使用 Cocos2d-x 3.17.2、C++17、Visual Studio 2026 MSVC v145、Windows SDK 10.0.26100.0 与 CMake 4.2 或更新版本，目标 Win32。引擎安装在与仓库同级的 `Engines\cocos2d-x-3.17.2`，也可传入 `-EngineRoot`。CMake 更新后用 `-BuildRoot .\build\fresh` 新建构建目录。详见 [ENVIRONMENT_SETUP.md](ENVIRONMENT_SETUP.md)。

```powershell
$buildRoot = '.\build\playtest'
.\build.ps1 -Target KitchenRush -Configuration Release -BuildRoot $buildRoot
.\run.ps1 -Target KitchenRush -Configuration Release -BuildRoot $buildRoot
.\package-release.ps1 -BuildRoot $buildRoot
```

上例的运行目录为 `build\playtest\Environment\game\Release`。包脚本将程序、DLL、字体和许可写到 `dist`，目录与 ZIP 以当前源码提交命名。Debug 调试时将 `-Configuration` 改为 `Debug`。

## 运行验证

纯 C++ 检查可按文末命令独立运行。在能打开 OpenGL 窗口的 Windows 上，还可用 Visual Studio 自带的 CMake、CTest 对已经配置过的根工程执行窗口集成测试。

```powershell
cmake -S . -B build/playtest/Environment -DKITCHEN_ENABLE_GUI_TESTS=ON
cmake --build build/playtest/Environment --config Release --target KitchenRushGuiAcceptance kitchen_contract_test kitchen_core_tests --parallel 1 -- /nr:false
ctest --test-dir build/playtest/Environment -C Release --output-on-failure
```

图形验收运行与正式版共享的场景和真实会话，向 Cocos 事件分发器送入键盘事件，检查实际节点与快照，并保存渲染帧。成员 B 的独立预览检查命令见 [UI_DESIGN.md](Docs/UI_DESIGN.md)。验收范围、课程要求与人工复核见 [ACCEPTANCE_REPORT.md](Docs/ACCEPTANCE_REPORT.md)。

## 项目文档

| 文档 | 内容 |
| --- | --- |
| [GAME_DESIGN.md](Docs/GAME_DESIGN.md) | 游戏规则、菜谱和两关配置 |
| [ARCHITECTURE.md](Docs/ARCHITECTURE.md) | 成员分工、模块边界和里程碑 |
| [INTERFACE.md](Docs/INTERFACE.md) | 双方共用的调用合同与验收口径 |
| [GameContract.h](Classes/Shared/GameContract.h) | 唯一公共 C++ 头文件 |
| [COLLABORATION.md](Docs/COLLABORATION.md) | 启动包 README 中的协作及课程说明 |
| [ENVIRONMENT_SETUP.md](ENVIRONMENT_SETUP.md) | 已验证的 Windows 工具链与复现步骤 |
| [CORE_DESIGN.md](Docs/CORE_DESIGN.md) | 核心模块、验收结果和两关达标路线 |
| [FINAL_ARCHITECTURE.md](Docs/FINAL_ARCHITECTURE.md) | 实际类设计、规则顺序与 C++ 特性 |
| [DEFENSE_GUIDE.md](Docs/DEFENSE_GUIDE.md) | 两人答辩的演示顺序与代码问答 |
| [ACCEPTANCE_REPORT.md](Docs/ACCEPTANCE_REPORT.md) | 课程要求、实测证据与待人工验证项 |
| [ASSET_LICENSES.md](Docs/ASSET_LICENSES.md) | 字体、引擎及运行依赖的来源与许可 |

### 环境验证

使用 Cocos2d-x 3.17.2、C++17 和 MSVC 的 Win32 目标。在仓库目录执行以下命令。引擎安装在同级 `Engines\cocos2d-x-3.17.2`，也可以向构建脚本传入 `-EngineRoot`。

```powershell
.\build.ps1 -Configuration Debug
.\run.ps1 -Configuration Debug
```

`CocosEnvironmentTest` 是沿用的环境验收窗口。点击 **Add 1** 验证计数，点击 **Close** 退出。正式 `KitchenRush` 目标由 `Classes/UI/ui_sources.cmake` 和 `Classes/Levels/levels_sources.cmake` 提供各自的显式源码列表。两个清单分别设置 `KITCHEN_UI_SOURCES` 和 `KITCHEN_LEVEL_SOURCES`，条目使用 `CMAKE_CURRENT_LIST_DIR` 拼接源码路径。正式目标链接 `KitchenRushCore`。

### 单独运行纯 C++ 测试

在可调用仓库所用版本 CMake 的 PowerShell 中运行。Visual Studio 自带的 CMake 和 CTest 位置见环境配置及 `build.ps1`。

```powershell
cmake -S Tests -B build/core -G "Visual Studio 18 2026" -A Win32 -T 'v145,host=x64'
cmake --build build/core --config Debug --parallel 1 -- /nr:false
ctest --test-dir build/core -C Debug --output-on-failure
```
