#pragma once

#include <QString>
#include <QVector>

struct LanguageInfo
{
  const char *code;
  const char *native_name;
  bool translatable;
};

[[nodiscard]] const QVector<LanguageInfo> &supportedLanguages();
[[nodiscard]] const LanguageInfo *findLanguage(const QString &code);
[[nodiscard]] bool isSupportedLanguage(const QString &code);
[[nodiscard]] QString normalizedLanguageCode(const QString &code);
