#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QTimer>

#include <ida.hpp>
#include <idp.hpp>
#include <loader.hpp>
#include <kernwin.hpp>
#include <diskio.hpp>

#include "languages.h"
#include "interface_translator.h"

#include <memory>
#include <utility>
#include <vector>

class plugin_ctx_t;

namespace
{
constexpr const char *kLanguageMenuName = "idai18n:language_menu";
constexpr const char *kLanguageMenuLabel = "Language";
constexpr const char *kLanguageMenuParent = "Options/";
constexpr const char *kLanguageMenuPath = "Options/Language/";
constexpr const char *kDiagnosticsActionId = "idai18n:diagnostics";
constexpr const char *kLanguageChinese = "zh_CN";

struct LanguageActionHandler final : public action_handler_t
{
  LanguageActionHandler(plugin_ctx_t &ctx, QByteArray action_id, QString language_code)
      : ctx_(ctx), action_id_(std::move(action_id)), language_code_(std::move(language_code))
  {
  }

  int idaapi activate(action_activation_ctx_t *) override;
  action_state_t idaapi update(action_update_ctx_t *) override
  {
    return AST_ENABLE_ALWAYS;
  }

  const QByteArray &actionId() const { return action_id_; }
  const QString &languageCode() const { return language_code_; }

  plugin_ctx_t &ctx_;
  QByteArray action_id_;
  QString language_code_;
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

QString load_language_setting()
{
  const QString path = config_file_path();
  QSettings settings(path, QSettings::IniFormat);
  settings.beginGroup(QStringLiteral("ui"));
  const QString language = settings.value(QStringLiteral("language")).toString().trimmed();
  settings.endGroup();
  if (isSupportedLanguage(language))
    return language;
  return QString::fromLatin1(kLanguageChinese);
}

bool save_language_setting(const QString &language, QString *error)
{
  if (!isSupportedLanguage(language))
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
      : diagnostics_handler_(*this), translator_(std::make_unique<InterfaceTranslator>())
  {
    hooked_ = this->hook_event_listener(HT_UI, this, HKCB_GLOBAL);
    const QString initial_language = load_language_setting();
    QString init_error;
    initialized_ = translator_->initialize(&init_error, initial_language);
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
                             || !language_actions_registered_)
                           bootstrap(QStringLiteral("retry timer"));
                         if (initialized_ && menu_attached_ && language_actions_registered_
                             && (!debug_enabled_ || diagnostics_registered_))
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

  virtual ssize_t idaapi on_event(ssize_t code, va_list) override
  {
    if (shutting_down_)
      return 0;
    if (code == ui_ready_to_run || code == ui_database_inited)
    {
      bootstrap(code == ui_ready_to_run ? QStringLiteral("ui_ready_to_run")
                                        : QStringLiteral("ui_database_inited"));
    }
    return 0;
  }

  bool apply_language(const QString &language, QString *error);
  void dump_diagnostics();

private:
  void bootstrap(const QString &reason);
  void ensure_registered();
  void ensure_menu_attached();
  void ensure_language_actions();
  void clear_language_actions();
  void update_language_checks();
  void shutdown();

  DiagnosticsHandler diagnostics_handler_;
  std::unique_ptr<InterfaceTranslator> translator_;
  std::vector<std::unique_ptr<LanguageActionHandler>> language_handlers_;
  QString language_;
  bool hooked_ = false;
  bool initialized_ = false;
  bool language_actions_registered_ = false;
  bool diagnostics_registered_ = false;
  bool menu_attached_ = false;
  bool language_loaded_ = false;
  bool shutting_down_ = false;
  bool debug_enabled_ = false;
};

int idaapi LanguageActionHandler::activate(action_activation_ctx_t *)
{
  QString error;
  if (ctx_.apply_language(language_code_, &error))
    return 1;
  msg("[ida-i18n] %s\n", error.toUtf8().constData());
  return 0;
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
    const QString initial_language =
        language_.isEmpty() ? load_language_setting() : language_;
    if (!translator_->initialize(&error, initial_language))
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
  ensure_language_actions();

  if (!language_loaded_)
  {
    language_ = load_language_setting();
    language_loaded_ = true;
    if (!translator_->setLanguage(language_))
    {
      translator_->logMessage(QStringLiteral("failed to apply initial language %1").arg(language_));
    }
    update_language_checks();
    translator_->logMessage(QStringLiteral("initial language: %1 (active=%2)")
                                .arg(language_)
                                .arg(translator_->isActive() ? 1 : 0));
  }
  else
  {
    update_language_checks();
    if (translator_->isActive())
      translator_->refreshNow();
  }
}

void plugin_ctx_t::ensure_registered()
{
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
  if (menu_attached_)
    return;
  menu_attached_ = create_menu(kLanguageMenuName, kLanguageMenuLabel, kLanguageMenuParent);
  translator_->logMessage(QStringLiteral("create language submenu: %1")
                              .arg(menu_attached_ ? QStringLiteral("ok")
                                                  : QStringLiteral("failed")));
}

void plugin_ctx_t::ensure_language_actions()
{
  if (language_actions_registered_ || !menu_attached_)
    return;
  bool all_registered = true;
  language_handlers_.reserve(static_cast<std::size_t>(supportedLanguages().size()));
  for (const LanguageInfo &language : supportedLanguages())
  {
    const QByteArray action_id = QByteArray("idai18n:lang_") + language.code;
    auto handler = std::make_unique<LanguageActionHandler>(
        *this, action_id, QString::fromLatin1(language.code));
    action_desc_t desc = ACTION_DESC_LITERAL_OWNER(
        handler->actionId().constData(), language.native_name, handler.get(), this, nullptr,
        "Select the IDA interface language", -1,
        ADF_OT_PLUGMOD | ADF_GLOBAL | ADF_NO_UNDO | ADF_CHECKABLE | ADF_NO_HIGHLIGHT);
    if (!register_action(desc))
    {
      translator_->logMessage(QStringLiteral("register language action failed: %1")
                                  .arg(QString::fromLatin1(handler->actionId())));
      all_registered = false;
      continue;
    }
    bool attached = attach_action_to_menu(kLanguageMenuPath, handler->actionId().constData(),
                                          SETMENU_APP);
    if (!attached)
    {
      attached = attach_action_to_menu("Options/Language", handler->actionId().constData(),
                                       SETMENU_APP);
    }
    if (!attached)
    {
      translator_->logMessage(QStringLiteral("attach language action failed: %1")
                                  .arg(QString::fromLatin1(handler->actionId())));
      unregister_action(handler->actionId().constData());
      all_registered = false;
      continue;
    }
    language_handlers_.push_back(std::move(handler));
  }
  language_actions_registered_ = all_registered
                                 && language_handlers_.size()
                                        == static_cast<std::size_t>(supportedLanguages().size());
  translator_->logMessage(QStringLiteral("register language actions: %1 (%2/%3)")
                              .arg(language_actions_registered_ ? QStringLiteral("ok")
                                                                : QStringLiteral("failed"))
                              .arg(language_handlers_.size())
                              .arg(supportedLanguages().size()));
  if (!language_actions_registered_)
    clear_language_actions();
}

void plugin_ctx_t::clear_language_actions()
{
  for (const auto &handler : language_handlers_)
  {
    const char *id = handler->actionId().constData();
    detach_action_from_menu(kLanguageMenuPath, id);
    detach_action_from_menu("Options/Language", id);
    unregister_action(id);
  }
  language_handlers_.clear();
  language_actions_registered_ = false;
}

void plugin_ctx_t::update_language_checks()
{
  for (const auto &handler : language_handlers_)
  {
    update_action_checked(handler->actionId().constData(),
                          handler->languageCode() == language_);
  }
}

bool plugin_ctx_t::apply_language(const QString &language, QString *error)
{
  if (!isSupportedLanguage(language))
  {
    if (error)
      *error = QStringLiteral("Unsupported language code: %1").arg(language);
    return false;
  }
  if (language == language_)
  {
    update_language_checks();
    translator_->refreshNow();
    return true;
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

  const bool ok = translator_->setLanguage(language);
  if (!ok)
  {
    QString ignored;
    save_language_setting(previous, &ignored);
    translator_->setLanguage(previous);
    if (error)
      *error = QStringLiteral("Failed to activate interface language %1").arg(language);
    return false;
  }
  language_ = language;
  update_language_checks();
  ensure_menu_attached();
  translator_->refreshNow();
  translator_->logMessage(QStringLiteral("language changed to %1").arg(language_));
  return true;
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
  clear_language_actions();
  if (menu_attached_)
  {
    delete_menu(kLanguageMenuName);
    menu_attached_ = false;
  }
  if (diagnostics_registered_)
    unregister_action(kDiagnosticsActionId);
  diagnostics_registered_ = false;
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
  initialized_ = false;
}

static plugmod_t *idaapi init()
{
  if (!is_idaq())
    return nullptr;
  return new plugin_ctx_t();
}

static const char comment[] = "Multilingual interface switching for IDA Pro";
static const char help[] =
    "ida-i18n\n"
    "\n"
    "Translates the IDA Pro interface at runtime and lets you switch languages\n"
    "from Options -> Language in the IDA menu bar.\n"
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
