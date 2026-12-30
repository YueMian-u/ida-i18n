# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | 日本語 | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

Windows x64 向け IDA Pro 9.5 の実行時 UI 翻訳プラグインです。既定は簡体字中国語で、`オプション → 言語` から切り替えられます。

対応言語：`zh_CN` 简体中文、`zh_TW` 繁體中文、`en` English、`ja` 日本語、`ko` 한국어、`de` Deutsch、`fr` Français、`es` Español、`it` Italiano、`pt` Português、`ru` Русский。

メニュー、ツールバー、ダイアログ、動的テキストを翻訳し、IDA のスタイルとコントロールの高さを維持します。

## ビルド

Windows x64、Visual Studio 2022/2026 MSVC（Ninja 含む）、CMake 3.25+、Qt 6.12、IDA Pro 9.5 SDK（既定 `.deps/idasdk`）が必要です。

```powershell
cmake --preset release
cmake --build --preset release
```

出力：`build\release\bin\ida_i18n.dll`。IDA を閉じて `D:\IDA Professional 9.5\plugins\ida_i18n.dll` にコピーします。

## 設定

設定ファイル：`%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

ロケールデータは `data/locales.csv`（UTF-8 ワイド CSV、2307 行）にあり、ビルド時に CMake が DLL へ埋め込みます。
