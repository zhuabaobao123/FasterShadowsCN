Faster Shadows 简体中文菜单（Hook 汉化）
========================================

本插件为「更快的阴影 Faster Shadows」(Nexus 200708) 的独立汉化补丁。
作者未公开最新源码，因此采用运行时 Hook 方式：

相关链接
--------
Nexus Mods 页面:
  https://www.nexusmods.com/skyrimspecialedition/mods/205764
GitHub 源码:
  https://github.com/zhuabaobao123/FasterShadowsCN
原版模组:
  https://www.nexusmods.com/skyrimspecialedition/mods/200708

- 不修改原版 FasterShadows.dll 与 FasterShadows.ini。
- 在运行时替换 FasterShadows.dll 对 SKSEMenuFramework.dll 的
  GetProcAddress 调用，只拦截带文字的菜单导出函数：
  AddSectionItem、igTextDisabledV、igTextWrappedV、igSeparatorText、
  igCheckbox、igBeginCombo、igSliderInt、igSelectable_Bool。
- 英文原文继续作为 key，全部中文译文放在同目录的 FasterShadowsCN.json。
  删除或改名该 JSON 即可完全恢复英文界面。

依赖
----
- SKSE64
- Address Library for SKSE Plugins
- SKSE Menu Framework 3.x（共享 SMF 字体，本插件不内置字体）；
  在 SKSEMenuFramework.ini 的 [Fonts] 段按需启用：
  EnableChinese=true（中/繁中）、EnableJapanese=true（日文）、
  EnableKorean=true（韩文）、EnableCyrillic=true（俄文）。
  德文、法文、西班牙文通常可直接使用默认拉丁字符集。
- 更快的阴影 Faster Shadows 1.1.8（已在 1.1.8 实测）

兼容性
------
使用 CommonLibSSE-NG + Address Library，不含硬编码游戏偏移，
不绑定特定游戏版本。支持 Faster Shadows 支持的 Skyrim SE/AE 版本
（例如 1.5.97、1.6.1170、1.6.1179、1.7.104）；
与原版 Faster Shadows 一样，不支持 Skyrim VR。

已部署位置
----------
SKSE/Plugins/FasterShadowsCN.dll
SKSE/Plugins/FasterShadowsCN.pdb
SKSE/Plugins/FasterShadowsCN.json

日志
----
Documents\My Games\Skyrim Special Edition\SKSE\FasterShadowsCN.log
首次进入菜单后，日志中应出现：
  patched FasterShadows' GetProcAddress import ... text shims active
  AddSectionItem path: Faster Shadows/Settings -> 更快的阴影/设置

构建
----
需要 xmake 3.0+、MSVC，以及 CommonLibSSE-NG v16.7.0 预编译包。
如预编译包不在本机旧路径，设置环境变量 COMMONLIBSSE_NG_DIR 指向
v16.7.0-all-msvc 目录：

  xmake f -c -y -p windows -a x64 -m releasedbg --vs=2026
  xmake build -y

打包多语言 FOMOD 安装包：
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1

FOMOD 包结构为 fomod/、core/、lang/<code>/SKSE/Plugins/ 和 Source/，
语言单选会只安装一份 lang/<code>/SKSE/Plugins/FasterShadowsCN.json。

nlohmann/json v3.12.0 单头文件已随源码置于 include\nlohmann\json.hpp，
其 MIT 许可位于 third_party\nlohmann-json\LICENSE.MIT。

许可
----
本插件链接 CommonLibSSE-NG（GPL-3.0-or-later），按 GPL-3.0-or-later 发布，
随附 COPYING.txt 与 EXCEPTIONS.md。
