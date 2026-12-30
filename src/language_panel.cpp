#include <ida_i18n/language_panel.h>

#include <QButtonGroup>
#include <QColor>
#include <QFrame>
#include <QFont>
#include <QGroupBox>
#include <QLabel>
#include <QPalette>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace
{
constexpr auto kZhCnCode = "zh_CN";
constexpr auto kEnglishCode = "en";
}

LanguagePanel::LanguagePanel(const QString &current_language, ApplyCallback apply_callback,
                             QWidget *parent)
    : QWidget(parent), apply_callback_(std::move(apply_callback)),
      current_language_(current_language)
{
  setObjectName(QStringLiteral("idaI18nPanel"));
  setMinimumWidth(250);
  setMaximumWidth(420);
  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(16, 16, 16, 14);
  root->setSpacing(10);

  auto *title = new QLabel(QStringLiteral("Interface Language"), this);
  title->setObjectName(QStringLiteral("idaI18nPanelTitle"));
  title->setProperty("idazhcn_direct_text", true);
  QFont title_font = title->font();
  title_font.setBold(true);
  title_font.setPointSizeF(title_font.pointSizeF() + 1.5);
  title->setFont(title_font);
  root->addWidget(title);

  auto *description =
      new QLabel(QStringLiteral("Choose the language used by the IDA interface."), this);
  description->setObjectName(QStringLiteral("idaI18nPanelDescription"));
  description->setProperty("idazhcn_direct_text", true);
  description->setWordWrap(true);
  description->setMinimumHeight(description->fontMetrics().lineSpacing() * 2 + 6);
  root->addWidget(description);

  auto *separator = new QFrame(this);
  separator->setFrameShape(QFrame::HLine);
  separator->setFrameShadow(QFrame::Sunken);
  root->addWidget(separator);

  auto *options_box = new QGroupBox(QStringLiteral("Language"), this);
  options_box->setObjectName(QStringLiteral("idaI18nPanelOptions"));
  options_box->setProperty("idazhcn_direct_text", true);
  auto *options_layout = new QVBoxLayout(options_box);
  options_layout->setContentsMargins(12, 12, 12, 10);
  options_layout->setSpacing(6);

  option_group_ = new QButtonGroup(this);
  option_group_->setExclusive(true);

  chinese_option_ = new QRadioButton(QStringLiteral("简体中文"), options_box);
  chinese_option_->setObjectName(QStringLiteral("idaI18nChineseOption"));
  chinese_option_->setProperty("idazhcn_keep_text", true);
  chinese_option_->setMinimumHeight(30);
  english_option_ = new QRadioButton(QStringLiteral("English"), options_box);
  english_option_->setObjectName(QStringLiteral("idaI18nEnglishOption"));
  english_option_->setProperty("idazhcn_keep_text", true);
  english_option_->setMinimumHeight(30);
  option_group_->addButton(chinese_option_);
  option_group_->addButton(english_option_);
  options_layout->addWidget(chinese_option_);
  options_layout->addWidget(english_option_);
  root->addWidget(options_box);

  auto *hint = new QLabel(
      QStringLiteral("Changes take effect immediately and are saved automatically."), this);
  hint->setObjectName(QStringLiteral("idaI18nPanelHint"));
  hint->setProperty("idazhcn_direct_text", true);
  hint->setWordWrap(true);
  hint->setMinimumHeight(hint->fontMetrics().lineSpacing() * 2 + 6);
  QPalette hint_palette = hint->palette();
  hint_palette.setColor(QPalette::WindowText,
                        hint_palette.color(QPalette::Disabled, QPalette::WindowText));
  hint->setPalette(hint_palette);
  root->addWidget(hint);

  status_label_ = new QLabel(this);
  status_label_->setObjectName(QStringLiteral("idaI18nPanelStatus"));
  status_label_->setProperty("idazhcn_keep_text", true);
  status_label_->setWordWrap(true);
  status_label_->setVisible(false);
  QPalette status_palette = status_label_->palette();
  status_palette.setColor(QPalette::WindowText, QColor(0xD3, 0x2F, 0x2F));
  status_label_->setPalette(status_palette);
  root->addWidget(status_label_);
  root->addStretch(1);

  setCurrentLanguage(current_language);

  connect(chinese_option_, &QRadioButton::toggled, this, [this](bool checked)
          {
            if (checked)
              chooseLanguage(QString::fromLatin1(kZhCnCode));
          });
  connect(english_option_, &QRadioButton::toggled, this, [this](bool checked)
          {
            if (checked)
              chooseLanguage(QString::fromLatin1(kEnglishCode));
          });
}

QString LanguagePanel::selectedLanguage() const
{
  return english_option_->isChecked() ? QString::fromLatin1(kEnglishCode)
                                      : QString::fromLatin1(kZhCnCode);
}

void LanguagePanel::setCurrentLanguage(const QString &language_code)
{
  current_language_ =
      language_code == QLatin1String(kEnglishCode) ? QString::fromLatin1(kEnglishCode)
                                                   : QString::fromLatin1(kZhCnCode);
  const QSignalBlocker block_chinese(chinese_option_);
  const QSignalBlocker block_english(english_option_);
  if (current_language_ == QLatin1String(kEnglishCode))
    english_option_->setChecked(true);
  else
    chinese_option_->setChecked(true);
  setError(QString());
}

void LanguagePanel::chooseLanguage(const QString &language_code)
{
  if (language_code == current_language_)
    return;
  if (!apply_callback_)
    return;
  QString error;
  if (!apply_callback_(language_code, &error))
  {
    setCurrentLanguage(current_language_);
    setError(error.isEmpty() ? QStringLiteral("Cannot save language settings")
                             : error);
    return;
  }
  current_language_ = language_code;
  setError(QString());
}

void LanguagePanel::setError(const QString &error)
{
  status_label_->setVisible(!error.isEmpty());
  status_label_->setText(error);
}

