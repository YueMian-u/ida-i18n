# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | Deutsch | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

UI-Übersetzungsplugin für IDA Pro 9.5 unter Windows x64. Standard ist vereinfachtes Chinesisch; die Sprache wird über `Optionen → Sprache` gewechselt.

Unterstützt: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Übersetzt Menüs, Symbolleisten, Dialoge und dynamische Texte und erhält Stil sowie Steuerelementhöhen von IDA.

## Build

Erforderlich: Windows x64, Visual Studio 2022/2026 MSVC mit Ninja, CMake 3.25+, Qt 6.12 und IDA Pro 9.5 SDK (standardmäßig `.deps/idasdk`).

```powershell
cmake --preset release
cmake --build --preset release
```

Ausgabe: `build\release\bin\ida_i18n.dll`. IDA schließen und nach `D:\IDA Professional 9.5\plugins\ida_i18n.dll` kopieren.

## Konfiguration

Pfad: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Die Sprachdaten liegen in `data/locales.csv` (UTF-8-Breittabelle, 2307 Zeilen) und werden beim Build von CMake in die DLL eingebettet.
