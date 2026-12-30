#pragma once

#include "language_catalog.h"

#include <QAction>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QProxyStyle>
#include <QSet>
#include <QStyle>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

#include <functional>

class InterfaceTranslator : public QObject
{
public:
  explicit InterfaceTranslator(QObject *parent = nullptr);
  ~InterfaceTranslator() override;

  bool initialize(QString *error = nullptr,
                  const QString &language_code = QStringLiteral("zh_CN"));
  bool setLanguage(const QString &language_code);
  bool isActive() const { return active_; }
  void refreshNow();
  void shutdown();

  QString appStyleName() const;
  QString proxyBaseStyleName() const;
  QString writeDiagnostics(const QString &path, const QString &language_code) const;
  void logMessage(const QString &message) const;

private:
  friend class TranslationProxyStyle;

  struct StyleRecord
  {
    bool had_explicit_style = false;
    QPointer<QStyle> original_style;
  };

  bool eventFilter(QObject *watched, QEvent *event) override;

  bool setActive(bool active);
  void scheduleSweep(int delay_ms);
  void sweepNow();
  void processTreeNow(QWidget *root);
  void startTimers();
  void stopTimers();
  void createProxyStyle();
  void ensureStyled(QWidget *widget);
  void detachAllStyles();

  void processWidget(QWidget *widget);
  void restoreWidget(QWidget *widget);
  void processActions(QWidget *widget);
  void processAction(QAction *action);
  void restoreAction(QAction *action);

  void processTrackedText(QObject *object, const QString &id, const QString &current,
                          const std::function<void(const QString &)> &setter,
                          TextContext context);
  void restoreTrackedText(QObject *object, const QString &id, const QString &current,
                          const std::function<void(const QString &)> &setter);
  QString styleTranslate(const QString &raw, bool *changed = nullptr) const;
  void noteMissingText(const QString &raw, const QString &where) const;

  void openDebugLog();
  void logLine(const QString &message) const;
  void flushMissingLog();
  bool isCandidateMissingText(const QString &raw) const;
  QString diagnosticClassPath(QObject *object) const;

  static QString origPropertyName(const QString &id);
  static QString appliedPropertyName(const QString &id);
  static bool containsCjk(const QString &text);

  LanguageCatalog catalog_;
  bool initialized_ = false;
  bool active_ = false;
  bool sweeping_ = false;
  bool applying_ = false;
  bool shutting_down_ = false;
  bool logged_main_show_ = false;
  bool logged_main_paint_ = false;

  QProxyStyle *proxy_style_ = nullptr;
  QTimer *debounce_timer_ = nullptr;
  QTimer *sweep_timer_ = nullptr;
  QHash<QWidget *, StyleRecord> styled_widgets_;

  QString debug_log_path_;
  mutable QSet<QString> missing_seen_;
  mutable QStringList missing_pending_;
};

