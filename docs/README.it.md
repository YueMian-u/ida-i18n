# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | Italiano | [Português](README.pt.md) | [Русский](README.ru.md)

Plugin di traduzione dell’interfaccia per IDA Pro 9.5 su Windows x64. Predefinito: cinese semplificato; cambio in `Opzioni → Lingua`.

Supportate: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Traduce menu, barre degli strumenti, finestre di dialogo e testi dinamici mantenendo stile e altezza dei controlli di IDA.

## Compilazione

Requisiti: Windows x64, Visual Studio 2022/2026 MSVC con Ninja, CMake 3.25+, Qt 6.12 e IDA Pro 9.5 SDK (`.deps/idasdk` predefinito).

```powershell
cmake --preset release
cmake --build --preset release
```

Output: `build\release\bin\ida_i18n.dll`. Chiudere IDA e copiarlo in `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Configurazione

Percorso: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

I dati sono in `data/locales.csv` (CSV largo UTF-8, 2307 righe), incorporato nella DLL da CMake in fase di build.
