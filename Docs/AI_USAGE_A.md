# 成员 A 的 AI 使用记录

| 阶段 | 对话与人工输入 | AI 辅助文件和用途 |
| --- | --- | --- |
| M0 | 李光楷在《程序设计范式》期末项目的开发对话提供启动包，指定复用本机环境、保存既有工程及协议，并要求按阶段构建、测试和提交 | Codex 核对启动包与远端，接入共享构建，整理 README 和文档索引，编写 Tests/ContractSmoke.cpp |
| M0 | 启动包提供已确认的设计与公共接口 | Docs/GAME_DESIGN.md、Docs/ARCHITECTURE.md、Docs/INTERFACE.md、Docs/COLLABORATION.md 和 Classes/Shared/GameContract.h 按启动包内容纳入版本控制 |
| M0 | 此前的环境配置对话已在本机验证 Cocos2d-x 3.17.2、Win32、MSVC 和 CMake | src/ 中的计数演示、构建脚本与环境说明沿用本机验收工程 |

课程提交时，成员 A 随本索引附上环境配置和本次开发的相关对话记录，并结合源码说明 AI 辅助部分的实现与验收。

M0 验证通过：Win32 Cocos2d-x Debug 目标实际编译链接，独立共享头文件测试通过（CTest 1/1）。

## M1 沙拉出餐闭环

| 对话要求 | AI 辅助的模块 |
| --- | --- |
| 按公共合同完成成员 A 的纯 C++ 闭环 | `Classes/Core/` 包含会话、地图、玩家状态、工位、菜谱与订单的实现 |
| 以编译和真实测试验收 | `Tests/CoreTestSupport.h` 用公开接口模拟玩家行动，`Tests/CoreTests.cpp` 验证沙拉出餐、精确切配时刻、交互和会话生命周期 |

Windows Win32 Debug 独立测试构建通过，CTest 5/5。M1 测试通过公开接口从取料执行到沙拉交付记分。加热、台面和垃圾桶属于下一阶段。

## M2 完整基础规则

| 对话要求 | AI 辅助的模块 |
| --- | --- |
| 按接口补齐加工、工位、计分及订单时序 | `Classes/Core/Workstation.cpp` 实现熟与焦、暂存及丢弃，`Classes/Core/OrderManager.cpp` 明确同刻超时的 ID 发出顺序 |
| 自动化覆盖临界时刻、重开与两关达标 | `Tests/StationTests.cpp`、`Tests/SessionTests.cpp`、`Tests/CoreTestSupport.h` 和 `Tests/CMakeLists.txt` 实现并执行真实会话测试，`Docs/CORE_DESIGN.md` 记录覆盖范围和复现命令 |

原始对话保存在本次《今晚不打烊》开发对话。本机 `logs/AI_DIALOGUE_A_2026-12-15.md` 摘录关键用户指令和经核验的执行结果。课程披露请与本索引及阶段提交一并保留。

## M3–M4 集成与交付

| 对话要求 | AI 辅助的模块和核对方式 |
| --- | --- |
| 导入甘翔的分支并保持历史 | `feature/ui` 由通过校验的原始 bundle 导入。`06f3b6f` 保留双方父提交。公开合同逐字节校验 |
| 从正式界面接入真实规则 | `Classes/UI/KitchenMain.cpp`、UI 和 Levels 清单、根 CMake、`build.ps1`、`run.ps1`。编译与启动走真实工厂 |
| 实际窗口验收与使用体验 | `Tests/GuiAcceptance.cpp` 经 Cocos 事件、场景更新和可见文本核验。`KitchenScene.cpp` 接入中文字体，并修复清理与超时提示的优先级 |
| 基础版通过后增加可选连击 | `GameSession.cpp`、`KitchenScene.cpp`、`KitchenText.cpp`、`Tests/ComboTests.cpp` 和 GUI 用例。选关默认关闭 |
| 汇总交付与答辩 | `package-release.ps1`、`README.md`、`Docs/FINAL_ARCHITECTURE.md`、`Docs/ACCEPTANCE_REPORT.md`、`Docs/DEFENSE_GUIDE.md` 与素材许可记录 |

正式版的纯逻辑、图形回归及人工复核范围记录在验收报告。课程总包 `AI-Records/A/A-Development-Dialogue.md` 附成员 A 的开发指令与 AI 回复原文，并保留早期阶段文件。`AI-Records/B/` 附甘翔随交付包提供的对话正文。原始 A 会话保留在项目对话中。

## 2026-12-23 界面改版

| 对话输入 | AI 辅助文件与内容 |
| --- | --- |
| 李光楷指出初版画面粗糙，要求提升视觉质量并准备 GitHub 交付 | Codex 协助设计夜间小馆的视觉方向，编写 `Classes/UI/KitchenArt.cpp` 的 DrawNode 插画、工位、角色和食材图形 |
| 实际测试改版后界面 | Codex 修改 `Classes/UI/KitchenScene.cpp` 的菜单、地图预览、订单、计分、提示和结果界面，通过 Cocos 窗口回归检查交互和状态 |

本轮相关对话原文保存在 `logs/AI_DIALOGUE_VISUAL_2026-12-23.md`，与前序记录一并留作课程披露。试玩和答辩由项目成员完成。
