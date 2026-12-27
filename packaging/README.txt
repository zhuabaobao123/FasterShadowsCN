Faster Shadows - Multi-Language Menu (1.0.0)
===========================================

A companion SKSE plugin that translates the SKSE Menu Framework settings page
of "Faster Shadows" (Nexus Mods 200708). The latest Faster Shadows source is
not public, so this patch uses a runtime hook and never modifies the original
DLL or INI.

Links
-----
- Nexus Mods: https://www.nexusmods.com/skyrimspecialedition/mods/205764
- Source code: https://github.com/zhuabaobao123/FasterShadowsCN
- Original mod: https://www.nexusmods.com/skyrimspecialedition/mods/200708

Features
--------
- Does not modify FasterShadows.dll or FasterShadows.ini.
- Replaces only FasterShadows.dll's GetProcAddress import at runtime and wraps
  the text-carrying SKSE Menu Framework exports; all other calls are forwarded
  untouched.
- All translations live in an external JSON file. Replace or delete
  SKSE/Plugins/FasterShadowsCN.json to change language or restore English.
- Included languages: English, Simplified Chinese, Traditional Chinese,
  Japanese, Korean, Russian, German, French, Spanish.
- No hardcoded game offsets: built with CommonLibSSE-NG and Address Library
  compatibility, so it follows Faster Shadows across supported Skyrim SE/AE
  versions (for example 1.5.97, 1.6.1170, 1.6.1179 and 1.7.104).
  Skyrim VR is not supported, matching Faster Shadows itself.
- Contains no original Faster Shadows files and does not redistribute them.

Requirements
------------
- SKSE64 matching your game version and Address Library
- SKSE Menu Framework 3.x
  (in SKSEMenuFramework.ini, enable the matching [Fonts] option as needed:
   EnableChinese=true for Simplified/Traditional Chinese,
   EnableJapanese=true for Japanese, EnableKorean=true for Korean,
   and EnableCyrillic=true for Russian. German, French and Spanish
   generally work with the default Latin character set.)
- Faster Shadows 1.1.8 (tested with 1.1.8; other 1.1.x builds should work
  unless the original menu strings change)

Installation
------------
Install with Mod Organizer 2 or Vortex and select your language in the FOMOD
installer.

Manual installation: copy core/SKSE/Plugins/FasterShadowsCN.dll to
Data/SKSE/Plugins, then copy lang/<code>/SKSE/Plugins/FasterShadowsCN.json to
Data/SKSE/Plugins/FasterShadowsCN.json. Language codes: en, zh-CN, zh-TW, ja,
ko, ru, de, fr, es.

Notes
-----
- Log file:
  Documents/My Games/Skyrim Special Edition/SKSE/FasterShadowsCN.log
- If a future Faster Shadows update changes an English UI string, that line
  falls back to English until the new key is added to the JSON.
- Delete FasterShadowsCN.json to disable all text replacement.

License
-------
GPL-3.0-or-later. This plugin links CommonLibSSE-NG; see COPYING.txt and
EXCEPTIONS.md. The complete corresponding source code is included in the
Source folder of this archive.

Credits
-------
- Faster Shadows by Asciim0v
- SKSE Menu Framework by QTR-Modding
- CommonLibSSE-NG by alandtse and contributors
- Translation patch: community localization
