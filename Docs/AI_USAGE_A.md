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
