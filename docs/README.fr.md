# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | Français | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

Plugin de traduction d’interface pour IDA Pro 9.5 sous Windows x64. Langue par défaut : chinois simplifié ; changement via `Options → Langue`.

Pris en charge : `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Traduit les menus, barres d’outils, boîtes de dialogue et textes dynamiques tout en conservant le style et la hauteur des contrôles d’IDA.

## Compilation

Prérequis : Windows x64, Visual Studio 2022/2026 MSVC avec Ninja, CMake 3.25+, Qt 6.12 et IDA Pro 9.5 SDK (`.deps/idasdk` par défaut).

```powershell
cmake --preset release
cmake --build --preset release
```

Sortie : `build\release\bin\ida_i18n.dll`. Fermez IDA puis copiez-le vers `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Configuration

Fichier : `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Les traductions sont dans `data/locales.csv` (CSV large UTF-8, 2307 lignes), intégré à la DLL par CMake lors de la compilation.
