# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | Русский

Плагин перевода интерфейса IDA Pro 9.5 для Windows x64. По умолчанию используется упрощённый китайский; переключение через `Параметры → Язык`.

Поддерживаются: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Переводит меню, панели инструментов, диалоги и динамические надписи, сохраняя стиль IDA и высоту элементов управления.

## Сборка

Требуются: Windows x64, Visual Studio 2022/2026 MSVC с Ninja, CMake 3.25+, Qt 6.12 и IDA Pro 9.5 SDK (по умолчанию `.deps/idasdk`).

```powershell
cmake --preset release
cmake --build --preset release
```

Результат: `build\release\bin\ida_i18n.dll`. Закройте IDA и скопируйте файл в `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Настройка

Путь: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Данные находятся в `data/locales.csv` (широкая таблица UTF-8, 2307 строк) и встраиваются в DLL через CMake при сборке.
