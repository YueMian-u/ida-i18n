# ida-i18n

[English](../README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | 한국어 | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md)

Windows x64용 IDA Pro 9.5 런타임 UI 번역 플러그인입니다. 기본은 중국어 간체이며 `옵션 → 언어`에서 전환할 수 있습니다.

지원 언어: `zh_CN` 简体中文, `zh_TW` 繁體中文, `en` English, `ja` 日本語, `ko` 한국어, `de` Deutsch, `fr` Français, `es` Español, `it` Italiano, `pt` Português, `ru` Русский.

메뉴, 도구 모음, 대화 상자, 동적 텍스트를 번역하며 IDA의 스타일과 컨트롤 높이를 유지합니다.

## 빌드

Windows x64, Visual Studio 2022/2026 MSVC(Ninja 포함), CMake 3.25+, Qt 6.12, IDA Pro 9.5 SDK(기본 `.deps/idasdk`)가 필요합니다.

```powershell
cmake --preset release
cmake --build --preset release
```

출력: `build\release\bin\ida_i18n.dll`. IDA를 닫고 `D:\IDA Professional 9.5\plugins\ida_i18n.dll`로 복사합니다.

## 설정

설정 경로: `%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini`

```ini
[ui]
language=de
```

로케일 데이터는 `data/locales.csv`(UTF-8 와이드 CSV, 2307행)이며 빌드 시 CMake가 DLL에 포함합니다.
