#include "languages.h"

const QVector<LanguageInfo> &supportedLanguages()
{
  static const QVector<LanguageInfo> languages = {
      {"zh_CN", "简体中文", true},
      {"zh_TW", "繁體中文", true},
      {"en", "English", false},
      {"ja", "日本語", true},
      {"ko", "한국어", true},
      {"de", "Deutsch", true},
      {"fr", "Français", true},
      {"es", "Español", true},
      {"it", "Italiano", true},
      {"pt", "Português", true},
      {"ru", "Русский", true},
  };
  return languages;
}

const LanguageInfo *findLanguage(const QString &code)
{
  for (const LanguageInfo &language : supportedLanguages())
  {
    if (code == QLatin1String(language.code))
      return &language;
  }
  return nullptr;
}

bool isSupportedLanguage(const QString &code)
{
  return findLanguage(code) != nullptr;
}

QString normalizedLanguageCode(const QString &code)
{
  return isSupportedLanguage(code) ? code : QStringLiteral("zh_CN");
}
