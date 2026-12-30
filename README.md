# ida-i18n

English | [简体中文](docs/README.zh-CN.md) | [繁體中文](docs/README.zh-TW.md) | [日本語](docs/README.ja.md) | [한국어](docs/README.ko.md) | [Deutsch](docs/README.de.md) | [Français](docs/README.fr.md) | [Español](docs/README.es.md) | [Italiano](docs/README.it.md) | [Português](docs/README.pt.md) | [Русский](docs/README.ru.md)

Windows x64 UI translation plugin for IDA Pro 9.5. It defaults to Simplified Chinese and switches languages from `Options → Language`.

Supported: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

It translates menus, toolbars, dialogs and dynamic labels while preserving IDA's style and control heights.

## Build

Requires Windows x64, Visual Studio 2022/2026 MSVC with Ninja, CMake 3.25+, Qt 6.12, and IDA Pro 9.5 SDK (`.deps/idasdk` by default).

```powershell
cmake --preset release
cmake --build --preset release
```

Output: `build\release\bin\ida_i18n.dll`. Close IDA and copy it to `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Config

Settings path: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Locale data is stored in `data/locales.csv` (UTF-8 wide CSV, 2307 rows) and embedded into the DLL by CMake.
