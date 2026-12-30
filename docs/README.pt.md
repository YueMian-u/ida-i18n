# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | Português | [Русский](README.ru.md)

Plugin de tradução de interface para IDA Pro 9.5 no Windows x64. Padrão: chinês simplificado; altere em `Opções → Idioma`.

Suportados: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Traduz menus, barras de ferramentas, diálogos e textos dinâmicos, preservando o estilo e a altura dos controles do IDA.

## Compilação

Requisitos: Windows x64, Visual Studio 2022/2026 MSVC com Ninja, CMake 3.25+, Qt 6.12 e IDA Pro 9.5 SDK (`.deps/idasdk` por padrão).

```powershell
cmake --preset release
cmake --build --preset release
```

Saída: `build\release\bin\ida_i18n.dll`. Feche o IDA e copie para `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Configuração

Caminho: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Os dados estão em `data/locales.csv` (CSV largo UTF-8, 2307 linhas), incorporado à DLL pelo CMake durante a compilação.
