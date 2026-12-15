# 《今晚不打烊》界面与交互

## 编译界面预览

使用成员 A 的环境验证包所指定的 Cocos2d-x 3.17.2、Visual Studio 2026、MSVC v145 和 Windows SDK 10.0.26100.0，目标平台为 Win32。以下命令从项目根目录运行，`$engineRoot` 指向解压后的完整发行包，`$contractDir` 指向共享的 `GameContract.h` 所在目录。共享头文件进入工程后，可省略 `KITCHEN_CONTRACT_DIR` 参数，默认使用 `Classes/Shared`。

```powershell
cmake -S Classes/UI/Preview -B build/ui-preview -G 'Visual Studio 18 2026' -A Win32 -T 'v145,host=x64' `
  -DCMAKE_SYSTEM_VERSION=10.0.26100.0 -DCMAKE_POLICY_VERSION_MINIMUM=3.5 `
  -DCMAKE_TRY_COMPILE_CONFIGURATION=Release `
  '-DCMAKE_C_FLAGS_DEBUG=/Z7 /Od /Ob0 /MDd /RTC1' '-DCMAKE_CXX_FLAGS_DEBUG=/Z7 /Od /Ob0 /MDd /RTC1' `
  "-DCOCOS2DX_ROOT_PATH=$engineRoot" "-DKITCHEN_CONTRACT_DIR=$contractDir"
cmake --build build/ui-preview --config Release --target KitchenRushPreview KitchenRushPreviewChecks -- /nr:false
ctest --test-dir build/ui-preview -C Release --output-on-failure
.\build\ui-preview\run\Release\KitchenRushPreview.exe
```

预览窗口标有「Mock 界面预览」。脚本的 R1 操作顺序是取盘、放到装盘台、分别领取并切配生菜和番茄、依次装盘、取盘、出餐。初始订单随选关变化。这个脚本用于检查界面反馈、持物、切配、计分、关卡进程和状态复位。完整菜谱判定、加热规则、后续订单和关卡平衡以成员 A 的核心为准。

## 交互与状态

主菜单提供开始、操作说明和退出。两关直接可选，过场展示时长和目标分。游戏中按 WASD 或方向键移动，按 E 与正前方一格的工位交互，按 Esc 暂停或继续。暂停界面可重开和返回菜单，结算界面可重开、选关和返回菜单。

每帧先将时间转换为整数毫秒并保留小数余量，再推进会话、消费事件、按顺序分发输入并渲染快照。角色位置、朝向、持物、订单、加工进度和得分从快照读取。重复按键、角色插值和反馈停留时间由界面掌握。暂停、失焦、重开及离场清空待处理的移动和交互。

地图行坐标由向下映射到 Cocos 的向上坐标。使用文字和进度条共同表达占用、加工、可取走和烧焦。订单卡展示菜名、加工方式和独立倒计时。临期加上「急」字。正前方若是工位，则显示高亮边框和工位名称。

## 正式接入

成员 A 的入口调用 `kitchen::makeKitchenScene(kitchen::createGameSession)`。在正式目标中登记 `Classes/Levels/LevelCatalog.cpp`、`Classes/UI/InputController.cpp`、`Classes/UI/KitchenScene.cpp` 与 `Classes/UI/KitchenText.cpp`，并把正式共享目录加入头文件搜索路径。预览目标单独编译 `Classes/UI/Preview` 内的入口和 Mock。正式目标链接真实工厂，工厂缺失时链接失败。
