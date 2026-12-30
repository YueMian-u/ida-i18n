# ida-i18n

[English](../README.md) | 简体中文 | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

适用于 Windows x64、IDA Pro 9.5 的运行时界面翻译插件，默认简体中文，可在 `选项 → 语言` 中切换。

支持：`zh_CN` 简体中文、`zh_TW` 繁體中文、`en` English、`ja` 日本語、`ko` 한국어、`de` Deutsch、`fr` Français、`es` Español、`it` Italiano、`pt` Português、`ru` Русский。

翻译菜单、工具栏、对话框和动态文本，并保持 IDA 原有样式与控件高度。

## 构建

需要 Windows x64、Visual Studio 2022/2026 MSVC（含 Ninja）、CMake 3.25+、Qt 6.12 和 IDA Pro 9.5 SDK（默认 `.deps/idasdk`）。

```powershell
cmake --preset release
cmake --build --preset release
```

产物：`build\release\bin\ida_i18n.dll`。关闭 IDA 后复制到 `D:\IDA Professional 9.5\plugins\ida_i18n.dll`。

## 配置

配置路径：`%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

词库为 `data/locales.csv`（UTF-8 宽表 CSV，2307 行），构建时由 CMake 内嵌到 DLL。
