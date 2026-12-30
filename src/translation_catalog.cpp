#include <ida_i18n/translation_catalog.h>

#include <QFile>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QStringList>
#include <QTextStream>

#include <algorithm>

extern const char kEmbeddedCatalogData[];
extern const std::size_t kEmbeddedCatalogSize;

namespace
{
bool is_ascii_alnum(QChar ch)
{
  const ushort u = ch.unicode();
  return (u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z');
}

QString collapse_spaces(const QString &text)
{
  QString out;
  out.reserve(text.size());
  bool in_space = false;
  for (const QChar ch : text)
  {
    if (ch.isSpace())
    {
      if (!in_space)
        out.append(QLatin1Char(' '));
      in_space = true;
    }
    else
    {
      out.append(ch);
      in_space = false;
    }
  }
  return out.trimmed();
}

bool contains_cjk(const QString &text)
{
  for (const QChar ch : text)
  {
    const ushort u = ch.unicode();
    if ((u >= 0x3400 && u <= 0x9fff) || (u >= 0xf900 && u <= 0xfaff))
      return true;
  }
  return false;
}

bool contains_ascii_letter(const QString &text)
{
  for (const QChar ch : text)
  {
    const ushort u = ch.toUpper().unicode();
    if (u >= 'A' && u <= 'Z')
      return true;
  }
  return false;
}

bool looks_like_internal_data(const QString &text)
{
  const QString t = text.trimmed();
  if (t.isEmpty())
    return true;
  if (t.contains(QLatin1String("://")) || t.startsWith(QLatin1String("www.")))
    return true;
  if (t.contains(QLatin1Char('\\')) && (t.size() > 2 && t[1] == QLatin1Char(':')))
    return true;
  if (t.size() >= 2 && t[1] == QLatin1Char(':') && t[0].isLetter())
    return true;
  if (t.startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
    return true;
  if (t.startsWith(QLatin1String("ida://"), Qt::CaseInsensitive))
    return true;
  return false;
}

QString decode_html_entities(const QString &text)
{
  QString out = text;
  out.replace(QLatin1String("&amp;"), QLatin1String("&"));
  out.replace(QLatin1String("&lt;"), QLatin1String("<"));
  out.replace(QLatin1String("&gt;"), QLatin1String(">"));
  out.replace(QLatin1String("&quot;"), QLatin1String("\""));
  out.replace(QLatin1String("&#39;"), QLatin1String("'"));
  out.replace(QLatin1String("&apos;"), QLatin1String("'"));
  out.replace(QLatin1String("&nbsp;"), QLatin1String(" "));
  return out;
}

bool looks_like_html(const QString &text)
{
  static const QRegularExpression tag_re(QStringLiteral("<\\s*/?\\s*[A-Za-z][^>]*>"));
  return tag_re.match(text).hasMatch();
}

QString quote_replacement(const QString &replacement, const QRegularExpressionMatch &match)
{
  QString out;
  out.reserve(replacement.size() + 32);
  for (qsizetype i = 0; i < replacement.size(); ++i)
  {
    const QChar ch = replacement[i];
    if (ch == QLatin1Char('$') && i + 1 < replacement.size() && replacement[i + 1].isDigit())
    {
      int n = replacement[i + 1].digitValue();
      int consumed = 1;
      if (i + 2 < replacement.size() && replacement[i + 2].isDigit())
      {
        const int two = n * 10 + replacement[i + 2].digitValue();
        if (two <= match.lastCapturedIndex())
        {
          n = two;
          consumed = 2;
        }
      }
      if (n <= match.lastCapturedIndex())
        out.append(match.captured(n));
      i += consumed;
    }
    else
    {
      out.append(ch);
    }
  }
  return out;
}
}

TranslationCatalog::TranslationCatalog()
{
  buildDynamicRules();
}

TranslationCatalog::~TranslationCatalog() = default;

void TranslationCatalog::buildDynamicRules()
{
  const auto add_function =
      [this](const QString &pattern,
             std::function<QString(const QRegularExpressionMatch &)> format)
  {
    compiled_rules_.append(QRegularExpression(pattern));
    dynamic_rules_.push_back({pattern, std::move(format)});
  };
  const auto add = [this](const QString &pattern, const QString &replacement)
  {
    compiled_rules_.append(QRegularExpression(pattern));
    dynamic_rules_.push_back(
        {pattern, [replacement](const QRegularExpressionMatch &m)
         { return quote_replacement(replacement, m); }});
  };

  add(QStringLiteral("^IDA View-([A-Za-z0-9]+)$"), QStringLiteral("IDA 视图-$1"));
  add(QStringLiteral("^Hex View-(\\d+)$"), QStringLiteral("十六进制视图-$1"));
  add(QStringLiteral("^Pseudocode-([A-Za-z0-9]+)$"), QStringLiteral("伪代码-$1"));
  add(QStringLiteral("^Structures?-?(\\d*)$"), QStringLiteral("结构体$1"));
  add(QStringLiteral("^Stack view(?:-|\\s+)(.*)$"), QStringLiteral("栈视图$1"));
  add(QStringLiteral("^Line (\\d+) of (\\d+)(.*)$"), QStringLiteral("第 $1 行，共 $2 行$3"));
  add(QStringLiteral("^AU:\\s*idle$"), QStringLiteral("自动分析：空闲"));
  add(QStringLiteral("^AU:\\s*(.+)$"), QStringLiteral("自动分析：$1"));
  add(QStringLiteral("^Disk:\\s*(.+)$"), QStringLiteral("磁盘：$1"));
  add(QStringLiteral("^\\(Synchronized with (.+)\\)$"), QStringLiteral("（与 $1 同步）"));
  add(QStringLiteral("^xrefs to (.+)$"), QStringLiteral("$1 的交叉引用"));
  add(QStringLiteral("^xrefs from (.+)$"), QStringLiteral("来自 $1 的交叉引用"));
  add(QStringLiteral("^Load file (.+) as:?$"), QStringLiteral("将文件 $1 加载为："));
  add(QStringLiteral("^Select font for:\\s*(.+)$"), QStringLiteral("选择字体：$1"));
  add(QStringLiteral("^Segments visible from (.+)$"), QStringLiteral("从 $1 可见的段"));
  add(QStringLiteral("^New value of (.+)$"), QStringLiteral("$1 的新值"));
  add(QStringLiteral("^Chunk (\\d+) Start$"), QStringLiteral("块 $1 起始"));
  add(QStringLiteral("^Convert to \"(.+)\" en masse$"), QStringLiteral("批量转换为“$1”"));
  add(QStringLiteral("^Navigator Scale:\\s*(\\d+) pixel = (\\d+) bytes?;\\s*Range:\\s*(.+)$"),
      QStringLiteral("导航比例：$1 像素 = $2 字节；范围：$3"));
  add(QStringLiteral("^Edit file extension '(.+)' association$"),
      QStringLiteral("编辑文件扩展名“$1”的关联"));
  add(QStringLiteral("^Extra line background overlay #(\\d+)$"),
      QStringLiteral("额外行背景叠加 #$1"));
  add(QStringLiteral("^Highlight background #(\\d+)$"), QStringLiteral("高亮背景 #$1"));
  add(QStringLiteral("^Copy \"(.+)\"$"), QStringLiteral("复制“$1”"));
  add(QStringLiteral("^String literal at ([0-9A-Fa-f]+)$"), QStringLiteral("$1 处的字符串字面量"));
  add(QStringLiteral("^Snapshot of (.+)$"), QStringLiteral("$1 的快照"));
  add_function(QStringLiteral("^Undo (.+)$"),
               [this](const QRegularExpressionMatch &m)
               {
                 const QString suffix = m.captured(1).trimmed();
                 bool suffix_found = false;
                 const QString zh_suffix = lookupNormalized(suffix, &suffix_found);
                 return QStringLiteral("撤销")
                        + (suffix_found ? zh_suffix : QStringLiteral(" ") + suffix);
               });
  add_function(QStringLiteral("^Local Types:\\s*(.+)$"),
               [this](const QRegularExpressionMatch &m)
               {
                 const QString suffix = m.captured(1).trimmed();
                 bool suffix_found = false;
                 const QString zh_suffix = lookupNormalized(suffix, &suffix_found);
                 return QStringLiteral("本地类型：") + (suffix_found ? zh_suffix : suffix);
               });
  add(QStringLiteral("^Switch to window #(\\d+)$"), QStringLiteral("切换到窗口 #$1"));
  add(QStringLiteral("^Export \"(.+)\" to HTML$"), QStringLiteral("将“$1”导出为 HTML"));
  add(QStringLiteral("^Revert function (.+)$"), QStringLiteral("还原函数 $1"));
  add(QStringLiteral("^Delete function (.+)$"), QStringLiteral("删除函数 $1"));
  add(QStringLiteral("^View function (.+)$"), QStringLiteral("查看函数 $1"));
  add(QStringLiteral("^Push function (.+)$"), QStringLiteral("推送函数 $1"));
  add(QStringLiteral("^Pull function (.+)$"), QStringLiteral("拉取函数 $1"));
  add_function(QStringLiteral("^Open (?:the )?(.+) window$"),
               [this](const QRegularExpressionMatch &m)
               {
                 const QString suffix = m.captured(1).trimmed();
                 bool suffix_found = false;
                 const QString zh_suffix = lookupNormalized(suffix, &suffix_found);
                 return QStringLiteral("打开") + (suffix_found ? zh_suffix : suffix)
                        + QStringLiteral("窗口");
               });
  add(QStringLiteral("^([A-Za-z][A-Za-z0-9 &/,_-]{2,60}):\\s*(\\d+)$"), QStringLiteral("$1：$2"));
}

NormalizedText TranslationCatalog::normalize(const QString &raw)
{
  NormalizedText result;
  qsizetype begin = 0;
  qsizetype end = raw.size();
  while (begin < end && raw[begin].isSpace())
    ++begin;
  while (end > begin && raw[end - 1].isSpace())
    --end;
  result.leading = raw.left(begin);
  result.trailing = raw.mid(end);

  QString s = raw.mid(begin, end - begin);
  if (s.isEmpty())
    return result;

  QString stripped;
  stripped.reserve(s.size());
  for (qsizetype i = 0; i < s.size();)
  {
    const QChar ch = s[i];
    if (ch == QLatin1Char('&'))
    {
      if (i + 1 < s.size() && s[i + 1] == QLatin1Char('&'))
      {
        stripped.append(QLatin1Char('&'));
        i += 2;
        continue;
      }
      if (i + 1 < s.size() && is_ascii_alnum(s[i + 1]))
      {
        if (!result.had_mnemonic)
        {
          result.mnemonic = s[i + 1].toUpper();
          result.had_mnemonic = true;
        }
        stripped.append(s[i + 1]);
        i += 2;
        continue;
      }
    }
    else if (ch == QLatin1Char('~') && i + 2 < s.size() && is_ascii_alnum(s[i + 1])
             && s[i + 2] == QLatin1Char('~'))
    {
      if (!result.had_mnemonic)
      {
        result.mnemonic = s[i + 1].toUpper();
        result.had_mnemonic = true;
      }
      stripped.append(s[i + 1]);
      i += 3;
      continue;
    }
    stripped.append(ch);
    ++i;
  }

  while (!stripped.isEmpty() && stripped.back().isSpace())
    stripped.chop(1);

  if (stripped.endsWith(QLatin1String("...")))
  {
    result.ellipsis = QStringLiteral("...");
    stripped.chop(3);
  }
  else if (stripped.endsWith(QChar(0x2026)))
  {
    result.ellipsis = QString(QChar(0x2026));
    stripped.chop(1);
  }

  while (!stripped.isEmpty() && stripped.back().isSpace())
    stripped.chop(1);

  if (!stripped.isEmpty() && (stripped.back() == QLatin1Char(':')
                              || stripped.back() == QChar(0xFF1A)))
  {
    result.had_colon = true;
    result.colon = stripped.back() == QChar(0xFF1A) ? QString(QChar(0xFF1A))
                                                     : QStringLiteral(":");
    stripped.chop(1);
  }

  while (!stripped.isEmpty() && stripped.back().isSpace())
    stripped.chop(1);
  result.body = stripped;
  return result;
}

QString TranslationCatalog::normalizeKey(const QString &raw)
{
  const NormalizedText n = normalize(raw);
  return collapse_spaces(n.body);
}

QStringList TranslationCatalog::placeholderTokens(const QString &text)
{
  QStringList tokens;
  static const QRegularExpression re(
      QStringLiteral("%(?:\\d+\\$)?[-+#0' ]*\\d*(?:\\.\\d+)?[diuoxXfFeEgGaAcCsp%]|"
                     "\\{\\d+\\}|\\$\\{[A-Za-z0-9_]+\\}"));
  auto it = re.globalMatch(text);
  while (it.hasNext())
  {
    const auto m = it.next();
    tokens.append(m.captured(0));
  }
  tokens.sort();
  return tokens;
}

bool TranslationCatalog::addEntry(const QString &source, const QString &translation, int line_number)
{
  const NormalizedText src = normalize(source);
  QString key = collapse_spaces(src.body);
  if (key.isEmpty())
  {
    warnings_.append(QStringLiteral("line %1: empty source key").arg(line_number));
    return false;
  }

  NormalizedText value = normalize(translation);
  QString val = value.body;
  if (val.isEmpty())
  {
    warnings_.append(QStringLiteral("line %1: empty translation for '%2'").arg(line_number).arg(key));
    return false;
  }
  if (value.had_mnemonic)
  {
    warnings_.append(QStringLiteral("line %1: translation for '%2' contains a mnemonic marker; "
                                    "it was removed")
                         .arg(line_number)
                         .arg(key));
  }

  const QString folded = key.toCaseFolded();
  const QString folded_val = val.toCaseFolded();
  if (entries_.contains(key))
  {
    const QString existing = entries_.value(key);
    if (existing != val)
    {
      duplicate_keys_.append(key);
      warnings_.append(QStringLiteral("line %1: duplicate key '%2' replaced").arg(line_number).arg(key));
      if (folded_entries_.value(folded) == existing)
      {
        folded_entries_.remove(folded);
        ambiguous_folded_.insert(folded);
      }
    }
    else
    {
      return true;
    }
  }
  entries_.insert(key, val);
  if (!ambiguous_folded_.contains(folded) && !folded_entries_.contains(folded))
  {
    folded_entries_.insert(folded, val);
  }
  else if (!ambiguous_folded_.contains(folded) && folded_entries_.value(folded) != val)
  {
    folded_entries_.remove(folded);
    ambiguous_folded_.insert(folded);
  }
  return true;
}

bool TranslationCatalog::loadEmbedded(QString *error)
{
  return loadFromUtf8(QByteArray::fromRawData(kEmbeddedCatalogData,
                                              static_cast<qsizetype>(kEmbeddedCatalogSize)),
                      error);
}

bool TranslationCatalog::loadFromFile(const QString &path, QString *error)
{
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
  {
    if (error)
      *error = QStringLiteral("Cannot open catalog '%1': %2").arg(path, file.errorString());
    return false;
  }
  return loadFromUtf8(file.readAll(), error);
}

bool TranslationCatalog::loadFromUtf8(const QByteArray &utf8, QString *error)
{
  entries_.clear();
  folded_entries_.clear();
  ambiguous_folded_.clear();
  warnings_.clear();
  duplicate_keys_.clear();

  QByteArray data = utf8;
  if (data.startsWith("\xEF\xBB\xBF"))
    data.remove(0, 3);

  const QString text = QString::fromUtf8(data);
  const QStringList lines = text.split(QLatin1Char('\n'));
  int line_number = 0;
  for (QString line : lines)
  {
    ++line_number;
    if (line.endsWith(QLatin1Char('\r')))
      line.chop(1);
    if (line.trimmed().isEmpty() || line.trimmed().startsWith(QLatin1Char('#')))
      continue;
    const qsizetype tab = line.indexOf(QLatin1Char('\t'));
    if (tab < 0)
    {
      warnings_.append(QStringLiteral("line %1: missing tab separator").arg(line_number));
      continue;
    }
    const QString source = line.left(tab).trimmed();
    QString translation = line.mid(tab + 1).trimmed();
    if (translation.endsWith(QLatin1String("...")))
      translation.chop(3);
    else if (translation.endsWith(QChar(0x2026)))
      translation.chop(1);
    if (!translation.isEmpty()
        && (translation.endsWith(QLatin1Char(':')) || translation.endsWith(QChar(0xFF1A))))
    {
      translation.chop(1);
    }
    translation = translation.trimmed();
    addEntry(source, translation, line_number);
  }

  if (entries_.isEmpty())
  {
    if (error)
      *error = QStringLiteral("Translation catalog is empty");
    return false;
  }
  return true;
}

QString TranslationCatalog::lookupNormalized(const QString &key, bool *found) const
{
  auto it = entries_.constFind(key);
  if (it != entries_.constEnd())
  {
    if (found)
      *found = true;
    return it.value();
  }
  const QString folded = key.toCaseFolded();
  if (!ambiguous_folded_.contains(folded))
  {
    auto fit = folded_entries_.constFind(folded);
    if (fit != folded_entries_.constEnd())
    {
      if (found)
        *found = true;
      return fit.value();
    }
  }
  if (found)
    *found = false;
  return {};
}

QString TranslationCatalog::applyDynamicRules(const QString &text, bool *matched) const
{
  for (qsizetype i = 0; i < dynamic_rules_.size(); ++i)
  {
    const QRegularExpressionMatch m = compiled_rules_[i].match(text);
    if (!m.hasMatch())
      continue;
    QString out = dynamic_rules_[i].format(m);
    if (matched)
      *matched = true;
    return out;
  }
  if (matched)
    *matched = false;
  return {};
}

QString TranslationCatalog::translateSingleLine(const QString &raw, TextContext context,
                                                bool *changed) const
{
  if (changed)
    *changed = false;
  if (raw.isEmpty() || raw.size() > 1000)
    return raw;

  const NormalizedText parsed = normalize(raw);
  if (parsed.body.isEmpty() || !contains_ascii_letter(parsed.body) || contains_cjk(parsed.body))
    return raw;

  const QString key = collapse_spaces(parsed.body);
  bool found = false;
  QString zh = lookupNormalized(key, &found);
  if (!found)
  {
    if (looks_like_internal_data(parsed.body))
      return raw;
    bool rule_matched = false;
    const QString rule_result = applyDynamicRules(parsed.body.trimmed(), &rule_matched);
    if (!rule_matched)
      return raw;
    QString out = parsed.leading + rule_result;
    if (context == TextContext::Display && parsed.had_mnemonic)
    {
      out += QLatin1String("(&");
      out += parsed.mnemonic;
      out += QLatin1Char(')');
    }
    if (parsed.had_colon && !rule_result.endsWith(QChar(0xFF1A))
        && !rule_result.endsWith(QLatin1Char(':')))
    {
      out += QChar(0xFF1A);
    }
    if (!parsed.ellipsis.isEmpty())
      out += parsed.ellipsis;
    out += parsed.trailing;
    if (changed)
      *changed = (out != raw);
    return out;
  }

  if (zh.isEmpty() || zh == key)
    return raw;

  QString out;
  out.reserve(parsed.leading.size() + zh.size() + 12 + parsed.trailing.size());
  out += parsed.leading;
  out += zh;

  if (context == TextContext::Display && parsed.had_mnemonic)
  {
    out += QLatin1String("(&");
    out += parsed.mnemonic;
    out += QLatin1Char(')');
  }
  if (parsed.had_colon)
    out += QChar(0xFF1A);
  if (!parsed.ellipsis.isEmpty())
    out += parsed.ellipsis;
  out += parsed.trailing;

  if (changed)
    *changed = (out != raw);
  return out;
}

QString TranslationCatalog::translate(const QString &raw, TextContext context, bool *changed) const
{
  if (changed)
    *changed = false;
  if (raw.isEmpty())
    return raw;

  if (looks_like_html(raw))
    return translateRichText(raw, context, changed);

  bool any_changed = false;
  if (raw.contains(QLatin1Char('\n')))
  {
    QStringList lines = raw.split(QLatin1Char('\n'));
    for (QString &line : lines)
    {
      bool line_changed = false;
      const QString zh = translateSingleLine(line, context, &line_changed);
      if (line_changed)
      {
        line = zh;
        any_changed = true;
      }
    }
    if (changed)
      *changed = any_changed;
    return any_changed ? lines.join(QLatin1Char('\n')) : raw;
  }

  const QString out = translateSingleLine(raw, context, &any_changed);
  if (changed)
    *changed = any_changed;
  return out;
}

QString TranslationCatalog::translateStyleText(const QString &raw, bool *changed) const
{
  if (changed)
    *changed = false;
  if (raw.isEmpty())
    return raw;

  const qsizetype tab = raw.indexOf(QLatin1Char('\t'));
  if (tab < 0)
    return translate(raw, TextContext::Plain, changed);

  bool first_changed = false;
  const QString left = translate(raw.left(tab), TextContext::Plain, &first_changed);
  if (changed)
    *changed = first_changed;
  return first_changed ? left + raw.mid(tab) : raw;
}

QString TranslationCatalog::translateRichText(const QString &raw, TextContext context,
                                              bool *changed) const
{
  if (changed)
    *changed = false;
  if (raw.isEmpty())
    return raw;

  bool exact_changed = false;
  const QString exact = translateSingleLine(raw, context, &exact_changed);
  if (exact_changed)
  {
    if (changed)
      *changed = true;
    return exact;
  }

  QString out;
  out.reserve(raw.size() + 32);
  bool any_changed = false;
  qsizetype pos = 0;
  bool skip_content = false;
  while (pos < raw.size())
  {
    const qsizetype lt = raw.indexOf(QLatin1Char('<'), pos);
    if (lt < 0)
    {
      const QString segment = raw.mid(pos);
      bool segment_changed = false;
      const QString zh = translateSingleLine(segment, context, &segment_changed);
      out += segment_changed ? zh : segment;
      any_changed |= segment_changed;
      break;
    }
    if (lt > pos)
    {
      const QString segment = raw.mid(pos, lt - pos);
      if (skip_content)
      {
        out += segment;
      }
      else
      {
        bool segment_changed = false;
        QString work = segment;
        QString work_decoded = decode_html_entities(work);
        const QString zh = translateSingleLine(work_decoded, context, &segment_changed);
        if (segment_changed)
        {
          qsizetype b = 0;
          while (b < work.size() && work[b].isSpace())
            ++b;
          qsizetype e = work.size();
          while (e > b && work[e - 1].isSpace())
            --e;
          out += work.left(b);
          QString core_zh = zh;
          const NormalizedText zh_norm = normalize(zh);
          if (!zh_norm.trailing.isEmpty() && core_zh.endsWith(zh_norm.trailing))
            core_zh.chop(zh_norm.trailing.size());
          if (!zh_norm.leading.isEmpty() && core_zh.startsWith(zh_norm.leading))
            core_zh.remove(0, zh_norm.leading.size());
          out += core_zh;
          out += work.mid(e);
          any_changed = true;
        }
        else
        {
          out += segment;
        }
      }
    }
    const qsizetype gt = raw.indexOf(QLatin1Char('>'), lt + 1);
    if (gt < 0)
    {
      out += raw.mid(lt);
      break;
    }
    const QString tag = raw.mid(lt, gt - lt + 1);
    out += tag;
    const QString lower = tag.toLower();
    if (lower.startsWith(QLatin1String("<style")) || lower.startsWith(QLatin1String("<script")))
      skip_content = true;
    else if (lower.startsWith(QLatin1String("</style")) || lower.startsWith(QLatin1String("</script")))
      skip_content = false;
    pos = gt + 1;
  }

  if (changed)
    *changed = any_changed;
  return any_changed ? out : raw;
}

bool TranslationCatalog::hasEntryFor(const QString &raw) const
{
  const NormalizedText parsed = normalize(raw);
  const QString key = collapse_spaces(parsed.body);
  bool found = false;
  lookupNormalized(key, &found);
  return found;
}
