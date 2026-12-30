#include <ida_i18n/translation_catalog.h>

#include <QCoreApplication>
#include <QTextStream>

#include <cstdlib>

extern const char kEmbeddedCatalogData[];
extern const std::size_t kEmbeddedCatalogSize;

namespace
{
int failures = 0;

void expect(bool condition, const QString &message)
{
  if (condition)
    return;
  ++failures;
  QTextStream(stderr) << "FAIL: " << message << '\n';
}

void expect_equal(const QString &actual, const QString &expected, const QString &label)
{
  expect(actual == expected,
         QStringLiteral("%1: expected '%2', got '%3'").arg(label, expected, actual));
}

void test_catalog_validation(const TranslationCatalog &catalog)
{
  expect(catalog.size() > 500, QStringLiteral("catalog should contain substantial coverage"));
  expect(catalog.duplicateKeys().isEmpty(),
         QStringLiteral("catalog has conflicting duplicate keys: %1")
             .arg(catalog.duplicateKeys().join(QStringLiteral(", "))));
  for (const QString &warning : catalog.warnings())
  {
    if (warning.contains(QStringLiteral("missing tab"))
        || warning.contains(QStringLiteral("empty translation"))
        || warning.contains(QStringLiteral("empty source")))
    {
      expect(false, QStringLiteral("catalog warning: %1").arg(warning));
    }
  }
}

void test_static_translation(const TranslationCatalog &catalog)
{
  expect_equal(catalog.translate(QStringLiteral("&File"), TextContext::Display),
               QStringLiteral("文件(&F)"), QStringLiteral("menu accelerator"));
  expect_equal(catalog.translate(QStringLiteral("Deb&ugger"), TextContext::Display),
               QStringLiteral("调试器(&U)"), QStringLiteral("menu accelerator mid-word"));
  expect_equal(catalog.translate(QStringLiteral("~J~ump to address..."), TextContext::Display),
               QStringLiteral("跳转到地址(&J)..."), QStringLiteral("IDA-style accelerator"));
  expect_equal(catalog.translate(QStringLiteral("Save &as..."), TextContext::Display),
               QStringLiteral("另存为(&A)..."), QStringLiteral("ellipsis and accelerator"));
  expect_equal(catalog.translate(QStringLiteral("Name:"), TextContext::Display),
               QStringLiteral("名称："), QStringLiteral("full-width colon"));
  expect_equal(catalog.translate(QStringLiteral("Language"), TextContext::WindowTitle),
               QStringLiteral("语言"), QStringLiteral("window title"));
  expect_equal(catalog.translate(QStringLiteral("Language..."), TextContext::Display),
               QStringLiteral("语言..."), QStringLiteral("ellipsis-only label"));
  expect_equal(
      catalog.translate(QStringLiteral("Select the interface language. Changes take effect immediately."),
                        TextContext::Display),
      QStringLiteral("选择界面语言，更改会立即生效。"), QStringLiteral("settings intro"));
  expect_equal(catalog.translate(QStringLiteral("Open\tCtrl+O"), TextContext::Display),
               QStringLiteral("Open\tCtrl+O"), QStringLiteral("plain translate keeps shortcut"));
  expect_equal(catalog.translateStyleText(QStringLiteral("&Save\tCtrl+S")),
               QStringLiteral("保存\tCtrl+S"), QStringLiteral("style text preserves shortcut"));
}

void test_dynamic_translation(const TranslationCatalog &catalog)
{
  expect_equal(catalog.translate(QStringLiteral("IDA View-A"), TextContext::WindowTitle),
               QStringLiteral("IDA 视图-A"), QStringLiteral("dynamic IDA view"));
  expect_equal(catalog.translate(QStringLiteral("Hex View-2"), TextContext::WindowTitle),
               QStringLiteral("十六进制视图-2"), QStringLiteral("dynamic hex view"));
  expect_equal(catalog.translate(QStringLiteral("Pseudocode-A"), TextContext::WindowTitle),
               QStringLiteral("伪代码-A"), QStringLiteral("dynamic pseudocode view"));
  expect_equal(catalog.translate(QStringLiteral("Line 12 of 34"), TextContext::Tooltip),
               QStringLiteral("第 12 行，共 34 行"), QStringLiteral("dynamic line status"));
  expect_equal(catalog.translate(QStringLiteral("AU: idle"), TextContext::Tooltip),
               QStringLiteral("自动分析：空闲"), QStringLiteral("dynamic auto-analysis idle"));
  expect_equal(catalog.translate(QStringLiteral("Disk: 42GB"), TextContext::Tooltip),
               QStringLiteral("磁盘：42GB"), QStringLiteral("dynamic disk status"));
  expect_equal(catalog.translate(QStringLiteral("Local Types: Types"), TextContext::WindowTitle),
               QStringLiteral("本地类型：类型"), QStringLiteral("dynamic local types title"));
  expect_equal(catalog.translate(QStringLiteral("xrefs to main"), TextContext::WindowTitle),
               QStringLiteral("main 的交叉引用"), QStringLiteral("dynamic xrefs title"));
  expect_equal(catalog.translate(QStringLiteral("Name:"), TextContext::Display),
               QStringLiteral("名称："), QStringLiteral("normalized colon lookup"));
  expect_equal(catalog.translate(QStringLiteral("Extra line background overlay #7"),
                                 TextContext::Plain),
               QStringLiteral("额外行背景叠加 #7"), QStringLiteral("dynamic overlay index"));
  expect_equal(catalog.translate(QStringLiteral("Highlight background #8"), TextContext::Plain),
               QStringLiteral("高亮背景 #8"), QStringLiteral("dynamic highlight index"));
  expect_equal(catalog.translate(QStringLiteral("Copy \"sub_130001000\""), TextContext::Plain),
               QStringLiteral("复制“sub_130001000”"), QStringLiteral("dynamic copy menu item"));
  expect_equal(catalog.translate(QStringLiteral("String literal at 130001550"),
                                 TextContext::WindowTitle),
               QStringLiteral("130001550 处的字符串字面量"), QStringLiteral("dynamic window title"));
  expect_equal(catalog.translate(QStringLiteral("Undo Compiler..."), TextContext::Plain),
               QStringLiteral("撤销编译器..."), QStringLiteral("dynamic undo menu item"));
  expect_equal(catalog.translate(QStringLiteral("Snapshot of target.dll"), TextContext::Plain),
               QStringLiteral("target.dll 的快照"), QStringLiteral("dynamic snapshot name"));
  expect_equal(catalog.translate(QStringLiteral("Switch to window #3"), TextContext::Tooltip),
               QStringLiteral("切换到窗口 #3"), QStringLiteral("dynamic window switch tooltip"));
  expect_equal(catalog.translate(QStringLiteral("Export \"IDA View-A\" to &HTML..."),
                                 TextContext::Plain),
               QStringLiteral("将“IDA View-A”导出为 HTML..."),
               QStringLiteral("dynamic export view menu item"));
  expect_equal(catalog.translate(QStringLiteral("Revert function DllMain"), TextContext::Plain),
               QStringLiteral("还原函数 DllMain"), QStringLiteral("dynamic revert function item"));
}

void test_rich_text(const TranslationCatalog &catalog)
{
  expect_equal(
      catalog.translate(QStringLiteral("<b>Thank you for using our demo version!</b>"),
                        TextContext::Display),
      QStringLiteral("<b>感谢您使用我们的演示版本！</b>"), QStringLiteral("rich text label"));
  expect_equal(
      catalog.translate(QStringLiteral("<a href=\"https://example.test\">&Open file</a>"),
                        TextContext::Display),
      QStringLiteral("<a href=\"https://example.test\">打开文件(&O)</a>"),
      QStringLiteral("rich text preserves markup and attributes"));
  expect_equal(catalog.translate(QStringLiteral("<b>Unmapped markup text</b>"), TextContext::Display),
               QStringLiteral("<b>Unmapped markup text</b>"),
               QStringLiteral("unknown rich text remains untouched"));
}

void test_untranslated_content_stability(const TranslationCatalog &catalog)
{
  const QStringList samples = {
      QStringLiteral("https://hex-rays.com"),
      QStringLiteral("0x140001000"),
      QStringLiteral("C:\\Windows\\System32\\ntdll.dll"),
      QStringLiteral("printf"),
      QStringLiteral("_main"),
      QStringLiteral("sub_140001000"),
  };
  for (const QString &sample : samples)
    expect_equal(catalog.translate(sample, TextContext::Display), sample,
                 QStringLiteral("untranslated sample"));
}
}

int main(int argc, char **argv)
{
  QCoreApplication app(argc, argv);
  TranslationCatalog catalog;
  QString error;
  if (!catalog.loadEmbedded(&error))
  {
    QTextStream(stderr) << "Failed to load embedded catalog: " << error << '\n';
    return 1;
  }

  test_catalog_validation(catalog);
  test_static_translation(catalog);
  test_dynamic_translation(catalog);
  test_rich_text(catalog);
  test_untranslated_content_stability(catalog);

  if (failures)
  {
    QTextStream(stderr) << failures << " test(s) failed\n";
    return 1;
  }
  QTextStream(stdout) << "All catalog tests passed (" << catalog.size() << " entries)\n";
  return 0;
}

