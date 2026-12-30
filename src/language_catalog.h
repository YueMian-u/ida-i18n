#pragma once

#include <QByteArray>
#include <QChar>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

enum class TextContext
{
  Plain,
  Display,
  Tooltip,
  WindowTitle,
};

struct NormalizedText
{
  QString leading;
  QString body;
  QString ellipsis;
  QString colon;
  QString trailing;
  QChar mnemonic;
  bool had_mnemonic = false;
  bool had_colon = false;
};

class LanguageCatalog
{
public:
  LanguageCatalog();
  ~LanguageCatalog();

  LanguageCatalog(const LanguageCatalog &) = delete;
  LanguageCatalog &operator=(const LanguageCatalog &) = delete;

  bool loadEmbedded(const QString &language_code, QString *error = nullptr);

  int size() const { return entries_.size(); }
  int ruleCount() const { return rule_templates_.size(); }
  QString languageCode() const { return language_code_; }
  const QStringList &warnings() const { return warnings_; }

  QString translate(const QString &raw, TextContext context = TextContext::Plain,
                    bool *changed = nullptr) const;
  QString translateStyleText(const QString &raw, bool *changed = nullptr) const;

  static NormalizedText normalize(const QString &raw);

private:
  struct DynamicRule
  {
    QString id;
    std::function<QStringList(const QRegularExpressionMatch &)> arguments;
  };

  bool loadFromCsv(const QString &language_code, const QByteArray &csv,
                   QString *error = nullptr);
  void reset();
  bool addEntry(const QString &source, const QString &translation, int line_number);
  bool addRuleTemplate(const QString &rule_id, const QString &translation, int line_number);
  QString lookupNormalized(const QString &key, bool *found = nullptr) const;
  QString applyDynamicRules(const QString &text, bool *matched = nullptr) const;
  QString formatRule(const QString &rule_id, const QStringList &arguments) const;
  QString translateSingleLine(const QString &raw, TextContext context, bool *changed) const;
  QString translateRichText(const QString &raw, TextContext context, bool *changed) const;
  QString colonText() const;
  void buildDynamicRules();

  QHash<QString, QString> entries_;
  QHash<QString, QString> folded_entries_;
  QSet<QString> ambiguous_folded_;
  QHash<QString, QString> rule_templates_;
  QVector<DynamicRule> dynamic_rules_;
  QVector<QRegularExpression> compiled_rules_;
  QString language_code_;
  QStringList warnings_;
};

