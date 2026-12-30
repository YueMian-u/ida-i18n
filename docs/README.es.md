# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | Español | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

Complemento de traducción de interfaz para IDA Pro 9.5 en Windows x64. Idioma predeterminado: chino simplificado; cámbielo en `Opciones → Idioma`.

Compatibles: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

Traduce menús, barras de herramientas, diálogos y textos dinámicos manteniendo el estilo de IDA y la altura de los controles.

## Compilación

Requisitos: Windows x64, Visual Studio 2022/2026 MSVC con Ninja, CMake 3.25+, Qt 6.12 e IDA Pro 9.5 SDK (`.deps/idasdk` por defecto).

```powershell
cmake --preset release
cmake --build --preset release
```

Salida: `build\release\bin\ida_i18n.dll`. Cierre IDA y cópielo en `D:\IDA Professional 9.5\plugins\ida_i18n.dll`.

## Configuración

Ruta: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

Los datos están en `data/locales.csv` (CSV ancho UTF-8, 2307 filas), integrado en la DLL por CMake durante la compilación.
