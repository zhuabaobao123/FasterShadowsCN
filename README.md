# Faster Shadows - Multi-Language Menu

[![Nexus Mods](https://img.shields.io/badge/Nexus%20Mods-205764-da8e35)](https://www.nexusmods.com/skyrimspecialedition/mods/205764)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](COPYING.txt)

A runtime localization patch for [Faster Shadows](https://www.nexusmods.com/skyrimspecialedition/mods/200708) (Nexus Mods 200708). It translates the mod's SKSE Menu Framework settings page without modifying or redistributing the original DLL or INI.

## Links

- **Download and mod page:** [Nexus Mods 205764](https://www.nexusmods.com/skyrimspecialedition/mods/205764)
- **Source code:** <https://github.com/zhuabaobao123/FasterShadowsCN>
- **Original mod:** [Faster Shadows](https://www.nexusmods.com/skyrimspecialedition/mods/200708)

## Features

- Does not modify `FasterShadows.dll` or `FasterShadows.ini`.
- Replaces only `FasterShadows.dll`'s `GetProcAddress` import at runtime and wraps the text-carrying SKSE Menu Framework exports. All other calls are forwarded untouched.
- Stores translations in an external JSON file. Replace the JSON to change language, or delete it to restore the English menu.
- Includes English, Simplified Chinese, Traditional Chinese, Japanese, Korean, Russian, German, French and Spanish.
- Uses CommonLibSSE-NG with Address Library compatibility and no hardcoded game offsets.

## Component Status

This repository contains the testable source, language packs and FOMOD packaging scripts for **v1.0.0**. The local test build completed successfully with xmake. In-game testing on Skyrim SE 1.5.97 with Faster Shadows 1.1.8 produced no plugin warnings or errors; 29 translations and 8 text shims loaded successfully.

## Requirements

- SKSE64 matching your Skyrim version
- Address Library for SKSE Plugins
- SKSE Menu Framework 3.x
- Faster Shadows 1.1.8 (tested; other 1.1.x builds should work unless the original menu strings change)

Enable the matching font option in `SKSEMenuFramework.ini` under `[Fonts]`:

- Simplified/Traditional Chinese: `EnableChinese=true`
- Japanese: `EnableJapanese=true`
- Korean: `EnableKorean=true`
- Russian: `EnableCyrillic=true`
- German, French and Spanish generally work with the default Latin character set

## Compatibility

The plugin is built with CommonLibSSE-NG and Address Library and has no hardcoded game offsets. It follows Faster Shadows across its supported Skyrim SE/AE versions, including 1.5.97, 1.6.1170, 1.6.1179 and 1.7.104. Skyrim VR is not supported, matching Faster Shadows itself.

If a future Faster Shadows update adds or changes an English menu string, that line falls back to English until its key is added to the language JSON.

## Installation

Install the archive with Mod Organizer 2 or Vortex and choose a language in the FOMOD installer.

Manual installation:

1. Copy `core/SKSE/Plugins/FasterShadowsCN.dll` (and optionally `FasterShadowsCN.pdb`) to `Data/SKSE/Plugins`.
2. Copy `lang/<code>/SKSE/Plugins/FasterShadowsCN.json` to `Data/SKSE/Plugins/FasterShadowsCN.json`. Language codes: `en`, `zh-CN`, `zh-TW`, `ja`, `ko`, `ru`, `de`, `fr`, `es`.

The log is written to `Documents/My Games/Skyrim Special Edition/SKSE/FasterShadowsCN.log`.

## Build From Source

Requirements:

- Windows with Visual Studio 2026 / MSVC
- xmake 3.0 or newer
- CommonLibSSE-NG v16.7.0 prebuilt package (`v16.7.0-all-msvc`)
- `nlohmann/json` v3.12.0 is vendored in `include/nlohmann/json.hpp` (MIT)

Set `COMMONLIBSSE_NG_DIR` if the prebuilt package is not at the default local path, then configure and build:

```powershell
$env:COMMONLIBSSE_NG_DIR = "C:\path\to\v16.7.0-all-msvc"
xmake f -c -y -p windows -a x64 -m releasedbg --vs=2026
xmake build -y
```

The build outputs to `build\windows\x64\releasedbg` and copies deployable files to `dist\FasterShadowsCN\SKSE\Plugins`. If `SKYRIM_MODS_FOLDER` is set, the build also deploys to an existing `更快的阴影Faster Shadows\SKSE\Plugins` folder under the MO2 mods directory.

Create the release archive:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1
```

The archive is written to `dist\FasterShadowsCN-MultiLanguage-1.0.0.zip`.

Release archive layout:

- `fomod/` — ModConfig5.0 installer metadata
- `core/` — DLL, PDB and documentation installed for every language
- `lang/<code>/SKSE/Plugins/` — per-language JSON files
- `Source/` — complete source code and license files

## Third-Party Components

- `nlohmann/json` v3.12.0 — MIT License; see `third_party/nlohmann-json/LICENSE.MIT`
- CommonLibSSE-NG — GPL-3.0-or-later with its included exception terms; see `COPYING.txt` and `EXCEPTIONS.md`

## Credits

- **Faster Shadows** by Asciim0v
- **SKSE Menu Framework** by QTR-Modding
- **CommonLibSSE-NG** by alandtse and contributors
- **Multi-language localization patch** by zhuabaobao123

## Generative AI Disclosure

The localization tables and companion plugin code were prepared with generative AI assistance. The plugin was tested in-game on Skyrim SE 1.5.97 with Faster Shadows 1.1.8.

## License

GPL-3.0-or-later. See `COPYING.txt` and `EXCEPTIONS.md`.
