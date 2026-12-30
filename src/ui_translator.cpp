#include <ida_i18n/ui_translator.h>

#include <QAbstractButton>
#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QDockWidget>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProxyStyle>
#include <QPushButton>
#include <QRadioButton>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVariant>
#include <QWidget>

#include <private/qstylesheetstyle_p.h>

#include <algorithm>

namespace
{
constexpr auto kKeepTextProperty = "idazhcn_keep_text";
const QString kOrigPrefix = QStringLiteral("_idazhcn_orig_");
const QString kAppliedPrefix = QStringLiteral("_idazhcn_applied_");

bool has_ascii_letter(const QString &text)
{
  for (const QChar ch : text)
  {
    const ushort u = ch.toUpper().unicode();
    if (u >= 'A' && u <= 'Z')
      return true;
  }
  return false;
}

QStyle *makeBaseStyle(const QString &preferred_key)
{
  QStyle *base = nullptr;
  if (!preferred_key.isEmpty())
    base = QStyleFactory::create(preferred_key);
  if (!base && QApplication::style())
    base = QStyleFactory::create(QApplication::style()->name());
  return base;
}

QString normalized_nonempty(const QString &text)
{
  return text.trimmed();
}

QStyle *unwrap_base_style(QStyle *style)
{
  QStyle *current = style;
  int depth = 0;
  while (current && depth < 4)
  {
    if (qstrcmp(current->metaObject()->className(), "QStyleSheetStyle") == 0)
    {
      current = reinterpret_cast<const QStyleSheetStyle *>(current)->base;
      ++depth;
      continue;
    }
    if (auto *proxy = qobject_cast<QProxyStyle *>(current))
    {
      QStyle *base = proxy->baseStyle();
      if (!base || base == current)
        break;
      current = base;
      ++depth;
      continue;
    }
    break;
  }
  return current;
}
}

class TranslationProxyStyle final : public QProxyStyle
{
public:
  TranslationProxyStyle(UiTranslator *owner, const QString &preferred_key)
      : QProxyStyle(makeBaseStyle(preferred_key)), owner_(owner)
  {
  }

  void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                   const QWidget *widget = nullptr) const override
  {
    if (!owner_ || !owner_->isActive() || !option)
    {
      QProxyStyle::drawControl(element, option, painter, widget);
      return;
    }

    switch (element)
    {
      case CE_MenuBarItem:
      case CE_MenuItem:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionMenuItem *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionMenuItem copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_TabBarTab:
      case CE_TabBarTabLabel:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionTab *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionTab copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_Header:
      case CE_HeaderSection:
      case CE_HeaderLabel:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionHeader *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionHeader copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_ToolButtonLabel:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionToolButton *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionToolButton copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_PushButtonLabel:
      case CE_CheckBoxLabel:
      case CE_RadioButtonLabel:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionButton *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionButton copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_ComboBoxLabel:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionComboBox *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->currentText, &changed);
          if (changed)
          {
            QStyleOptionComboBox copy(*opt);
            copy.currentText = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      case CE_ItemViewItem:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionViewItem *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionViewItem copy(*opt);
            copy.text = zh;
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
          }
        }
        break;
      }
      default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
  }

  void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                          QPainter *painter, const QWidget *widget = nullptr) const override
  {
    if (owner_ && owner_->isActive() && option && control == CC_GroupBox)
    {
      if (const auto *opt = qstyleoption_cast<const QStyleOptionGroupBox *>(option))
      {
        bool changed = false;
        const QString zh = owner_->styleTranslate(opt->text, &changed);
        if (changed)
        {
          QStyleOptionGroupBox copy(*opt);
          copy.text = zh;
          QProxyStyle::drawComplexControl(control, &copy, painter, widget);
          return;
        }
      }
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
  }

  void drawItemText(QPainter *painter, const QRect &rect, int flags, const QPalette &palette,
                    bool enabled, const QString &text,
                    QPalette::ColorRole textRole = QPalette::NoRole) const override
  {
    if (owner_ && owner_->isActive() && !text.isEmpty())
    {
      bool changed = false;
      const QString zh = owner_->styleTranslate(text, &changed);
      if (changed)
      {
        QProxyStyle::drawItemText(painter, rect, flags, palette, enabled, zh, textRole);
        return;
      }
    }
    QProxyStyle::drawItemText(painter, rect, flags, palette, enabled, text, textRole);
  }

  QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                         const QWidget *widget) const override
  {
    if (!owner_ || !owner_->isActive() || !option)
      return QProxyStyle::sizeFromContents(type, option, size, widget);

    const auto split_tab = [](const QString &text)
    {
      const qsizetype tab = text.indexOf(QLatin1Char('\t'));
      return tab < 0 ? text : text.left(tab);
    };
    const auto measure_source = [&](const QString &raw)
    {
      const NormalizedText n = TranslationCatalog::normalize(split_tab(raw));
      return n.body + n.colon + n.ellipsis;
    };
    const auto measure_size = [&](const QString &text, bool use_bounding)
    {
      const QFontMetrics fm(option->fontMetrics);
      const int flags = Qt::TextSingleLine | Qt::TextShowMnemonic;
      if (use_bounding)
        return fm.boundingRect(QRect(), flags, text).size();
      return fm.size(flags, text);
    };
    const auto adjusted_for_text = [&](const QString &source_raw, const QString &zh_raw,
                                       bool use_bounding, bool width_only)
    {
      const QString source = measure_source(source_raw);
      const QString zh = split_tab(zh_raw);
      if (source.isEmpty() || zh.isEmpty())
        return size;
      const QSize old_size = measure_size(source, use_bounding);
      const QSize new_size = measure_size(zh, use_bounding);
      QSize adjusted = size;
      adjusted.setWidth(std::max(0, size.width() + new_size.width() - old_size.width()));
      if (!width_only)
        adjusted.setHeight(std::max(0, size.height() + new_size.height() - old_size.height()));
      return adjusted;
    };

    switch (type)
    {
      case CT_MenuBarItem:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionMenuItem *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionMenuItem copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, false, false), widget);
          }
        }
        break;
      }
      case CT_MenuItem:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionMenuItem *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionMenuItem copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, true, true), widget);
          }
        }
        break;
      }
      case CT_TabBarTab:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionTab *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionTab copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, false, true), widget);
          }
        }
        break;
      }
      case CT_HeaderSection:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionHeader *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionHeader copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, true, true), widget);
          }
        }
        break;
      }
      case CT_ToolButton:
      {
        if (const auto *tool_button = qobject_cast<const QToolButton *>(widget);
            tool_button && tool_button->toolButtonStyle() == Qt::ToolButtonIconOnly)
        {
          break;
        }
        if (const auto *opt = qstyleoption_cast<const QStyleOptionToolButton *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionToolButton copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, false, false), widget);
          }
        }
        break;
      }
      case CT_PushButton:
      case CT_CheckBox:
      case CT_RadioButton:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionButton *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionButton copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->text, zh, false, false), widget);
          }
        }
        break;
      }
      case CT_ComboBox:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionComboBox *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->currentText, &changed);
          if (changed)
          {
            QStyleOptionComboBox copy(*opt);
            copy.currentText = zh;
            return QProxyStyle::sizeFromContents(
                type, &copy, adjusted_for_text(opt->currentText, zh, false, true), widget);
          }
        }
        break;
      }
      case CT_ItemViewItem:
      {
        if (const auto *opt = qstyleoption_cast<const QStyleOptionViewItem *>(option))
        {
          bool changed = false;
          const QString zh = owner_->styleTranslate(opt->text, &changed);
          if (changed)
          {
            QStyleOptionViewItem copy(*opt);
            copy.text = zh;
            return QProxyStyle::sizeFromContents(type, &copy, size, widget);
          }
        }
        break;
      }
      default:
        break;
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
  }

private:
  UiTranslator *owner_ = nullptr;
};

UiTranslator::UiTranslator(QObject *parent) : QObject(parent)
{
}

UiTranslator::~UiTranslator()
{
  shutdown();
}

bool UiTranslator::initialize(QString *error)
{
  if (initialized_)
    return true;
  openDebugLog();
  QString catalog_error;
  if (!catalog_.loadEmbedded(&catalog_error))
  {
    if (error)
      *error = catalog_error;
    logLine(QStringLiteral("catalog load failed: %1").arg(catalog_error));
    return false;
  }
  logLine(QStringLiteral("catalog loaded: %1 entries, %2 warnings")
              .arg(catalog_.size())
              .arg(catalog_.warnings().size()));
  for (const QString &warning : catalog_.warnings())
    logLine(QStringLiteral("catalog warning: %1").arg(warning));
  initialized_ = true;
  return true;
}

QString UiTranslator::appStyleName() const
{
  if (!QApplication::style())
    return {};
  QStyle *style = QApplication::style();
  const QString object = style->objectName();
  const QString name = style->name();
  const QString class_name = QString::fromLatin1(style->metaObject()->className());
  return QStringLiteral("%1 (%2) [%3]").arg(object, name, class_name);
}

QString UiTranslator::proxyBaseStyleName() const
{
  if (!proxy_style_)
    return {};
  QStyle *base = proxy_style_->baseStyle();
  if (!base)
    return {};
  const QString object = base->objectName();
  const QString name = base->name();
  const QString class_name = QString::fromLatin1(base->metaObject()->className());
  return QStringLiteral("%1 (%2) [%3]").arg(object, name, class_name);
}

void UiTranslator::createProxyStyle()
{
  if (proxy_style_ || !QApplication::instance())
    return;
  QString preferred;
  if (QStyle *app_style = QApplication::style())
  {
    QStyle *base = unwrap_base_style(app_style);
    if (base)
      preferred = base->name();
    if (preferred.isEmpty())
      preferred = base ? base->objectName() : QString();
    logLine(QStringLiteral("application style unwrapped to: %1 (%2) [%3]")
                .arg(base ? base->objectName() : QString(),
                     base ? base->name() : QString(),
                     base ? QString::fromLatin1(base->metaObject()->className()) : QString()));
  }
  if (!debug_log_path_.isEmpty())
  {
    const QString qss =
        static_cast<QApplication *>(QCoreApplication::instance())->styleSheet();
    logLine(QStringLiteral("application stylesheet length: %1").arg(qss.size()));
    QFile qss_file(debug_log_path_ + QStringLiteral(".qss"));
    if (qss_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
      qss_file.write(qss.toUtf8());
  }
  proxy_style_ = new TranslationProxyStyle(this, preferred);
  logLine(QStringLiteral("style: application=%1, proxy base=%2")
              .arg(appStyleName(), proxyBaseStyleName()));
}

void UiTranslator::openDebugLog()
{
  debug_log_path_ = QString::fromLocal8Bit(QT::qgetenv("IDAI18N_DEBUG")).trimmed();
  if (debug_log_path_.isEmpty())
    return;
  const QFileInfo info(debug_log_path_);
  if (!info.absolutePath().isEmpty())
    QDir().mkpath(info.absolutePath());
  QFile file(debug_log_path_);
  if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
  {
    file.write("== ida-i18n debug log ==\n");
  }
}

void UiTranslator::logLine(const QString &message) const
{
  if (debug_log_path_.isEmpty())
    return;
  QFile file(debug_log_path_);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    return;
  file.write("[ida-i18n] ");
  file.write(message.toUtf8());
  file.write("\n");
}

void UiTranslator::logMessage(const QString &message) const
{
  logLine(message);
}

bool UiTranslator::containsCjk(const QString &text)
{
  for (const QChar ch : text)
  {
    const ushort u = ch.unicode();
    if ((u >= 0x3400 && u <= 0x9FFF) || (u >= 0xF900 && u <= 0xFAFF))
      return true;
  }
  return false;
}

QString UiTranslator::origPropertyName(const QString &id)
{
  return kOrigPrefix + id;
}

QString UiTranslator::appliedPropertyName(const QString &id)
{
  return kAppliedPrefix + id;
}

bool UiTranslator::translateText(const QString &original, TextContext context,
                                 QString *translated, bool *changed) const
{
  const QString zh = catalog_.translate(original, context, changed);
  if (translated)
    *translated = zh;
  return changed && *changed;
}

QString UiTranslator::styleTranslate(const QString &raw, bool *changed) const
{
  if (!active_)
  {
    if (changed)
      *changed = false;
    return raw;
  }
  bool local_changed = false;
  QString out = catalog_.translateStyleText(raw, &local_changed);
  if (!local_changed && !raw.isEmpty())
    noteMissingText(raw, QStringLiteral("style"));
  if (changed)
    *changed = local_changed;
  return out;
}

QString UiTranslator::plainTranslate(const QString &raw, TextContext context, bool *changed) const
{
  return catalog_.translate(raw, context, changed);
}

void UiTranslator::processTrackedText(QObject *object, const QString &id, const QString &current,
                                      const std::function<void(const QString &)> &setter,
                                      TextContext context)
{
  if (!object || current.isEmpty())
    return;
  const QString orig_name = origPropertyName(id);
  const QString applied_name = appliedPropertyName(id);
  const QVariant orig_value = object->property(orig_name.toLatin1().constData());
  const QVariant applied_value = object->property(applied_name.toLatin1().constData());
  const QString applied = applied_value.toString();

  QString original = current;
  if (applied_value.isValid() && orig_value.isValid() && current == applied)
    original = orig_value.toString();

  const QString normalized = normalized_nonempty(original);
  if (normalized.isEmpty() || containsCjk(normalized) || !has_ascii_letter(normalized))
  {
    if (applied_value.isValid() && current != applied)
    {
      object->setProperty(orig_name.toLatin1().constData(), QVariant());
      object->setProperty(applied_name.toLatin1().constData(), QVariant());
    }
    return;
  }

  bool changed = false;
  QString translated;
  translateText(original, context, &translated, &changed);
  if (changed && translated != current)
  {
    object->setProperty(orig_name.toLatin1().constData(), original);
    object->setProperty(applied_name.toLatin1().constData(), translated);
    const bool previous_applying = applying_;
    applying_ = true;
    setter(translated);
    applying_ = previous_applying;
    return;
  }

  if (!changed)
  {
    noteMissingText(original, id);
    if (applied_value.isValid() && current != applied)
    {
      object->setProperty(orig_name.toLatin1().constData(), QVariant());
      object->setProperty(applied_name.toLatin1().constData(), QVariant());
    }
  }
}

void UiTranslator::restoreTrackedText(QObject *object, const QString &id, const QString &current,
                                      const std::function<void(const QString &)> &setter)
{
  if (!object)
    return;
  const QString orig_name = origPropertyName(id);
  const QString applied_name = appliedPropertyName(id);
  const QVariant orig_value = object->property(orig_name.toLatin1().constData());
  const QVariant applied_value = object->property(applied_name.toLatin1().constData());
  if (applied_value.isValid())
  {
    const QString applied = applied_value.toString();
    if (current == applied && orig_value.isValid())
    {
      const bool previous_applying = applying_;
      applying_ = true;
      setter(orig_value.toString());
      applying_ = previous_applying;
    }
    object->setProperty(orig_name.toLatin1().constData(), QVariant());
    object->setProperty(applied_name.toLatin1().constData(), QVariant());
  }
}

void UiTranslator::processAction(QAction *action)
{
  if (!action || action->isSeparator())
    return;
  processTrackedText(action, QStringLiteral("tooltip"), action->toolTip(),
                     [action](const QString &s) { action->setToolTip(s); }, TextContext::Tooltip);
  processTrackedText(action, QStringLiteral("statustip"), action->statusTip(),
                     [action](const QString &s) { action->setStatusTip(s); }, TextContext::Tooltip);
  processTrackedText(action, QStringLiteral("whatsthis"), action->whatsThis(),
                     [action](const QString &s) { action->setWhatsThis(s); }, TextContext::Tooltip);
  if (debug_log_path_.isEmpty())
    return;
  const QString label = action->text();
  bool changed = false;
  styleTranslate(label, &changed);
  const QString tooltip = action->toolTip();
  if (!changed && !label.isEmpty())
    noteMissingText(label, QStringLiteral("action"));
  if (!tooltip.isEmpty())
    noteMissingText(tooltip, QStringLiteral("action-tooltip"));
}

void UiTranslator::restoreAction(QAction *action)
{
  if (!action)
    return;
  restoreTrackedText(action, QStringLiteral("tooltip"), action->toolTip(),
                     [action](const QString &s) { action->setToolTip(s); });
  restoreTrackedText(action, QStringLiteral("statustip"), action->statusTip(),
                     [action](const QString &s) { action->setStatusTip(s); });
  restoreTrackedText(action, QStringLiteral("whatsthis"), action->whatsThis(),
                     [action](const QString &s) { action->setWhatsThis(s); });
}

void UiTranslator::processActions(QWidget *widget)
{
  if (!widget)
    return;
  const QList<QAction *> actions = widget->actions();
  for (QAction *action : actions)
    processAction(action);
  if (auto *bar = qobject_cast<QToolBar *>(widget))
  {
    if (QAction *toggle = bar->toggleViewAction())
      processAction(toggle);
  }
  else if (auto *dock = qobject_cast<QDockWidget *>(widget))
  {
    if (QAction *toggle = dock->toggleViewAction())
      processAction(toggle);
  }
}

void UiTranslator::ensureStyled(QWidget *widget)
{
  if (!widget || !proxy_style_)
    return;
  auto it = styled_widgets_.find(widget);
  if (it != styled_widgets_.end())
  {
    widget->setProperty("_idazhcn_styled", true);
    return;
  }

  StyleRecord record;
  record.had_explicit_style = widget->testAttribute(Qt::WA_SetStyle);
  if (record.had_explicit_style && widget->style())
    record.original_style = widget->style();
  QObject::connect(widget, &QObject::destroyed, this, [this](QObject *object)
                   { styled_widgets_.remove(static_cast<QWidget *>(object)); });
  widget->setStyle(proxy_style_);
  widget->setProperty("_idazhcn_styled", true);
  styled_widgets_.insert(widget, record);
  widget->updateGeometry();
  widget->update();
}

void UiTranslator::detachAllStyles()
{
  if (!proxy_style_)
  {
    styled_widgets_.clear();
    return;
  }
  for (auto it = styled_widgets_.begin(); it != styled_widgets_.end(); ++it)
  {
    QWidget *widget = it.key();
    if (!widget)
      continue;
    applying_ = true;
    if (it->had_explicit_style && it->original_style)
      widget->setStyle(it->original_style.data());
    else
      widget->setStyle(nullptr);
    widget->setProperty("_idazhcn_styled", QVariant());
    widget->updateGeometry();
    widget->update();
    applying_ = false;
  }
  styled_widgets_.clear();
}

void UiTranslator::processWidget(QWidget *widget)
{
  if (!widget)
    return;

  if (!debug_log_path_.isEmpty())
  {
    const auto note_raw = [this](const QString &text, const char *where)
    {
      if (text.isEmpty() || containsCjk(text))
        return;
      bool changed = false;
      catalog_.translate(text, TextContext::Plain, &changed);
      if (!changed)
        noteMissingText(text, QString::fromLatin1(where));
    };
    if (auto *button = qobject_cast<QAbstractButton *>(widget))
      note_raw(button->text(), "button");
    else if (auto *label = qobject_cast<QLabel *>(widget))
      note_raw(label->text(), "label");
    else if (auto *group = qobject_cast<QGroupBox *>(widget))
      note_raw(group->title(), "groupbox");
    if (auto *combo = qobject_cast<QComboBox *>(widget))
    {
      if (!combo->property(kKeepTextProperty).toBool())
      {
        const int limit = std::min(combo->count(), 200);
        for (int i = 0; i < limit; ++i)
          note_raw(combo->itemText(i), "combo-item");
      }
    }
    if (auto *tabs = qobject_cast<QTabBar *>(widget))
    {
      for (int i = 0; i < tabs->count(); ++i)
        note_raw(tabs->tabText(i), "tab");
    }
    if (auto *header = qobject_cast<QHeaderView *>(widget))
    {
      if (QAbstractItemModel *model = header->model())
      {
        const int limit = std::min(header->count(), 100);
        for (int i = 0; i < limit; ++i)
          note_raw(model->headerData(i, header->orientation(), Qt::DisplayRole).toString(),
                   "header");
      }
    }
  }

  const bool direct_text = widget->property("idazhcn_direct_text").toBool();
  if (auto *button = qobject_cast<QAbstractButton *>(widget))
  {
    if (direct_text)
    {
      processTrackedText(widget, QStringLiteral("text"), button->text(),
                         [button](const QString &s) { button->setText(s); }, TextContext::Plain);
    }
  }
  else if (auto *label = qobject_cast<QLabel *>(widget))
  {
    if (direct_text || Qt::mightBeRichText(label->text()))
    {
      processTrackedText(widget, QStringLiteral("text"), label->text(),
                         [label](const QString &s) { label->setText(s); }, TextContext::Plain);
    }
  }
  else if (auto *group = qobject_cast<QGroupBox *>(widget))
  {
    if (direct_text)
    {
      processTrackedText(widget, QStringLiteral("title"), group->title(),
                         [group](const QString &s) { group->setTitle(s); }, TextContext::Plain);
    }
  }

  if (auto *edit = qobject_cast<QLineEdit *>(widget))
  {
    processTrackedText(widget, QStringLiteral("placeholder"), edit->placeholderText(),
                       [edit](const QString &s) { edit->setPlaceholderText(s); },
                       TextContext::Plain);
  }
  else if (auto *plain = qobject_cast<QPlainTextEdit *>(widget))
  {
    processTrackedText(widget, QStringLiteral("placeholder"), plain->placeholderText(),
                       [plain](const QString &s) { plain->setPlaceholderText(s); },
                       TextContext::Plain);
  }
  else if (auto *text_edit = qobject_cast<QTextEdit *>(widget))
  {
    processTrackedText(widget, QStringLiteral("placeholder"), text_edit->placeholderText(),
                       [text_edit](const QString &s) { text_edit->setPlaceholderText(s); },
                       TextContext::Plain);
  }
  else if (auto *combo = qobject_cast<QComboBox *>(widget))
  {
    processTrackedText(widget, QStringLiteral("placeholder"), combo->placeholderText(),
                       [combo](const QString &s) { combo->setPlaceholderText(s); },
                       TextContext::Plain);
  }

  const bool dialog_window = widget->isWindow() && !qobject_cast<QDockWidget *>(widget)
                             && ((widget->windowFlags() & Qt::WindowType_Mask) == Qt::Dialog
                                 || widget->windowFlags() == Qt::Dialog);
  if (dialog_window)
  {
    processTrackedText(widget, QStringLiteral("windowtitle"), widget->windowTitle(),
                       [widget](const QString &s) { widget->setWindowTitle(s); },
                       TextContext::WindowTitle);
  }

  processTrackedText(widget, QStringLiteral("tooltip"), widget->toolTip(),
                     [widget](const QString &s) { widget->setToolTip(s); }, TextContext::Tooltip);
  processTrackedText(widget, QStringLiteral("statustip"), widget->statusTip(),
                     [widget](const QString &s) { widget->setStatusTip(s); }, TextContext::Tooltip);
  processTrackedText(widget, QStringLiteral("whatsthis"), widget->whatsThis(),
                     [widget](const QString &s) { widget->setWhatsThis(s); }, TextContext::Tooltip);

  processActions(widget);

  if (qobject_cast<QMenu *>(widget) || qobject_cast<QMenuBar *>(widget)
      || qobject_cast<QTabBar *>(widget) || qobject_cast<QHeaderView *>(widget)
      || qobject_cast<QAbstractButton *>(widget) || qobject_cast<QLabel *>(widget)
      || qobject_cast<QGroupBox *>(widget) || qobject_cast<QComboBox *>(widget))
  {
    ensureStyled(widget);
  }
  if (auto *combo = qobject_cast<QComboBox *>(widget))
  {
    if (QAbstractItemView *view = combo->view())
      ensureStyled(view);
  }
}

void UiTranslator::restoreWidget(QWidget *widget)
{
  if (!widget)
    return;
  if (auto *button = qobject_cast<QAbstractButton *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("text"), button->text(),
                       [button](const QString &s) { button->setText(s); });
  }
  else if (auto *label = qobject_cast<QLabel *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("text"), label->text(),
                       [label](const QString &s) { label->setText(s); });
  }
  else if (auto *group = qobject_cast<QGroupBox *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("title"), group->title(),
                       [group](const QString &s) { group->setTitle(s); });
  }

  if (auto *edit = qobject_cast<QLineEdit *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("placeholder"), edit->placeholderText(),
                       [edit](const QString &s) { edit->setPlaceholderText(s); });
  }
  else if (auto *plain = qobject_cast<QPlainTextEdit *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("placeholder"), plain->placeholderText(),
                       [plain](const QString &s) { plain->setPlaceholderText(s); });
  }
  else if (auto *text_edit = qobject_cast<QTextEdit *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("placeholder"), text_edit->placeholderText(),
                       [text_edit](const QString &s) { text_edit->setPlaceholderText(s); });
  }
  else if (auto *combo = qobject_cast<QComboBox *>(widget))
  {
    restoreTrackedText(widget, QStringLiteral("placeholder"), combo->placeholderText(),
                       [combo](const QString &s) { combo->setPlaceholderText(s); });
  }

  const bool dialog_window = widget->isWindow() && !qobject_cast<QDockWidget *>(widget)
                             && ((widget->windowFlags() & Qt::WindowType_Mask) == Qt::Dialog
                                 || widget->windowFlags() == Qt::Dialog);
  if (dialog_window)
  {
    restoreTrackedText(widget, QStringLiteral("windowtitle"), widget->windowTitle(),
                       [widget](const QString &s) { widget->setWindowTitle(s); });
  }
  restoreTrackedText(widget, QStringLiteral("tooltip"), widget->toolTip(),
                     [widget](const QString &s) { widget->setToolTip(s); });
  restoreTrackedText(widget, QStringLiteral("statustip"), widget->statusTip(),
                     [widget](const QString &s) { widget->setStatusTip(s); });
  restoreTrackedText(widget, QStringLiteral("whatsthis"), widget->whatsThis(),
                     [widget](const QString &s) { widget->setWhatsThis(s); });
  const QList<QAction *> actions = widget->actions();
  for (QAction *action : actions)
    restoreAction(action);
  if (auto *bar = qobject_cast<QToolBar *>(widget))
    restoreAction(bar->toggleViewAction());
  else if (auto *dock = qobject_cast<QDockWidget *>(widget))
    restoreAction(dock->toggleViewAction());
}

void UiTranslator::scheduleSweep(int delay_ms)
{
  if (!active_ || sweeping_ || shutting_down_ || !debounce_timer_)
    return;
  if (delay_ms <= 0)
  {
    debounce_timer_->start(0);
    return;
  }
  if (!debounce_timer_->isActive())
    debounce_timer_->start(delay_ms);
}

void UiTranslator::processTreeNow(QWidget *root)
{
  if (!active_ || !root || sweeping_ || applying_ || shutting_down_)
    return;
  const bool previous_sweeping = sweeping_;
  const bool previous_applying = applying_;
  sweeping_ = true;
  applying_ = true;
  processWidget(root);
  const QList<QWidget *> children = root->findChildren<QWidget *>();
  for (QWidget *child : children)
  {
    if (child)
      processWidget(child);
  }
  applying_ = previous_applying;
  sweeping_ = previous_sweeping;
  flushMissingLog();
}

void UiTranslator::sweepNow()
{
  if (!active_ || sweeping_ || shutting_down_ || !QApplication::instance())
    return;
  sweeping_ = true;
  applying_ = true;
  const QList<QWidget *> widgets = QApplication::allWidgets();
  for (QWidget *widget : widgets)
  {
    if (widget)
      processWidget(widget);
  }
  applying_ = false;
  sweeping_ = false;
  flushMissingLog();
}

void UiTranslator::refreshNow()
{
  if (active_)
    sweepNow();
}

void UiTranslator::startTimers()
{
  if (!QApplication::instance())
    return;
  if (!debounce_timer_)
  {
    debounce_timer_ = new QTimer(this);
    debounce_timer_->setSingleShot(true);
    QObject::connect(debounce_timer_, &QTimer::timeout, this, [this]() { sweepNow(); });
  }
  if (!sweep_timer_)
  {
    sweep_timer_ = new QTimer(this);
    sweep_timer_->setInterval(700);
    QObject::connect(sweep_timer_, &QTimer::timeout, this, [this]() { sweepNow(); });
  }
  if (!sweep_timer_->isActive())
    sweep_timer_->start();
  debounce_timer_->start(0);
  QApplication::instance()->installEventFilter(this);
}

void UiTranslator::stopTimers()
{
  if (QApplication::instance())
    QApplication::instance()->removeEventFilter(this);
  if (debounce_timer_)
    debounce_timer_->stop();
  if (sweep_timer_)
    sweep_timer_->stop();
}

bool UiTranslator::setActive(bool active)
{
  if (!initialized_)
  {
    QString error;
    if (!initialize(&error))
      return false;
  }
  if (shutting_down_)
    return false;
  if (active == active_)
  {
    if (active)
      refreshNow();
    return true;
  }

  if (!active)
  {
    active_ = false;
    stopTimers();
    applying_ = true;
    if (QApplication::instance())
    {
      const QList<QWidget *> widgets = QApplication::allWidgets();
      for (QWidget *widget : widgets)
      {
        if (widget)
          restoreWidget(widget);
      }
    }
    applying_ = false;
    detachAllStyles();
    if (QApplication::instance())
    {
      const QList<QWidget *> widgets = QApplication::allWidgets();
      for (QWidget *widget : widgets)
      {
        if (widget)
          widget->update();
      }
    }
    flushMissingLog();
    logLine(QStringLiteral("translation deactivated"));
    return true;
  }

  if (!QApplication::instance() || !QApplication::style())
  {
    logLine(QStringLiteral("cannot activate: QApplication is not available"));
    return false;
  }
  active_ = true;
  createProxyStyle();
  startTimers();
  sweepNow();
  logLine(QStringLiteral("translation activated; catalog=%1 entries; styled widgets=%2")
              .arg(catalog_.size())
              .arg(styled_widgets_.size()));
  return true;
}

void UiTranslator::shutdown()
{
  if (shutting_down_)
    return;
  shutting_down_ = true;
  if (QCoreApplication::instance())
  {
    if (active_)
    {
      active_ = false;
      stopTimers();
      applying_ = true;
      const QList<QWidget *> widgets = QApplication::allWidgets();
      for (QWidget *widget : widgets)
      {
        if (widget)
          restoreWidget(widget);
      }
      applying_ = false;
      detachAllStyles();
    }
    else
    {
      stopTimers();
      detachAllStyles();
    }
    flushMissingLog();
    if (proxy_style_)
    {
      delete proxy_style_;
      proxy_style_ = nullptr;
    }
    if (debounce_timer_)
    {
      delete debounce_timer_;
      debounce_timer_ = nullptr;
    }
    if (sweep_timer_)
    {
      delete sweep_timer_;
      sweep_timer_ = nullptr;
    }
  }
  styled_widgets_.clear();
  active_ = false;
  initialized_ = false;
}

bool UiTranslator::eventFilter(QObject *watched, QEvent *event)
{
  if (!active_ || sweeping_ || applying_ || shutting_down_ || !event)
    return QObject::eventFilter(watched, event);

  switch (event->type())
  {
    case QEvent::Show:
    {
      if (auto *widget = qobject_cast<QWidget *>(watched))
      {
        processTreeNow(widget);
        if (debug_log_path_.size() && !logged_main_show_ && widget->isWindow()
            && widget->findChild<QMenuBar *>() != nullptr)
        {
          logged_main_show_ = true;
          logLine(QStringLiteral("first main-window Show translated synchronously: "
                                 "active=%1, styled_widgets=%2")
                      .arg(active_ ? 1 : 0)
                      .arg(styled_widgets_.size()));
        }
      }
      scheduleSweep(20);
      break;
    }
    case QEvent::Polish:
    {
      if (auto *widget = qobject_cast<QWidget *>(watched))
      {
        const bool previous_applying = applying_;
        applying_ = true;
        processWidget(widget);
        const QList<QWidget *> children = widget->findChildren<QWidget *>();
        for (QWidget *child : children)
        {
          if (child)
            processWidget(child);
        }
        applying_ = previous_applying;
      }
      break;
    }
    case QEvent::WindowTitleChange:
    case QEvent::ToolTipChange:
    case QEvent::ActionAdded:
    case QEvent::ActionChanged:
    case QEvent::LanguageChange:
    {
      const bool previous_applying = applying_;
      applying_ = true;
      if (auto *widget = qobject_cast<QWidget *>(watched))
        processWidget(widget);
      else if (auto *action = qobject_cast<QAction *>(watched))
        processAction(action);
      applying_ = previous_applying;
      scheduleSweep(25);
      break;
    }
    case QEvent::ChildAdded:
    case QEvent::ChildPolished:
      scheduleSweep(0);
      break;
    case QEvent::DynamicPropertyChange:
    case QEvent::LayoutRequest:
      break;
    case QEvent::Paint:
    {
      if (debug_log_path_.size() && !logged_main_paint_)
      {
        if (auto *widget = qobject_cast<QWidget *>(watched);
            widget && widget->isWindow())
        {
          if (QMenuBar *bar = widget->findChild<QMenuBar *>())
          {
            logged_main_paint_ = true;
            QString sample;
            const QList<QAction *> actions = bar->actions();
            if (!actions.isEmpty())
            {
              bool changed = false;
              sample = catalog_.translateStyleText(actions.front()->text(), &changed);
            }
            logLine(QStringLiteral("first main-window paint: active=%1, "
                                   "styled_widgets=%2, menubar_styled=%3, first_menu=%4")
                        .arg(active_ ? 1 : 0)
                        .arg(styled_widgets_.size())
                        .arg(bar->property("_idazhcn_styled").toBool() ? 1 : 0)
                        .arg(sample));
          }
        }
      }
      break;
    }
    default:
      break;
  }
  return QObject::eventFilter(watched, event);
}

bool UiTranslator::isCandidateMissingText(const QString &raw) const
{
  const QString text = raw.trimmed();
  if (text.size() < 2 || text.size() > 140)
    return false;
  if (containsCjk(text) || !has_ascii_letter(text))
    return false;
  if (text.contains(QLatin1String("://")) || text.contains(QLatin1Char('\\')))
    return false;
  if ((text.size() > 1 && text[1] == QLatin1Char(':'))
      || text.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
    return false;
  if (text.contains(QLatin1Char('\t')) || text.contains(QLatin1Char('\n')))
    return false;
  static const QStringList skip_prefixes = {
      QStringLiteral("DebuggerSelected"), QStringLiteral("DebuggerUnselected"),
      QStringLiteral("DebuggerRunToAndAttach"), QStringLiteral("Debugger"),
      QStringLiteral("Autohide"), QStringLiteral("AUTOHIDE")};
  for (const QString &prefix : skip_prefixes)
  {
    if (text.startsWith(prefix) && !text.contains(QLatin1Char(' ')))
      return false;
  }
  int punctuation = 0;
  for (const QChar ch : text)
  {
    if (!ch.isLetterOrNumber() && !ch.isSpace() && ch != QLatin1Char('_')
        && ch != QLatin1Char('-') && ch != QLatin1Char('/') && ch != QLatin1Char('.')
        && ch != QLatin1Char(':'))
      ++punctuation;
  }
  if (punctuation > text.size() / 2)
    return false;
  return true;
}

void UiTranslator::noteMissingText(const QString &raw, const QString &where) const
{
  if (debug_log_path_.isEmpty() || !active_)
    return;
  const QString candidate = raw.trimmed();
  if (!isCandidateMissingText(candidate) || missing_seen_.contains(candidate))
    return;
  missing_seen_.insert(candidate);
  if (missing_seen_.size() > 6000)
    return;
  missing_pending_.append(where + QLatin1Char('\t') + candidate);
}

void UiTranslator::flushMissingLog()
{
  if (debug_log_path_.isEmpty() || missing_pending_.isEmpty())
    return;
  const QString path = debug_log_path_ + QStringLiteral(".missing.tsv");
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    return;
  for (const QString &line : missing_pending_)
  {
    file.write(line.toUtf8());
    file.write("\n");
  }
  missing_pending_.clear();
}

QString UiTranslator::diagnosticClassPath(QObject *object) const
{
  QStringList names;
  const QMetaObject *meta = object ? object->metaObject() : nullptr;
  int depth = 0;
  while (meta && depth < 5)
  {
    names.append(QString::fromLatin1(meta->className()));
    meta = meta->superClass();
    ++depth;
  }
  return names.join(QLatin1Char('>'));
}

QString UiTranslator::writeDiagnostics(const QString &path, const QString &language_code) const
{
  if (!QApplication::instance())
    return QStringLiteral("QApplication is not available");
  QFile file(path);
  QDir().mkpath(QFileInfo(path).absolutePath());
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    return QStringLiteral("Cannot write diagnostics to %1: %2").arg(path, file.errorString());

  auto emit_line = [&file](const QString &line)
  {
    file.write(line.toUtf8());
    file.write("\n");
  };

  emit_line(QStringLiteral("# ida-i18n diagnostics"));
  emit_line(QStringLiteral("language=%1").arg(language_code));
  emit_line(QStringLiteral("active=%1").arg(active_ ? 1 : 0));
  emit_line(QStringLiteral("catalog_entries=%1").arg(catalog_.size()));
  emit_line(QStringLiteral("application_style=%1").arg(appStyleName()));
  emit_line(QStringLiteral("proxy_base_style=%1").arg(proxyBaseStyleName()));
  emit_line(QStringLiteral("styled_widgets=%1").arg(styled_widgets_.size()));

  QSet<QString> seen_menu;
  const QList<QWidget *> widgets = QApplication::allWidgets();
  for (QWidget *widget : widgets)
  {
    if (!widget)
      continue;
    const QString class_path = diagnosticClassPath(widget);
    if (auto *menu = qobject_cast<QMenu *>(widget))
    {
      const QList<QAction *> actions = menu->actions();
      for (QAction *action : actions)
      {
        if (!action || action->isSeparator())
          continue;
        const QString text = action->text();
        const QString key = class_path + QLatin1Char('\t') + text;
        if (seen_menu.contains(key) || text.isEmpty())
          continue;
        seen_menu.insert(key);
        bool changed = false;
        const QString display = active_ ? catalog_.translateStyleText(text, &changed) : text;
        emit_line(QStringLiteral("menu\t%1\t%2\t%3\t%4")
                      .arg(class_path, text, display, changed ? QStringLiteral("1")
                                                              : QStringLiteral("0")));
      }
    }
    else if (auto *bar = qobject_cast<QMenuBar *>(widget))
    {
      const QList<QAction *> actions = bar->actions();
      for (QAction *action : actions)
      {
        if (!action || action->isSeparator())
          continue;
        const QString text = action->text();
        bool changed = false;
        const QString display = active_ ? catalog_.translateStyleText(text, &changed) : text;
        emit_line(QStringLiteral("menubar\t%1\t%2\t%3\t%4")
                      .arg(class_path, text, display, changed ? QStringLiteral("1")
                                                              : QStringLiteral("0")));
      }
    }

    auto emit_property = [&](const QString &property, const QString &current,
                             bool preview_translation)
    {
      if (current.isEmpty())
        return;
      const QString orig_name = origPropertyName(property);
      const QString applied_name = appliedPropertyName(property);
      const QVariant orig = widget->property(orig_name.toLatin1().constData());
      const QVariant applied = widget->property(applied_name.toLatin1().constData());
      const QString source = orig.isValid() ? orig.toString() : current;
      bool translated = applied.isValid();
      QString display = current;
      if (!translated && preview_translation)
      {
        bool changed = false;
        display = active_ ? catalog_.translate(source, TextContext::Plain, &changed) : source;
        translated = changed;
      }
      emit_line(QStringLiteral("widget\t%1\t%2\t%3\t%4\t%5")
                    .arg(class_path, property, source, display,
                         translated ? QStringLiteral("1") : QStringLiteral("0")));
    };

    if (auto *button = qobject_cast<QAbstractButton *>(widget))
      emit_property(QStringLiteral("text"), button->text(), true);
    else if (auto *label = qobject_cast<QLabel *>(widget))
      emit_property(QStringLiteral("text"), label->text(), true);
    else if (auto *group = qobject_cast<QGroupBox *>(widget))
      emit_property(QStringLiteral("title"), group->title(), true);
    if (auto *combo = qobject_cast<QComboBox *>(widget))
    {
      const bool keep_text = combo->property(kKeepTextProperty).toBool();
      const int count = std::min(combo->count(), 100);
      for (int i = 0; i < count; ++i)
      {
        const QString source = combo->itemText(i);
        if (source.isEmpty())
          continue;
        bool changed = false;
        const QString display =
            (active_ && !keep_text) ? catalog_.translate(source, TextContext::Plain, &changed)
                                    : source;
        emit_line(QStringLiteral("combo\t%1\t%2\t%3\t%4\t%5")
                      .arg(class_path)
                      .arg(i)
                      .arg(source, display,
                           changed ? QStringLiteral("1") : QStringLiteral("0")));
      }
    }
    emit_property(QStringLiteral("tooltip"), widget->toolTip(), false);
    if (widget->isWindow())
      emit_property(QStringLiteral("windowtitle"), widget->windowTitle(), false);
  }
  return {};
}
