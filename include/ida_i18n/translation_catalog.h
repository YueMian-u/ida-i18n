#pragma once

#include <QByteArray>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QVector>

#include <functional>
#include <optional>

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

class TranslationCatalog
{
public:
  TranslationCatalog();
  ~TranslationCatalog();

  TranslationCatalog(const TranslationCatalog &) = delete;
  TranslationCatalog &operator=(const TranslationCatalog &) = delete;

  bool loadEmbedded(QString *error = nullptr);
  bool loadFromUtf8(const QByteArray &utf8, QString *error = nullptr);
  bool loadFromFile(const QString &path, QString *error = nullptr);

  int size() const { return entries_.size(); }
  QStringList warnings() const { return warnings_; }
  QStringList duplicateKeys() const { return duplicate_keys_; }

  QString translate(const QString &raw, TextContext context = TextContext::Plain,
                    bool *changed = nullptr) const;
  QString translateRichText(const QString &raw, TextContext context = TextContext::Display,
                            bool *changed = nullptr) const;
  QString translateStyleText(const QString &raw, bool *changed = nullptr) const;
  bool hasEntryFor(const QString &raw) const;

  static NormalizedText normalize(const QString &raw);
  static QString normalizeKey(const QString &raw);
  static QStringList placeholderTokens(const QString &text);

private:
  struct DynamicRule
  {
    QString pattern;
    std::function<QString(const QRegularExpressionMatch &)> format;
  };

  bool addEntry(const QString &source, const QString &translation, int line_number);
  QString lookupNormalized(const QString &key, bool *found = nullptr) const;
  QString applyDynamicRules(const QString &text, bool *matched = nullptr) const;
  QString translateSingleLine(const QString &raw, TextContext context, bool *changed) const;
  void buildDynamicRules();

  QHash<QString, QString> entries_;
  QHash<QString, QString> folded_entries_;
  QSet<QString> ambiguous_folded_;
  QVector<DynamicRule> dynamic_rules_;
  QVector<QRegularExpression> compiled_rules_;
  QStringList warnings_;
  QStringList duplicate_keys_;
};

