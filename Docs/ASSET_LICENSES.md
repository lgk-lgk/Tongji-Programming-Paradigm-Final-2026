# 界面素材与许可

| 内容 | 来源和使用方式 |
| --- | --- |
| 两关地图 | 团队启动包中已确认的原创地图和订单配置 |
| 厨房、店面、角色及道具图形 | 初版由甘翔用 Cocos2d-x DrawNode 绘制。视觉改版由李光楷提出需求，Codex 协助编写 `Classes/UI/KitchenArt.cpp` 的程序化图形。图形随源码维护，无外部美术素材文件 |
| 中文字体 | 正式版分发未修改的 Noto Sans CJK SC Regular 2.004，SIL Open Font License 1.1。字体与许可位于 `Resources/Fonts/`。独立预览保留系统字体回退 |
| Cocos2d-x 3.17.2 | 官方完整发行包，Cocos2d-x 采用 MIT 许可。运行包附发行包原始 `licenses/` 文本 |
| GLEW 与 zlib | `glew32.dll`、`zlib1.dll` 取自同一 Cocos2d-x 发行包。分别附 GLEW 和 zlib 许可 |
| GLFW 3.2.1、FreeType 2.5.5、Bullet 2.82 | 随 Cocos 构建所带的预编译依赖，许可分别为 zlib、FreeType Project License、zlib。补充许可位于 `ThirdParty/Notices/` |
| Visual C++ x86 运行库 | `msvcp140.dll` 与 `vcruntime140.dll` 取自 Visual Studio 2026 的 `Microsoft.VC145.CRT` 发布目录，依 Microsoft 软件许可条款分发。Windows 自带 Universal CRT |

Noto 字体来自上游 `Sans2.004` 标签的 `Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf`。随包字体的 SHA-256 为 `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`。许可原文与字体并列。 [Noto 上游版本](https://github.com/notofonts/noto-cjk/releases/tag/Sans2.004)

引擎保持独立安装，运行包附原始许可而团队源码位于 `Classes/`、`src/` 和 `Tests/`。GLFW 与 Bullet 通告摘自引擎附带的 Windows 头文件。FreeType 采用对应版本的 FTL 原文。 [Cocos2d-x 官方源码](https://github.com/cocos2d/cocos2d-x/tree/cocos2d-x-3.17.2) · [FreeType 2.5.5 许可证](https://github.com/freetype/freetype/blob/VER-2-5-5/docs/FTL.TXT)

应用本地部署的 Microsoft 组件由 `package-release.ps1` 从 Visual Studio 的再分发目录复制。 [Microsoft 再分发说明](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files)
