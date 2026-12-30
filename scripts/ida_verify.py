from __future__ import annotations

import os
import re
import traceback

import ida_kernwin
import ida_pro
from PySide6 import QtCore, QtWidgets


RESULT_PATH = os.environ["IDAI18N_TEST_RESULT"]
DUMP_PATH = os.environ["IDAI18N_DUMP"]
CONFIG_PATH = os.environ["IDAI18N_CONFIG"]
DEBUG_PATH = os.environ.get("IDAI18N_DEBUG", "")
REPORT_DIR = os.path.dirname(RESULT_PATH)

LOG_LINES: list[str] = []
FAILURES: list[str] = []
STATE: dict[str, object] = {}

CJK_RE = re.compile(r"[\u3400-\u9fff]")


def record(key: str, value: object) -> None:
    text = str(value).replace("\r", "\\r").replace("\n", "\\n")
    LOG_LINES.append(f"{key}={text}")


def check(condition: bool, name: str, detail: object = "") -> None:
    LOG_LINES.append(f"CHECK {name}={'PASS' if condition else 'FAIL'} {detail}")
    if not condition:
        FAILURES.append(f"{name}: {detail}")


def flush_report(status: str) -> None:
    LOG_LINES.append(f"status={status}")
    LOG_LINES.extend(f"FAILURE {item}" for item in FAILURES)
    os.makedirs(REPORT_DIR, exist_ok=True)
    with open(RESULT_PATH, "w", encoding="utf-8") as handle:
        handle.write("\n".join(LOG_LINES) + "\n")


def finish(status: str, exit_code: int = 0) -> None:
    flush_report(status)
    QtCore.QTimer.singleShot(200, lambda: ida_pro.qexit(exit_code))


def guard(function):
    def wrapper(*args, **kwargs):
        try:
            return function(*args, **kwargs)
        except Exception:
            FAILURES.append(f"exception in {function.__name__}:\n{traceback.format_exc()}")
            finish("FAIL", 1)
            return None

    return wrapper


def has_cjk(text: str) -> bool:
    return bool(CJK_RE.search(text or ""))


def all_widgets() -> list[QtWidgets.QWidget]:
    return list(QtWidgets.QApplication.allWidgets())


def cpp_pointer(obj: object) -> int:
    try:
        import shiboken6

        return int(shiboken6.getCppPointer(obj)[0])
    except Exception:
        return id(obj)


def find_main_menubar() -> QtWidgets.QMenuBar | None:
    candidates = [w for w in all_widgets() if isinstance(w, QtWidgets.QMenuBar)]
    for bar in candidates:
        texts = [action.text() for action in bar.actions()]
        if any("File" in text for text in texts) and any("Edit" in text for text in texts):
            return bar
    return candidates[0] if candidates else None


def style_class(widget: QtWidgets.QWidget | None) -> str:
    if widget is None:
        return "<no-widget>"
    style = widget.style()
    if style is None:
        return "<no-style>"
    meta = style.metaObject()
    return meta.className() if meta is not None else "<no-meta>"


def visible_cjk_controls() -> list[tuple[str, str]]:
    found: list[tuple[str, str]] = []
    for widget in all_widgets():
        if not widget.isVisible():
            continue
        if widget.property("idazhcn_keep_text"):
            continue
        try:
            if isinstance(
                widget,
                (
                    QtWidgets.QAbstractButton,
                    QtWidgets.QLabel,
                    QtWidgets.QGroupBox,
                ),
            ):
                text = widget.title() if isinstance(widget, QtWidgets.QGroupBox) else widget.text()
                if has_cjk(text):
                    found.append((widget.metaObject().className(), text))
        except RuntimeError:
            continue
    return found


def translated_widget_previews(dump: str) -> list[tuple[str, str, str]]:
    samples: list[tuple[str, str, str]] = []
    for line in dump.splitlines():
        parts = line.split("\t")
        if len(parts) < 6 or parts[0] != "widget" or parts[2] != "text":
            continue
        if parts[5] == "1" and has_cjk(parts[4]):
            samples.append((parts[1], parts[3], parts[4]))
    return samples


def run_diagnostics(tag: str) -> tuple[bool, str]:
    ok = bool(ida_kernwin.process_ui_action("idai18n:diagnostics"))
    QtWidgets.QApplication.processEvents()
    if not ok or not os.path.exists(DUMP_PATH):
        return ok, ""
    with open(DUMP_PATH, encoding="utf-8") as handle:
        text = handle.read()
    with open(os.path.join(REPORT_DIR, f"dump_{tag}.tsv"), "w", encoding="utf-8") as handle:
        handle.write(text)
    return ok, text


def parse_dump_headers(text: str) -> dict[str, str]:
    headers: dict[str, str] = {}
    for line in text.splitlines():
        if not line or line.startswith("#") or "\t" in line or "=" not in line:
            continue
        key, value = line.split("=", 1)
        headers[key] = value
    return headers


def dump_stats(text: str) -> dict[str, int]:
    stats = {
        "menu_rows": 0,
        "menu_changed": 0,
        "menubar_rows": 0,
        "menubar_changed": 0,
        "widget_rows": 0,
        "widget_translated": 0,
        "combo_rows": 0,
        "combo_translated": 0,
    }
    for line in text.splitlines():
        parts = line.split("\t")
        if not parts:
            continue
        kind = parts[0]
        if kind == "menu":
            stats["menu_rows"] += 1
            stats["menu_changed"] += int(parts[-1] == "1")
        elif kind == "menubar":
            stats["menubar_rows"] += 1
            stats["menubar_changed"] += int(parts[-1] == "1")
        elif kind == "widget":
            stats["widget_rows"] += 1
            stats["widget_translated"] += int(parts[-1] == "1")
        elif kind == "combo":
            stats["combo_rows"] += 1
            stats["combo_translated"] += int(parts[-1] == "1")
    return stats


def read_config() -> str:
    if not os.path.exists(CONFIG_PATH):
        return ""
    with open(CONFIG_PATH, encoding="utf-8-sig") as handle:
        return handle.read()


def check_startup_log() -> None:
    if not DEBUG_PATH or not os.path.exists(DEBUG_PATH):
        check(False, "startup_debug_log_exists", DEBUG_PATH)
        return
    with open(DEBUG_PATH, encoding="utf-8") as handle:
        lines = handle.read().splitlines()
    record("startup_log_head", lines[:16])
    ctor_index = next(
        (i for i, line in enumerate(lines) if "bootstrap (constructor)" in line), -1
    )
    show_index = next(
        (
            i
            for i, line in enumerate(lines)
            if "first main-window Show translated synchronously: active=1" in line
        ),
        -1,
    )
    paint_index = next(
        (
            i
            for i, line in enumerate(lines)
            if "first main-window paint: active=1" in line
        ),
        -1,
    )
    paint_line = lines[paint_index] if paint_index >= 0 else ""
    check(ctor_index >= 0, "startup_bootstrap_in_plugin_constructor", ctor_index)
    check(show_index >= 0, "startup_show_translated_synchronously", show_index)
    check(
        paint_index >= 0 and "menubar_styled=1" in paint_line and "first_menu=文件" in paint_line,
        "startup_first_paint_is_chinese",
        paint_line,
    )
    check(
        ctor_index >= 0 and show_index > ctor_index and paint_index > show_index,
        "startup_translation_before_first_paint",
        f"constructor={ctor_index}, show={show_index}, paint={paint_index}",
    )


def find_language_panel() -> QtWidgets.QWidget | None:
    for widget in all_widgets():
        if widget.objectName() == "idaI18nPanel" and widget.isVisible():
            return widget
    return None


def ancestor_classes(widget: QtWidgets.QWidget) -> list[str]:
    classes: list[str] = []
    current = widget.parentWidget()
    depth = 0
    while current is not None and depth < 10:
        classes.append(current.metaObject().className())
        current = current.parentWidget()
        depth += 1
    return classes


def panel_snapshot(panel: QtWidgets.QWidget) -> dict[str, object]:
    labels = {
        label.objectName(): label.text()
        for label in panel.findChildren(QtWidgets.QLabel)
        if label.objectName()
    }
    chinese = panel.findChild(QtWidgets.QRadioButton, "idaI18nChineseOption")
    english = panel.findChild(QtWidgets.QRadioButton, "idaI18nEnglishOption")
    group = panel.findChild(QtWidgets.QGroupBox, "idaI18nPanelOptions")
    top_left = panel.mapToGlobal(QtCore.QPoint(0, 0))
    main_menubar = find_main_menubar()
    main_window = main_menubar.window() if main_menubar else None
    main_rect = main_window.frameGeometry() if main_window else QtCore.QRect()
    return {
        "labels": labels,
        "group_title": group.title() if group else None,
        "chinese_text": chinese.text() if chinese else None,
        "english_text": english.text() if english else None,
        "chinese_checked": chinese.isChecked() if chinese else None,
        "english_checked": english.isChecked() if english else None,
        "geometry": [panel.width(), panel.height(), panel.x(), panel.y()],
        "global_xy": [top_left.x(), top_left.y()],
        "main_rect": [main_rect.x(), main_rect.y(), main_rect.width(), main_rect.height()],
        "ancestors": ancestor_classes(panel),
        "push_buttons": len(panel.findChildren(QtWidgets.QPushButton)),
        "dialogs": [
            w.windowTitle()
            for w in QtWidgets.QApplication.topLevelWidgets()
            if isinstance(w, QtWidgets.QDialog) and w.isVisible()
        ],
    }


def menubar_metrics() -> dict[str, object]:
    QtWidgets.QApplication.processEvents()
    menubar = find_main_menubar()
    if menubar is None:
        return {}
    actions: dict[int, tuple[str, int, int, int, int]] = {}
    for action in menubar.actions():
        rect = menubar.actionGeometry(action)
        actions[cpp_pointer(action)] = (
            action.text(),
            rect.x(),
            rect.y(),
            rect.width(),
            rect.height(),
        )
    main_window = menubar.window()
    return {
        "height": menubar.height(),
        "font_family": menubar.font().family(),
        "font_pixel_height": menubar.fontMetrics().height(),
        "style": style_class(menubar),
        "main_window_size": [main_window.width(), main_window.height()],
        "actions": actions,
    }


def compare_chinese_menubar_widths(zh: dict[str, object], en: dict[str, object]) -> None:
    record("menubar_zh", zh)
    record("menubar_en", en)
    check(zh["height"] == en["height"], "menubar_height_preserved",
          f"{zh['height']} vs {en['height']}")
    check(
        zh["font_family"] == en["font_family"]
        and zh["font_pixel_height"] == en["font_pixel_height"],
        "menubar_font_preserved",
    )
    check(zh["style"] == en["style"], "menubar_style_class_preserved")
    widths: dict[str, list[int]] = {}
    for pointer in set(zh["actions"]) & set(en["actions"]):
        zh_action = zh["actions"][pointer]
        en_action = en["actions"][pointer]
        widths[en_action[0]] = [zh_action[3], en_action[3]]
    record("menubar_widths_zh_en", widths)
    for text in ("Deb&ugger", "Exte&nsions", "&Options", "&Windows", "Help"):
        pair = widths.get(text)
        check(pair is not None and 0 < pair[0] <= pair[1],
              f"menubar_compact_width_{text}", pair)


@guard
def phase_initial() -> None:
    record("phase", "initial_chinese")
    ok, dump = run_diagnostics("initial")
    check(ok, "diagnostics_action_initial", ok)
    if not dump:
        finish("FAIL", 1)
        return
    headers = parse_dump_headers(dump)
    stats = dump_stats(dump)
    record("initial_headers", headers)
    record("initial_stats", stats)
    check(headers.get("active") == "1", "initial_active", headers.get("active"))
    check(headers.get("language") == "zh_CN", "initial_language", headers.get("language"))
    check("QStyleSheetStyle" in headers.get("application_style", ""),
          "original_style_sheet_style_preserved", headers.get("application_style"))
    check("QWindowsVistaStyle" in headers.get("proxy_base_style", ""),
          "original_base_style_preserved", headers.get("proxy_base_style"))
    check("&File\t文件\t1" in dump, "menubar_file_translated")
    check("&Edit\t编辑\t1" in dump, "menubar_edit_translated")
    check(stats["menu_rows"] > 100 and stats["menu_changed"] > 100, "menu_coverage", stats)
    check(stats["widget_translated"] > 100, "widget_coverage", stats)
    previews = translated_widget_previews(dump)
    check(len(previews) > 20, "widget_previews_initial", len(previews))
    check("Load the old disassembly\t加载旧的反汇编\t1" in dump,
          "label_draw_translation_preview")
    check(not read_config(), "default_config_absent", read_config())
    check_startup_log()
    menubar = find_main_menubar()
    check(menubar is not None, "main_menubar_found")
    if menubar is not None:
        raw_actions = [action.text() for action in menubar.actions()]
        check("&File" in raw_actions, "menubar_internal_text_preserved", raw_actions)
        check(bool(menubar.property("_idazhcn_styled")), "menubar_proxy_installed",
              style_class(menubar))
    check(find_language_panel() is None, "panel_closed_before_open")
    STATE["zh_menubar"] = menubar_metrics()

    returned = ida_kernwin.process_ui_action("idai18n:language")
    record("language_action_returned", returned)
    check(bool(returned), "language_action_returned_true")
    QtCore.QTimer.singleShot(700, phase_panel_opened_chinese)


@guard
def phase_panel_opened_chinese() -> None:
    record("phase", "panel_opened_chinese")
    panel = find_language_panel()
    check(panel is not None, "language_panel_found")
    if panel is None:
        finish("FAIL", 1)
        return
    STATE["panel_ptr"] = cpp_pointer(panel)
    STATE["panel_geometry"] = [panel.width(), panel.height(), panel.x(), panel.y()]
    STATE["zh_panel"] = panel_snapshot(panel)
    snap = STATE["zh_panel"]
    record("chinese_panel_snapshot", snap)
    check(not snap["dialogs"], "no_modal_dialog_opened", snap["dialogs"])
    check(snap["push_buttons"] == 0, "panel_has_no_action_buttons", snap["push_buttons"])
    check(
        snap["labels"].get("idaI18nPanelTitle") == "界面语言",
        "panel_title_chinese",
        snap["labels"].get("idaI18nPanelTitle"),
    )
    check(
        snap["labels"].get("idaI18nPanelDescription") == "选择 IDA 界面使用的语言。",
        "panel_description_chinese",
        snap["labels"].get("idaI18nPanelDescription"),
    )
    check(
        snap["labels"].get("idaI18nPanelHint") == "更改会立即生效并自动保存。",
        "panel_hint_chinese",
        snap["labels"].get("idaI18nPanelHint"),
    )
    check(snap["group_title"] == "语言", "panel_group_title_chinese", snap["group_title"])
    check(snap["chinese_text"] == "简体中文", "chinese_option_native", snap["chinese_text"])
    check(snap["english_text"] == "English", "english_option_native", snap["english_text"])
    check(snap["chinese_checked"] is True, "chinese_option_selected")
    check(snap["english_checked"] is False, "english_option_not_selected")
    check(
        ida_kernwin.find_widget("ida-i18n") is not None,
        "panel_registered_as_ida_widget",
    )
    ancestors = "|".join(snap["ancestors"])
    record("panel_ancestors", ancestors)
    check("Dock" in ancestors, "panel_docked_in_ida_dock_area", ancestors)
    main_x, _, main_w, _ = snap["main_rect"]
    panel_x, _ = snap["global_xy"]
    check(
        main_w > 0 and panel_x > main_x + main_w * 0.5,
        "panel_positioned_on_right",
        f"panel_x={panel_x}, main_x={main_x}, main_w={main_w}",
    )
    STATE["menubar_before_english"] = menubar_metrics()

    english = panel.findChild(QtWidgets.QRadioButton, "idaI18nEnglishOption")
    check(english is not None and english.isEnabled(), "english_option_enabled")
    english.click()
    QtCore.QTimer.singleShot(700, phase_after_english)


@guard
def phase_after_english() -> None:
    record("phase", "after_english")
    config = read_config()
    record("config_after_english", config)
    check("language=en" in config, "config_saved_english", config)
    ok, dump = run_diagnostics("en")
    check(ok, "diagnostics_action_en", ok)
    headers = parse_dump_headers(dump)
    stats = dump_stats(dump)
    record("en_headers", headers)
    record("en_stats", stats)
    check(headers.get("active") == "0", "english_inactive", headers.get("active"))
    check(headers.get("language") == "en", "english_language", headers.get("language"))
    check(stats["menu_changed"] == 0, "english_menus_restored", stats)
    check(stats["widget_translated"] == 0, "english_widgets_restored", stats)

    panel = find_language_panel()
    check(panel is not None, "panel_still_open_after_english")
    if panel is None:
        finish("FAIL", 1)
        return
    STATE["en_panel"] = panel_snapshot(panel)
    snap = STATE["en_panel"]
    record("english_panel_snapshot", snap)
    check(not snap["dialogs"], "no_modal_dialog_after_english", snap["dialogs"])
    check(
        snap["labels"].get("idaI18nPanelTitle") == "Interface Language",
        "panel_title_english",
        snap["labels"].get("idaI18nPanelTitle"),
    )
    check(
        snap["labels"].get("idaI18nPanelDescription")
        == "Choose the language used by the IDA interface.",
        "panel_description_english",
        snap["labels"].get("idaI18nPanelDescription"),
    )
    check(
        snap["labels"].get("idaI18nPanelHint")
        == "Changes take effect immediately and are saved automatically.",
        "panel_hint_english",
        snap["labels"].get("idaI18nPanelHint"),
    )
    check(snap["group_title"] == "Language", "panel_group_title_english", snap["group_title"])
    check(snap["chinese_text"] == "简体中文", "chinese_option_native_en", snap["chinese_text"])
    check(snap["english_text"] == "English", "english_option_native_en", snap["english_text"])
    check(snap["chinese_checked"] is False, "chinese_option_unchecked_en")
    check(snap["english_checked"] is True, "english_option_checked_en")
    check(
        [panel.width(), panel.height(), panel.x(), panel.y()] == STATE["panel_geometry"],
        "panel_geometry_preserved_after_language_switch",
        [panel.width(), panel.height(), panel.x(), panel.y()],
    )
    controls = visible_cjk_controls()
    check(not controls, "english_visible_controls_restored", controls[:12])
    menubar = find_main_menubar()
    check(menubar is not None, "english_menubar_found")
    if menubar is not None:
        check(not bool(menubar.property("_idazhcn_styled")), "english_menu_proxy_detached")
    en_menubar = menubar_metrics()
    compare_chinese_menubar_widths(STATE["menubar_before_english"], en_menubar)
    STATE["en_menubar"] = en_menubar

    chinese = panel.findChild(QtWidgets.QRadioButton, "idaI18nChineseOption")
    check(chinese is not None and chinese.isEnabled(), "chinese_option_enabled")
    chinese.click()
    QtCore.QTimer.singleShot(700, phase_after_chinese)


@guard
def phase_after_chinese() -> None:
    record("phase", "after_chinese")
    config = read_config()
    record("config_after_chinese", config)
    check("language=zh_CN" in config, "config_saved_chinese", config)
    ok, dump = run_diagnostics("zh2")
    check(ok, "diagnostics_action_zh2", ok)
    headers = parse_dump_headers(dump)
    stats = dump_stats(dump)
    record("zh2_headers", headers)
    record("zh2_stats", stats)
    check(headers.get("active") == "1", "chinese_reactivated", headers.get("active"))
    check(headers.get("language") == "zh_CN", "chinese_language", headers.get("language"))
    check(stats["menu_changed"] > 100, "chinese_menus_retranslated", stats)
    check(
        "QStyleSheetStyle" in headers.get("application_style", ""),
        "original_style_sheet_style_preserved_again",
        headers.get("application_style"),
    )
    check(
        "QWindowsVistaStyle" in headers.get("proxy_base_style", ""),
        "original_base_style_preserved_again",
        headers.get("proxy_base_style"),
    )

    panel = find_language_panel()
    check(panel is not None, "panel_still_open_after_chinese")
    if panel is None:
        finish("FAIL", 1)
        return
    snap = panel_snapshot(panel)
    record("chinese_panel_snapshot_again", snap)
    check(snap["labels"].get("idaI18nPanelTitle") == "界面语言", "panel_title_chinese_again")
    check(snap["chinese_checked"] is True and snap["english_checked"] is False,
          "chinese_option_selected_again")
    check(
        [panel.width(), panel.height(), panel.x(), panel.y()] == STATE["panel_geometry"],
        "panel_geometry_preserved_after_return",
        [panel.width(), panel.height(), panel.x(), panel.y()],
    )
    check(snap["main_rect"] == STATE["zh_panel"]["main_rect"], "main_window_geometry_preserved")
    check(menubar_metrics()["actions"] == STATE["menubar_before_english"]["actions"],
          "menubar_geometry_restored")

    before_count = sum(1 for w in all_widgets() if w.objectName() == "idaI18nPanel")
    before_panel_ptr = cpp_pointer(panel)
    returned = ida_kernwin.process_ui_action("idai18n:language")
    check(bool(returned), "language_action_returned_again")
    QtCore.QTimer.singleShot(450, lambda: phase_reopen_checked(before_count, before_panel_ptr))


@guard
def phase_reopen_checked(before_count: int, before_panel_ptr: int) -> None:
    record("phase", "reopen_checked")
    panels = [w for w in all_widgets() if w.objectName() == "idaI18nPanel" and w.isVisible()]
    check(len(panels) == 1 and before_count == 1, "single_language_panel_instance",
          f"before={before_count}, after={len(panels)}")
    if panels:
        check(cpp_pointer(panels[0]) == before_panel_ptr, "panel_instance_reused")
        check(
            [panels[0].width(), panels[0].height(), panels[0].x(), panels[0].y()]
            == STATE["panel_geometry"],
            "panel_geometry_preserved_after_reopen",
        )
    finish("PASS" if not FAILURES else "FAIL", 0 if not FAILURES else 1)


def main() -> None:
    flush_report("RUNNING")
    QtCore.QTimer.singleShot(1400, phase_initial)
    QtCore.QTimer.singleShot(
        60000,
        lambda: (
            FAILURES.append("watchdog timeout"),
            flush_report("TIMEOUT"),
            ida_pro.qexit(2),
        ),
    )


main()
