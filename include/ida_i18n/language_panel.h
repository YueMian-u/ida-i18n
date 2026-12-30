#pragma once

#include <QButtonGroup>
#include <QLabel>
#include <QRadioButton>
#include <QString>
#include <QWidget>

#include <functional>

class LanguagePanel final : public QWidget
{
public:
  using ApplyCallback = std::function<bool(const QString &language_code, QString *error)>;

  LanguagePanel(const QString &current_language, ApplyCallback apply_callback,
                QWidget *parent = nullptr);

  QString selectedLanguage() const;
  void setCurrentLanguage(const QString &language_code);

private:
  void chooseLanguage(const QString &language_code);
  void setError(const QString &error);

  ApplyCallback apply_callback_;
  QString current_language_;
  QButtonGroup *option_group_ = nullptr;
  QRadioButton *chinese_option_ = nullptr;
  QRadioButton *english_option_ = nullptr;
  QLabel *status_label_ = nullptr;
};

