#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <ida.hpp>
#include <idp.hpp>
#include <loader.hpp>
#include <kernwin.hpp>
#include <diskio.hpp>

#include <ida_i18n/language_panel.h>
#include <ida_i18n/ui_translator.h>

#include <memory>

class plugin_ctx_t;

namespace
{
constexpr const char *kLanguageActionId = "idai18n:language";
constexpr const char *kDiagnosticsActionId = "idai18n:diagnostics";
constexpr const char *kLanguageChinese = "zh_CN";
constexpr const char *kLanguageEnglish = "en";
constexpr const char *kPanelWidgetTitle = "ida-i18n";

struct OpenLanguagePanelHandler final : public action_handler_t
{
  explicit OpenLanguagePanelHandler(plugin_ctx_t &ctx) : ctx_(ctx) {}
  int idaapi activate(action_activation_ctx_t *) override;
  action_state_t idaapi update(action_update_ctx_t *) override
  {
    return AST_ENABLE_ALWAYS;
  }
  plugin_ctx_t &ctx_;
};

struct DiagnosticsHandler final : public action_handler_t
{
  explicit DiagnosticsHandler(plugin_ctx_t &ctx) : ctx_(ctx) {}
  int idaapi activate(action_activation_ctx_t *) override;
  action_state_t idaapi update(action_update_ctx_t *) override
  {
    return AST_ENABLE_ALWAYS;
  }
  plugin_ctx_t &ctx_;
};

QString config_file_path()
{
  const QByteArray override_path = QT::qgetenv("IDAI18N_CONFIG");
  if (!override_path.isEmpty())
    return QString::fromLocal8Bit(override_path);
  const char *user_dir = get_user_idadir();
  if (!user_dir || !*user_dir)
    return QDir::home().filePath(QStringLiteral(".ida_i18n.ini"));
  return QDir(QString::fromUtf8(user_dir)).filePath(QStringLiteral("ida_i18n.ini"));
}

bool is_valid_language(const QString &language)
{
  return language == QLatin1String(kLanguageChinese)
         || language == QLatin1String(kLanguageEnglish);
}

QString load_language_setting()
{
  const QString path = config_file_path();
  QSettings settings(path, QSettings::IniFormat);
  settings.beginGroup(QStringLiteral("ui"));
  const QString language = settings.value(QStringLiteral("language")).toString().trimmed();
  settings.endGroup();
  if (is_valid_language(language))
    return language;
  return QString::fromLatin1(kLanguageChinese);
}

bool save_language_setting(const QString &language, QString *error)
{
  if (!is_valid_language(language))
  {
    if (error)
      *error = QStringLiteral("Unsupported language code: %1").arg(language);
    return false;
  }
  const QString path = config_file_path();
  const QFileInfo info(path);
  if (!QDir().mkpath(info.absolutePath()))
  {
    if (error)
      *error = QStringLiteral("Cannot create configuration directory: %1")
                   .arg(info.absolutePath());
    return false;
  }
  QSettings settings(path, QSettings::IniFormat);
  settings.beginGroup(QStringLiteral("ui"));
  settings.setValue(QStringLiteral("language"), language);
  settings.endGroup();
  settings.sync();
  if (settings.status() != QSettings::NoError)
  {
    if (error)
      *error = QStringLiteral("Cannot write configuration file: %1").arg(path);
    return false;
  }
  return true;
}
}

class plugin_ctx_t final : public plugmod_t, public event_listener_t
{
public:
  plugin_ctx_t()
      : language_handler_(*this), diagnostics_handler_(*this),
        translator_(std::make_unique<UiTranslator>())
  {
    hooked_ = this->hook_event_listener(HT_UI, this, HKCB_GLOBAL);
    QString init_error;
    initialized_ = translator_->initialize(&init_error);
    debug_enabled_ = !QT::qEnvironmentVariableIsEmpty("IDAI18N_DEBUG");
    translator_->logMessage(QStringLiteral("plugin context constructed; UI listener=%1")
                                .arg(hooked_ ? QStringLiteral("ok") : QStringLiteral("failed")));
    translator_->logMessage(QStringLiteral("catalog initialization: %1 (%2); Qt=%3; app-style=%4")
                                .arg(initialized_ ? QStringLiteral("ok") : QStringLiteral("failed"),
                                     init_error, QString::fromLatin1(qVersion()),
                                     translator_->appStyleName()));
    bootstrap(QStringLiteral("constructor"));
    if (QCoreApplication::instance())
    {
      auto *retry_timer = new QTimer(translator_.get());
      retry_timer->setInterval(300);
      QObject::connect(retry_timer, &QTimer::timeout, translator_.get(), [this, retry_timer]()
                       {
                         if (shutting_down_)
                         {
                           retry_timer->stop();
                           return;
                         }
                         if (!initialized_ || !language_loaded_ || !menu_attached_
                             || !language_action_registered_)
                           bootstrap(QStringLiteral("retry timer"));
                         if (initialized_ && menu_attached_ && language_action_registered_
                             && diagnostics_registered_)
                           retry_timer->stop();
                       });
      retry_timer->start();
    }
  }

  ~plugin_ctx_t() override
  {
    shutdown();
  }

  virtual bool idaapi run(size_t) override { return false; }

  virtual ssize_t idaapi on_event(ssize_t code, va_list va) override
  {
    if (shutting_down_)
      return 0;
    if (code == ui_widget_visible)
    {
      TWidget *widget = va_arg(va, TWidget *);
      if (widget && widget == panel_widget_)
        ensure_panel_content(widget);
      return 0;
    }
    if (code == ui_widget_invisible)
    {
      TWidget *widget = va_arg(va, TWidget *);
      if (widget && widget == panel_widget_)
      {
        panel_widget_ = nullptr;
        panel_ui_ = nullptr;
        panel_populated_ = false;
      }
      return 0;
    }
    if (code == ui_ready_to_run || code == ui_database_inited)
    {
      bootstrap(code == ui_ready_to_run ? QStringLiteral("ui_ready_to_run")
                                        : QStringLiteral("ui_database_inited"));
    }
    return 0;
  }

  void open_language_panel();
  void dump_diagnostics();

private:
  void bootstrap(const QString &reason);
  void ensure_registered();
  void ensure_menu_attached();
  void ensure_panel_content(TWidget *widget);
  bool apply_language(const QString &language, QString *error);
  void shutdown();

  OpenLanguagePanelHandler language_handler_;
  DiagnosticsHandler diagnostics_handler_;
  std::unique_ptr<UiTranslator> translator_;
  QString language_;
  TWidget *panel_widget_ = nullptr;
  QPointer<LanguagePanel> panel_ui_;
  bool panel_populated_ = false;
  bool hooked_ = false;
  bool initialized_ = false;
  bool language_action_registered_ = false;
  bool diagnostics_registered_ = false;
  bool menu_attached_ = false;
  bool language_loaded_ = false;
  bool shutting_down_ = false;
  bool debug_enabled_ = false;
};

int idaapi OpenLanguagePanelHandler::activate(action_activation_ctx_t *)
{
  ctx_.open_language_panel();
  return 1;
}

int idaapi DiagnosticsHandler::activate(action_activation_ctx_t *)
{
  ctx_.dump_diagnostics();
  return 1;
}

void plugin_ctx_t::bootstrap(const QString &reason)
{
  if (shutting_down_)
    return;
  QApplication *app = qobject_cast<QApplication *>(QCoreApplication::instance());
  if (!app)
    return;
  if (!app->style())
  {
    translator_->logMessage(QStringLiteral("bootstrap (%1) deferred: QApplication::style() is null")
                                .arg(reason));
    return;
  }
  if (debug_enabled_ && !QT::qEnvironmentVariableIsEmpty("IDAI18N_UNBATCH"))
  {
    batch = false;
    translator_->logMessage(QStringLiteral("debug mode: cleared IDA batch flag for dialog tests"));
  }

  if (!initialized_)
  {
    QString error;
    if (!translator_->initialize(&error))
    {
      translator_->logMessage(QStringLiteral("catalog initialization failed: %1").arg(error));
      return;
    }
    debug_enabled_ = !QT::qEnvironmentVariableIsEmpty("IDAI18N_DEBUG");
    initialized_ = true;
  }
  if (!language_loaded_)
    translator_->logMessage(QStringLiteral("bootstrap (%1): Qt=%2; style=%3; config=%4")
                                .arg(reason, QString::fromLatin1(qVersion()),
                                     translator_->appStyleName(), config_file_path()));

  ensure_registered();
  ensure_menu_attached();

  if (!language_loaded_)
  {
    language_ = load_language_setting();
    language_loaded_ = true;
    const bool activate = language_ == QLatin1String(kLanguageChinese);
    if (!translator_->setActive(activate))
    {
      translator_->logMessage(QStringLiteral("failed to apply initial language %1").arg(language_));
    }
    translator_->logMessage(QStringLiteral("initial language: %1 (active=%2)")
                                .arg(language_)
                                .arg(translator_->isActive() ? 1 : 0));
  }
  else if (translator_->isActive())
  {
    translator_->refreshNow();
  }
}

void plugin_ctx_t::ensure_registered()
{
  if (!language_action_registered_)
  {
    action_desc_t desc = ACTION_DESC_LITERAL_OWNER(
        kLanguageActionId, "&Language", &language_handler_, this, nullptr,
        "Show the language panel on the right side", -1,
        ADF_OT_PLUGMOD | ADF_GLOBAL | ADF_NO_UNDO);
    language_action_registered_ = register_action(desc);
    translator_->logMessage(QStringLiteral("register language action: %1")
                                .arg(language_action_registered_ ? QStringLiteral("ok")
                                                                 : QStringLiteral("failed")));
  }

  if (debug_enabled_ && !diagnostics_registered_)
  {
    action_desc_t desc = ACTION_DESC_LITERAL_OWNER(
        kDiagnosticsActionId, "IDA i18n Diagnostics", &diagnostics_handler_, this,
        nullptr, "Write IDA graphical interface language diagnostics.", -1,
        ADF_OT_PLUGMOD | ADF_GLOBAL | ADF_NO_UNDO);
    diagnostics_registered_ = register_action(desc);
    translator_->logMessage(QStringLiteral("register diagnostics action: %1")
                                .arg(diagnostics_registered_ ? QStringLiteral("ok")
                                                             : QStringLiteral("failed")));
  }
}

void plugin_ctx_t::ensure_menu_attached()
{
  if (menu_attached_ || !language_action_registered_)
    return;
  QString path;
  if (attach_action_to_menu("Options/General...", kLanguageActionId, SETMENU_APP))
    path = QStringLiteral("Options/General...");
  else if (attach_action_to_menu("Options/", kLanguageActionId, SETMENU_APP | SETMENU_ENSURE_SEP))
    path = QStringLiteral("Options/");
  else if (attach_action_to_menu("Options", kLanguageActionId, SETMENU_APP))
    path = QStringLiteral("Options");
  if (!path.isEmpty())
  {
    menu_attached_ = true;
    translator_->logMessage(QStringLiteral("attached language action after %1").arg(path));
  }
}

void plugin_ctx_t::ensure_panel_content(TWidget *widget)
{
  if (!widget || panel_populated_)
  {
    if (panel_ui_)
      panel_ui_->setCurrentLanguage(language_);
    return;
  }
  auto *container = reinterpret_cast<QWidget *>(widget);
  if (!container)
    return;
  auto *panel = new LanguagePanel(
      language_, [this](const QString &code, QString *error)
      { return apply_language(code, error); },
      container);
  auto *layout = new QVBoxLayout(container);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addWidget(panel);
  panel_ui_ = panel;
  panel_populated_ = true;
  translator_->logMessage(QStringLiteral("language panel content created"));
  if (translator_->isActive())
    translator_->refreshNow();
}

bool plugin_ctx_t::apply_language(const QString &language, QString *error)
{
  if (!is_valid_language(language))
  {
    if (error)
      *error = QStringLiteral("Unsupported language code: %1").arg(language);
    return false;
  }
  const QString previous = language_;
  QString save_error;
  if (!save_language_setting(language, &save_error))
  {
    if (error)
      *error = save_error;
    translator_->logMessage(QStringLiteral("save language failed: %1").arg(save_error));
    return false;
  }

  const bool ok = translator_->setActive(language == QLatin1String(kLanguageChinese));
  if (!ok)
  {
    QString ignored;
    save_language_setting(previous, &ignored);
    if (error)
      *error = QStringLiteral("Failed to activate interface language %1").arg(language);
    return false;
  }
  language_ = language;
  if (panel_ui_)
    panel_ui_->setCurrentLanguage(language_);
  ensure_menu_attached();
  translator_->refreshNow();
  translator_->logMessage(QStringLiteral("language changed to %1").arg(language_));
  return true;
}

void plugin_ctx_t::open_language_panel()
{
  bootstrap(QStringLiteral("open language panel"));
  if (!initialized_ || !language_loaded_)
    return;

  TWidget *tw = find_widget(kPanelWidgetTitle);
  if (tw)
  {
    panel_widget_ = tw;
    ensure_panel_content(tw);
    activate_widget(tw, true);
    translator_->refreshNow();
    return;
  }

  panel_widget_ = create_empty_widget(kPanelWidgetTitle);
  if (!panel_widget_)
  {
    translator_->logMessage(QStringLiteral("create_empty_widget failed"));
    return;
  }
  const char *dest = find_widget("IDA View-A") ? "IDA View-A" : nullptr;
  display_widget(panel_widget_,
                 WOPN_DP_RIGHT | WOPN_DP_SZHINT | WOPN_PERSIST | WOPN_NOT_CLOSED_BY_ESC,
                 dest);
  if (panel_widget_ && !panel_populated_)
    ensure_panel_content(panel_widget_);
  if (panel_widget_)
    activate_widget(panel_widget_, true);
  translator_->refreshNow();
  translator_->logMessage(QStringLiteral("language panel displayed on the right"));
}

void plugin_ctx_t::dump_diagnostics()
{
  if (!initialized_)
    bootstrap(QStringLiteral("diagnostics"));
  QString path = QString::fromLocal8Bit(QT::qgetenv("IDAI18N_DUMP")).trimmed();
  if (path.isEmpty())
  {
    const QString debug_path = QString::fromLocal8Bit(QT::qgetenv("IDAI18N_DEBUG")).trimmed();
    if (!debug_path.isEmpty())
      path = debug_path + QStringLiteral(".dump.tsv");
  }
  if (path.isEmpty())
  {
    info("[ida-i18n] set IDAI18N_DUMP to write diagnostics\n");
    return;
  }
  const QString error = translator_->writeDiagnostics(path, language_);
  if (error.isEmpty())
    translator_->logMessage(QStringLiteral("diagnostics written: %1").arg(path));
  else
    translator_->logMessage(QStringLiteral("diagnostics failed: %1").arg(error));
}

void plugin_ctx_t::shutdown()
{
  if (shutting_down_)
    return;
  shutting_down_ = true;
  if (menu_attached_)
  {
    detach_action_from_menu("Options/", kLanguageActionId);
    detach_action_from_menu("Options", kLanguageActionId);
    detach_action_from_menu("Options/General...", kLanguageActionId);
  }
  if (language_action_registered_)
    unregister_action(kLanguageActionId);
  if (diagnostics_registered_)
    unregister_action(kDiagnosticsActionId);
  language_action_registered_ = false;
  diagnostics_registered_ = false;
  menu_attached_ = false;
  if (hooked_)
  {
    unhook_event_listener(HT_UI, this);
    hooked_ = false;
  }
  if (translator_)
  {
    if (QCoreApplication::instance())
    {
      translator_->logMessage(QStringLiteral("plugin shutting down"));
      translator_->shutdown();
      delete translator_.release();
    }
    else
    {
      translator_.release();
    }
  }
  panel_widget_ = nullptr;
  panel_ui_ = nullptr;
  panel_populated_ = false;
  initialized_ = false;
}

static plugmod_t *idaapi init()
{
  if (!is_idaq())
    return nullptr;
  return new plugin_ctx_t();
}

static const char comment[] = "Simplified Chinese / English interface switching for IDA Pro";
static const char help[] =
    "ida-i18n\n"
    "\n"
    "Translates the IDA Pro interface into Simplified Chinese at runtime and allows\n"
    "switching between Simplified Chinese and English from the right-side ida-i18n panel.\n"
    "The plugin does not modify any IDA installation files.\n";
static const char wanted_name[] = "ida-i18n";
static const char wanted_hotkey[] = "";

plugin_t PLUGIN =
{
  IDP_INTERFACE_VERSION,
  PLUGIN_FIX | PLUGIN_HIDE | PLUGIN_MULTI,
  init,
  nullptr,
  nullptr,
  comment,
  help,
  wanted_name,
  wanted_hotkey,
};
