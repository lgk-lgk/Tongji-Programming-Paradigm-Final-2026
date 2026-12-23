# 队友环境复现

## 安装组件

| 组件 | 本机验证基准 | 获取方式 |
|---|---|---|
| Cocos2d-x | 3.17.2 完整 Windows 可用发行 ZIP | [Cocos 官网](https://www.cocos.com/cocos2dx-download) · [3.17.2 发布公告](https://forum.cocosengine.org/t/cocos2d-x-v3-17-2-released/46671) |
| Visual Studio Community 或 Build Tools | 2026 18.5.0，已装实例 18.5.11709.299 | [Visual Studio 官网](https://visualstudio.microsoft.com/downloads/) |
| C++ 工具集 | Desktop development with C++，MSVC v145 x64/x86，工具目录 14.50.35717 | [Microsoft 组件清单](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools) |
| Windows SDK | 在 Installer 勾选 Windows 11 SDK 10.0.26100 系列，构建 SDK 目录 10.0.26100.0 | [Microsoft 组件清单](https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools) |
| CMake 和 MSBuild | C++ CMake tools for Windows，实测 CMake 4.2.3-msvc3、MSBuild 18.5.4 | [CMake 4.2 生成器说明](https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html) |
| Git for Windows | 2.53.0.windows.2 | [Git 官网](https://git-scm.com/download/win) |
| Release 运行库 | Visual C++ v14 Redistributable x86 | [微软官方下载](https://aka.ms/vc14/vc_redist.x86.exe) |

优先选择相同工具链和 SDK。下载页可能提供更新的 VS 2026 维护版本。若实际选到不同的编译器维护版本，记录其版本，在新目录重新完成 Debug 和 Release 验证。此处使用 Windows 桌面 CMake 流程，Python、Cocos Console 和 Android 工具链均无需参与构建。

上表为 12 月 16 日交付版的环境。12 月 23 日界面候选版使用更新后的 Visual Studio 2026 18.13.12514.329、MSVC 19.52.37032、CMake 4.3.1-msvc1，SDK 仍使用 10.0.26100.0。CMake 更新后如果旧缓存提示找不到 `share/cmake-4.2/Modules`，用 `-BuildRoot .\build\fresh` 从新目录配置。

## 正式游戏复建

甘翔可先在 Windows 10/11 上解压课程总包，双击 `Windows/KitchenRush.exe` 核对随包版本。随后从总包目录在 PowerShell 中执行以下命令，将同一版源码检出到一处新的项目目录。示例的 `D:\Dev\CocosDev` 可改为本机工作目录。

```powershell
$bundle = (Get-ChildItem -LiteralPath .\Git -Filter 'KitchenRush-Git-History-*.bundle' -File | Select-Object -First 1).FullName
$project = 'D:\Dev\CocosDev\KitchenRush'
git init $project
git -C $project bundle verify $bundle
git -C $project fetch $bundle 'refs/heads/integration/game:refs/heads/integration/game'
git -C $project switch integration/game
git -C $project rev-parse HEAD
Set-Location -LiteralPath $project
```

把 `rev-parse HEAD` 输出与总包 `README-SUBMISSION.txt` 中的提交核对。也可从总包的 `Source/KitchenRush-Source` 取源码快照。安装上表的 C++ 工具链与同版引擎。默认布局下执行以下命令即可重新构建和启动正式游戏。

```powershell
.\build.ps1 -Target KitchenRush -Configuration Release -BuildRoot .\build\second-device
.\run.ps1 -Target KitchenRush -Configuration Release -BuildRoot .\build\second-device
```

程序位于 `build\second-device\Environment\game\Release\KitchenRush.exe`。引擎位置不同时，为第一条命令加上 `-EngineRoot '实际的引擎目录'`。需要复跑窗口测试时，沿用 [README.md](README.md) 的 CMake、CTest 命令，并把构建目录改为 `build/second-device/Environment`。

第二台电脑需记录实际工具链、提交、构建和启动结果，再按 [ACCEPTANCE_REPORT.md](Docs/ACCEPTANCE_REPORT.md) 的人工步骤试玩。

## 引擎与项目布局

1. 在非同步位置建一个较短的英文路径，例如 `D:\Dev\CocosDev`。磁盘和父目录可按电脑实际情况调整。
2. 将正式项目放入 `CocosDev\KitchenRush` 或同级的其他目录。从 Cocos 官方下载页选择 3.17.2。发行压缩包内应包含 `cocos`、`external`、`templates` 和 `tests`。
3. 在 `CocosDev\Engines` 解压完整发行包。默认引用的目录为 `CocosDev\Engines\cocos2d-x-3.17.2`。若已有同版引擎，使用脚本的 `-EngineRoot` 参数指定该目录。
4. 项目 Git 仓库内保留 `Classes`、`Resources`、`Tests`、CMake 文件、脚本及文档。`src` 保存初期工具链验收示例。官方引擎和其外部库留在同级引擎目录。

本机从 Cocos 官方 CDN 获取的 ZIP 为 338,660,178 字节。以下 SHA-256 是本机对该文件的计算值，可用于两台电脑比对同一压缩包。

```text
621D8C526C3AEF71AF7C024C61CE320040CF0FA0D79C30743B6947B461C2C407
```

```powershell
Get-FileHash -Algorithm SHA256 .\cocos2d-x-3.17.2.zip
git --version
```

3.17.2 与课程中文手册的 3.17 系列相同，Windows 依赖也包含可直接使用的 x86 库。4.0 的 Windows 文档使用不同的模板/API 基线。当前项目固定 3.17.2。 [课程指定中文手册](https://docs.cocos.com/cocos2d-x/manual/zh/) · [v4 Windows 文档](https://docs.cocos2d-x.org/cocos2d-x/v4/zh/installation/Windows.html)

## 早期工具链验收

以下命令用于 `CocosEnvironmentTest` 与引擎官方示例的环境检查。正式游戏使用前文的 `KitchenRush` 目标。

```powershell
.\build.ps1 -Configuration Debug
.\run.ps1 -Configuration Debug

.\build.ps1 -Configuration Release
.\run.ps1 -Configuration Release

.\build.ps1 -OfficialTests -Configuration Debug
```

官方示例默认在 `build\msvc\Official\bin\cpp-tests\Debug\cpp-tests.exe`。从其所在目录启动，进入菜单中的图形示例，确认画面与返回按钮正常。独立测试工程默认在 `build\msvc\Environment\run\<配置>\`，启动后确认可见标题，两次点击 **Add 1** 后计数依次为 1 和 2，**Close** 可以退出。

新构建目录复验使用同一份源码，CMake 将在空目录创建全新构建文件。

```powershell
.\build.ps1 -Configuration Release -BuildRoot .\build\clean-release
.\run.ps1 -Configuration Release -BuildRoot .\build\clean-release
```

如果引擎放在其他路径，向每次构建命令增加 `-EngineRoot 'X:\Dev\Engines\cocos2d-x-3.17.2'`。脚本默认通过 `vswhere` 找到 VS 实例，必要时用 `-VSInstallPath` 指定安装目录，用 `-CMakePath` 指定 CMake 可执行文件。空间充足时可调整 `-Jobs`。

## 已发现的兼容性问题

- 旧 Cocos2d-x CMake 模块包含早期策略版本要求。当前搭配使用 `CMAKE_POLICY_VERSION_MINIMUM=3.5`，旧模块原始源码可保留。CMake 4.2 是 Visual Studio 18 2026 生成器的起始版本。 [CMake 4.0 兼容性变更](https://cmake.org/cmake/help/v4.0/release/4.0.html) · [CMake 生成器说明](https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html)
- 本机用 Ninja 构建旧式预编译头时遇到 `C1083`，切换到 Visual Studio 生成器。调试信息用 `/Z7`，保留 Debug 构建的符号信息。 [Microsoft C1902 文档](https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-1/fatal-error-c1902)
- Windows 发行件的随包 DLL 是 x86，构建和运行时选用匹配架构。移交可执行程序时携带它同目录的 DLL 和 `Resources`，保留相应第三方许可文件。

- 官方 `cpp-tests` 还需要 Visual C++ 2012 Update 4 x86（11.0.61030.0，提供 `MSVCR110.dll`）和 Visual C++ 2013 x86（12.0.40664.0，提供 `MSVCR120.dll`）。从 Microsoft 下载安装或按应用局部部署方式提供微软签名的同架构运行库。此要求来自官方示例所用的音频与网络依赖，自建 Release 只依赖 v14 x86 运行库。 [Microsoft 历史运行库下载](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist#unsupported-legacy-versions) · [应用局部部署](https://learn.microsoft.com/en-us/cpp/windows/choosing-a-deployment-method)
- 脚本默认使用一个 MSBuild 节点并关闭节点复用。多节点模式在本机曾停在检查构建系统之后。 [MSBuild 参数说明](https://learn.microsoft.com/en-us/visualstudio/msbuild/msbuild-command-line-reference)
