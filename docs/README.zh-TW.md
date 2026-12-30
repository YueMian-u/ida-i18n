# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | 繁體中文 | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

適用於 Windows x64、IDA Pro 9.5 的執行時期介面翻譯外掛，預設簡體中文，可在 `選項 → 語言` 中切換。

支援：`zh_CN` 简体中文、`zh_TW` 繁體中文、`en` English、`ja` 日本語、`ko` 한국어、`de` Deutsch、`fr` Français、`es` Español、`it` Italiano、`pt` Português、`ru` Русский。

翻譯選單、工具列、對話方塊與動態文字，並保留 IDA 原有樣式與控制項高度。

## 建置

需要 Windows x64、Visual Studio 2022/2026 MSVC（含 Ninja）、CMake 3.25+、Qt 6.12 和 IDA Pro 9.5 SDK（預設 `.deps/idasdk`）。

```powershell
cmake --preset release
cmake --build --preset release
```

產物：`build\release\bin\ida_i18n.dll`。關閉 IDA 後複製到 `D:\IDA Professional 9.5\plugins\ida_i18n.dll`。

## 設定

設定路徑：`%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

詞庫為 `data/locales.csv`（UTF-8 寬表 CSV，2307 列），建置時由 CMake 內嵌到 DLL。
