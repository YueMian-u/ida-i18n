# ida-i18n

`ida-i18n` 是一个用于 IDA Pro 9.5 的 C++/CMake 运行时界面语言插件。它不修改 IDA 安装目录中的任何二进制文件，默认以简体中文显示界面，并可从右侧 `ida-i18n` 扩展面板即时切换为 English 或切回简体中文。

## 功能

- **默认简体中文**：首次安装、尚未保存语言设置时自动启用简体中文。
- **启动首帧即中文**：插件在 IDA 启动加载阶段（主窗口首次 `Show`/绘制之前）完成语言读取和翻译接管，并在控件首次显示时同步处理，不会先闪一下英文界面再切中文。
- **右侧扩展面板**：`Options → Language` 会在 IDA 右侧停靠打开 `ida-i18n` 面板，不再弹出模态设置窗口。
- **即时切换**：面板内直接选择“简体中文”或“English”，无需重启，选择会自动保存。
- **高覆盖汉化**：
  - 主菜单与全部多级子菜单、菜单快捷键文本；
  - 工具栏按钮文字、工具提示、状态提示；
  - 各种右键上下文菜单；
  - 常规选项、编译器选项、处理器分析选项、颜色、字体、快捷键、命令面板、搜索、汇编、段属性、快照管理器、关于等核心对话框；
  - 普通标签、按钮、复选框、单选框、分组框、下拉选项、表头、标签页及停靠面板标题；
  - 动态状态文本，如视图名、行号、自动分析状态、磁盘空间、交叉引用标题等。
- **不破坏内部标识**：菜单动作、窗口标识和脚本接口使用的内部英文名称保持不变，显示层独立翻译，其他插件和 IDAPython 脚本可继续按英文标识工作。
- **保持原样式基类**：运行时样式代理沿用 IDA 原有样式基类与样式表；字体、颜色、内边距、控件高度和其余视觉样式保持不变。
- **自适应文字宽度**：菜单栏与文本控件按当前语言的实际文本宽度计算内容尺寸，避免中文界面出现英文宽度残留造成的大片空隙。
- **无截图式自动验证**：仓库包含 IDA 内真实运行验证脚本，通过 Qt/Qt 对象检查、配置读取与几何/样式对比完成回归，不依赖人工截图。

## 界面入口

1. 启动 IDA Pro 9.5 后，默认进入简体中文界面。
2. 打开 `选项 → 语言`（英文界面下为 `Options → Language`）。
3. 右侧会停靠显示 `ida-i18n` 扩展面板，面板内只有两个单选项：
   - `简体中文`
   - `English`
4. 点击任一选项即时切换全局界面语言，并自动写入配置文件。
5. 面板被关闭后，再次点击 `选项 → 语言` 会重新在右侧打开并聚焦同一面板。

## 构建

### 环境要求

- Windows x64
- Visual Studio 2022/2026 MSVC 工具链（含 Ninja）
- CMake 3.25+
- Python 3（生成内嵌词库源码）
- 系统已安装 Qt 6.12.0（默认自动查找 `F:\QT\6.12.0\msvc2022_64`，也支持 `QT_ROOT` / `QT_DIR` 或 `-DQT_ROOT=...`；插件链接时仍使用 IDA SDK 自带的 `x64_win_qt` 导入库以匹配 IDA 的 `QT` 命名空间）
- IDA Pro 9.5 SDK 头文件与导入库（默认位于 `.deps/idasdk`，也可通过 `IDASDK_ROOT` 环境变量或 `-DIDASDK_ROOT=...` 指定）

依赖搜索逻辑集中在 `cmake/Dependencies.cmake`，默认配置定义在 `CMakePresets.json`。

### 一键构建

```powershell
.\scripts\build.ps1
```

默认使用 `release` 预设，产物位于 `build\release\bin\ida_i18n.dll`。可选预设为 `release` 与 `debug`：

```powershell
.\scripts\build.ps1 -Preset debug
```

也可以在已初始化 MSVC 环境的终端中直接使用标准 CMake 预设：

```powershell
cmake --preset release
cmake --build --preset release
```

覆盖依赖路径示例：

```powershell
cmake --preset release -DQT_ROOT="F:/QT/6.12.0/msvc2022_64" -DIDASDK_ROOT="F:/Code/Work/IDA-Pro-Zh-CN/.deps/idasdk"
```

### 编译单元测试并验证词库

```powershell
.\scripts\test.ps1
```

该命令先运行 `tools/check_catalog.py` 检查重复键、占位符与格式，再运行 `ctest --preset release` 执行 `build\release\bin\ida_i18n_tests.exe`，验证静态词条、动态规则、富文本和未命中内容保持原样。

## 安装

```powershell
.\scripts\install.ps1
```

脚本会把 `build\release\bin\ida_i18n.dll` 安装到 `D:\IDA Professional 9.5\plugins\ida_i18n.dll`，校验 SHA-256，并清理旧命名的 `ida_pro_zh_cn.dll`（如存在）。旧版 `ida_i18n.dll` 会备份为 `ida_i18n.dll.bak`。

更新已安装插件前请先关闭所有正在运行的 IDA 实例，避免 Windows 锁定旧 DLL。

如需同时重新构建再安装：

```powershell
.\scripts\install.ps1 -Build
```

卸载：

```powershell
.\scripts\install.ps1 -Uninstall
```

## 语言设置存储

语言选择保存在 IDA 用户目录下的 INI 文件：

```text
%APPDATA%\Hex-Rays\IDA Pro\ida_i18n.ini
```

内容示例：

```ini
[ui]
language=zh_CN
```

可选值为 `zh_CN`（简体中文）和 `en`（English）。文件不存在、内容为空或值无效时，默认使用 `zh_CN`。

## 自动验证

```powershell
.\scripts\verify_plugin.ps1
```

脚本会构建、安装并在隐藏的 IDA 9.5 实例中执行真实回归：

- 默认配置下自动启用简体中文；
- 调试日志确认翻译在插件构造函数中即激活，主窗口首次 `Show` 同步完成，首次 `Paint` 时菜单代理已启用且首项已为中文；
- 打开 `Options → Language` 后，在右侧产生 `IDADockWidget` 停靠面板且不出现模态弹窗；
- 面板包含“简体中文 / English”两个单选项；
- 点击 `English` 后全部界面恢复英文、配置保存为 `en`；
- 点击 `简体中文` 后重新汉化、配置保存为 `zh_CN`；
- 菜单栏文字宽度按当前语言自适应，字体、高度和原样式基类保持不变；
- 再次触发入口只聚焦已有面板，不重复创建实例。

验证报告写入 `build\verify\result.txt`，插件调试日志写入 `build\verify\debug.log`。

## 词库维护

词库为 UTF-8 TSV，每行格式为 `英文原文<TAB>简体中文译文`：

- 文件：`data/zh_CN.tsv`
- 编译时由 `tools/embed_catalog.py` 嵌入 DLL，无外部运行时文件依赖。
- 词条键不包含 `&` 快捷键标记、结尾冒号或省略号；运行时会自动从英文原文保留这些格式，并统一输出中文全角冒号。
- 动态文本规则位于 `src/translation_catalog.cpp` 的 `TranslationCatalog::buildDynamicRules()`，例如：
  - `IDA View-A`
  - `Hex View-1`
  - `Pseudocode-A`
  - `Line 12 of 34`
  - `Disk: 42GB`
  - `Load file foo.dll as:`
  - `Undo Compiler...`
  - `Copy "sub_130001000"`
  - `String literal at 130001550`

修改词库后运行 `.\scripts\test.ps1` 重新生成并校验。冲突重复键、占位符数量不一致和显式助记符后缀都会被 `check_catalog.py` 拦截。

## 实现结构

```text
CMakeLists.txt
CMakePresets.json              release / debug 预设
cmake/Dependencies.cmake       Qt 6.12 与 IDA SDK 路径解析
include/ida_i18n/              C++ 头文件
  language_panel.h
  translation_catalog.h
  ui_translator.h
src/
  plugin.cpp                   IDA 插件入口、事件监听、右侧面板与配置存储
  language_panel.cpp           右侧停靠面板控件
  ui_translator.cpp            运行时显示层翻译、样式代理与诊断
  translation_catalog.cpp      词库加载、归一化、动态规则
data/zh_CN.tsv                 内置翻译词库
tests/catalog_tests.cpp        词库与规则单元测试
tools/embed_catalog.py         TSV 内嵌生成器
tools/check_catalog.py         词库静态校验器
scripts/build.ps1              CMake 预设构建脚本
scripts/install.ps1            安装/卸载脚本
scripts/test.ps1               词库校验与 CTest 单元测试
scripts/verify_plugin.ps1      IDA 9.5 运行时回归测试
scripts/ida_verify.py          无截图自动验证逻辑
```

## 设计说明

- **显示层翻译为主**：普通标签、按钮、菜单、表头、标签页与下拉项在绘制阶段替换为译文，原始英文文本仍保存在 Qt 控件中，因此控件内部标识、信号连接与脚本按名称访问保持不变。
- **启动前接管**：`PLUGIN_FIX` 在 IDA 启动时加载；插件构造函数立即读取语言设置并激活翻译，随后通过应用级事件过滤器在顶层窗口首次 `Show`/`Polish` 时同步处理整棵控件树，避免首帧英文。
- **只对必要的展示属性做直接替换**：实例文本包括对话框标题、工具提示、占位文本以及 `ida-i18n` 面板自身标签；所有修改都记录原值，切回 English 时按原值精确恢复。
- **样式兼容**：代理样式继承 IDA 的 `QStyleSheetStyle` 内部基类 `windowsvista`，不改控件调色板、字体、边框规则或高度度量；`sizeFromContents` 仅按当前语言文本宽度修正内容尺寸。
- **不触碰数据库与 IDA 二进制**：插件只作用于运行时 Qt 界面与自己的 INI 设置文件。

## 已知边界

- 反汇编正文、伪代码正文、字符串/符号等数据内容不会被翻译，避免破坏分析与复制结果。
- 通用性过强的单词（如单独的 `Python`、`Unicode`、`clang`、地址、函数名）保持原样。
- 原生 Windows 文件对话框由操作系统负责语言显示；Qt 文件对话框与 IDA 自绘表单会继续按当前语言显示。
- IDA 大版本升级后，若 Qt 私有布局或 SDK ABI 变化，需要按对应 Qt 6.x 版本重新编译。

