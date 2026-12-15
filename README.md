# Tongji-Programming-Paradigm-Final-2026
同济大学2026程序设计范式期末项目-限时餐厅

## 《今晚不打烊》（Kitchen Rush）

| 文档 | 内容 |
| --- | --- |
| [GAME_DESIGN.md](Docs/GAME_DESIGN.md) | 游戏规则、菜谱和两关配置 |
| [ARCHITECTURE.md](Docs/ARCHITECTURE.md) | 成员分工、模块边界和里程碑 |
| [INTERFACE.md](Docs/INTERFACE.md) | 双方共用的调用合同与验收口径 |
| [GameContract.h](Classes/Shared/GameContract.h) | 唯一公共 C++ 头文件 |
| [COLLABORATION.md](Docs/COLLABORATION.md) | 启动包 README 中的协作及课程说明 |
| [ENVIRONMENT_SETUP.md](ENVIRONMENT_SETUP.md) | 已验证的 Windows 工具链与复现步骤 |
| [CORE_DESIGN.md](Docs/CORE_DESIGN.md) | 核心模块、验收结果和两关达标路线 |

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
