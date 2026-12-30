#include "language_catalog.h"

#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QStringList>

#include <cstddef>

extern "C" const char *idai18n_locales_csv(std::size_t *size);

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

template <typename OnRow>
bool parse_csv(const QString &text, OnRow on_row, QString *error)
{
  QStringList row;
  QString field;
  bool in_quotes = false;
  int line = 1;
  int record_line = 1;

  const auto emit_row = [&]()
  {
    row.append(field);
    field.clear();
    on_row(row, record_line);
    row.clear();
    record_line = line;
  };

  for (qsizetype i = 0; i < text.size(); ++i)
  {
    const QChar ch = text[i];
    if (in_quotes)
    {
      if (ch == QLatin1Char('"'))
      {
        if (i + 1 < text.size() && text[i + 1] == QLatin1Char('"'))
        {
          field.append(QLatin1Char('"'));
          ++i;
        }
        else
        {
          in_quotes = false;
        }
      }
      else
      {
        if (ch == QLatin1Char('\n')
            || (ch == QLatin1Char('\r')
                && (i + 1 >= text.size() || text[i + 1] != QLatin1Char('\n'))))
        {
          ++line;
        }
        field.append(ch);
      }
      continue;
    }

    if (ch == QLatin1Char('"') && field.isEmpty())
    {
      in_quotes = true;
    }
    else if (ch == QLatin1Char(','))
    {
      row.append(field);
      field.clear();
    }
    else if (ch == QLatin1Char('\r') || ch == QLatin1Char('\n'))
    {
      if (ch == QLatin1Char('\r') && i + 1 < text.size()
          && text[i + 1] == QLatin1Char('\n'))
      {
        ++i;
      }
      emit_row();
      ++line;
      record_line = line;
    }
    else
    {
      field.append(ch);
    }
  }

  if (in_quotes)
  {
    if (error)
      *error = QStringLiteral("Unterminated quoted field in CSV at line %1").arg(record_line);
    return false;
  }
  if (!field.isEmpty() || !row.isEmpty())
    emit_row();
  return true;
}

}

LanguageCatalog::LanguageCatalog()
{
  buildDynamicRules();
}

LanguageCatalog::~LanguageCatalog() = default;

void LanguageCatalog::buildDynamicRules()
{
  const auto add = [this](const QString &id, const QString &pattern, int capture_count)
  {
    compiled_rules_.append(QRegularExpression(pattern));
    dynamic_rules_.push_back(
        {id, [capture_count](const QRegularExpressionMatch &m)
         {
           QStringList args;
           args.reserve(capture_count);
           for (int i = 1; i <= capture_count; ++i)
             args.append(m.captured(i));
           return args;
         }});
  };
  const auto add_translated = [this](const QString &id, const QString &pattern)
  {
    compiled_rules_.append(QRegularExpression(pattern));
    dynamic_rules_.push_back({id, [this](const QRegularExpressionMatch &m)
                             {
                               const QString suffix = m.captured(1).trimmed();
                               bool found = false;
                               const QString translated = lookupNormalized(suffix, &found);
                               return QStringList{found ? translated : suffix};
                             }});
  };

  add(QStringLiteral("ida_view"), QStringLiteral("^IDA View-([A-Za-z0-9]+)$"), 1);
  add(QStringLiteral("hex_view"), QStringLiteral("^Hex View-(\\d+)$"), 1);
  add(QStringLiteral("pseudocode"), QStringLiteral("^Pseudocode-([A-Za-z0-9]+)$"), 1);
  add(QStringLiteral("structures"), QStringLiteral("^Structures?-?(\\d*)$"), 1);
  add(QStringLiteral("stack_view"), QStringLiteral("^Stack view(?:-|\\s+)(.*)$"), 1);
  add(QStringLiteral("line_of"), QStringLiteral("^Line (\\d+) of (\\d+)(.*)$"), 3);
  add(QStringLiteral("au_idle"), QStringLiteral("^AU:\\s*idle$"), 0);
  add(QStringLiteral("au"), QStringLiteral("^AU:\\s*(.+)$"), 1);
  add(QStringLiteral("disk"), QStringLiteral("^Disk:\\s*(.+)$"), 1);
  add(QStringLiteral("sync"), QStringLiteral("^\\(Synchronized with (.+)\\)$"), 1);
  add(QStringLiteral("xrefs_to"), QStringLiteral("^xrefs to (.+)$"), 1);
  add(QStringLiteral("xrefs_from"), QStringLiteral("^xrefs from (.+)$"), 1);
  add(QStringLiteral("load_file_as"), QStringLiteral("^Load file (.+) as:?$"), 1);
  add(QStringLiteral("select_font"), QStringLiteral("^Select font for:\\s*(.+)$"), 1);
  add(QStringLiteral("segments_visible"), QStringLiteral("^Segments visible from (.+)$"), 1);
  add(QStringLiteral("new_value"), QStringLiteral("^New value of (.+)$"), 1);
  add(QStringLiteral("chunk_start"), QStringLiteral("^Chunk (\\d+) Start$"), 1);
  add(QStringLiteral("convert_en_masse"), QStringLiteral("^Convert to \"(.+)\" en masse$"), 1);
  add(QStringLiteral("navigator_scale"),
      QStringLiteral("^Navigator Scale:\\s*(\\d+) pixel = (\\d+) bytes?;\\s*Range:\\s*(.+)$"), 3);
  add(QStringLiteral("edit_extension"),
      QStringLiteral("^Edit file extension '(.+)' association$"), 1);
  add(QStringLiteral("extra_overlay"),
      QStringLiteral("^Extra line background overlay #(\\d+)$"), 1);
  add(QStringLiteral("highlight_bg"), QStringLiteral("^Highlight background #(\\d+)$"), 1);
  add(QStringLiteral("copy_item"), QStringLiteral("^Copy \"(.+)\"$"), 1);
  add(QStringLiteral("string_literal_at"), QStringLiteral("^String literal at ([0-9A-Fa-f]+)$"), 1);
  add(QStringLiteral("snapshot_of"), QStringLiteral("^Snapshot of (.+)$"), 1);
  add_translated(QStringLiteral("undo"), QStringLiteral("^Undo (.+)$"));
  add_translated(QStringLiteral("local_types"), QStringLiteral("^Local Types:\\s*(.+)$"));
  add(QStringLiteral("switch_window"), QStringLiteral("^Switch to window #(\\d+)$"), 1);
  add(QStringLiteral("export_html"), QStringLiteral("^Export \"(.+)\" to HTML$"), 1);
  add(QStringLiteral("revert_func"), QStringLiteral("^Revert function (.+)$"), 1);
  add(QStringLiteral("delete_func"), QStringLiteral("^Delete function (.+)$"), 1);
  add(QStringLiteral("view_func"), QStringLiteral("^View function (.+)$"), 1);
  add(QStringLiteral("push_func"), QStringLiteral("^Push function (.+)$"), 1);
  add(QStringLiteral("pull_func"), QStringLiteral("^Pull function (.+)$"), 1);
  add_translated(QStringLiteral("open_window"), QStringLiteral("^Open (?:the )?(.+) window$"));
  compiled_rules_.append(QRegularExpression(
      QStringLiteral("^([A-Za-z][A-Za-z0-9 &/,_-]{2,60}):\\s*(\\d+)$")));
  dynamic_rules_.push_back(
      {QStringLiteral("colon_number"), [this](const QRegularExpressionMatch &m)
       {
         const QString raw_label = m.captured(1).trimmed();
         bool found = false;
         const QString label = lookupNormalized(raw_label, &found);
         return QStringList{found ? label : raw_label, m.captured(2)};
       }});
}

NormalizedText LanguageCatalog::normalize(const QString &raw)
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

bool LanguageCatalog::addEntry(const QString &source, const QString &translation, int line_number)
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

bool LanguageCatalog::addRuleTemplate(const QString &rule_id, const QString &translation,
                                         int line_number)
{
  const QString id = rule_id.trimmed();
  if (id.isEmpty() || translation.isEmpty())
  {
    warnings_.append(QStringLiteral("line %1: empty rule template").arg(line_number));
    return false;
  }
  if (rule_templates_.contains(id))
    warnings_.append(QStringLiteral("line %1: duplicate rule template '%2'").arg(line_number).arg(id));
  rule_templates_.insert(id, translation);
  return true;
}

bool LanguageCatalog::loadEmbedded(const QString &language_code, QString *error)
{
  std::size_t size = 0;
  const char *data = idai18n_locales_csv(&size);
  if (!data)
  {
    reset();
    if (error)
      *error = QStringLiteral("No embedded catalog for language '%1'").arg(language_code);
    return false;
  }
  return loadFromCsv(language_code,
                     QByteArray::fromRawData(data, static_cast<qsizetype>(size)), error);
}

bool LanguageCatalog::loadFromCsv(const QString &language_code, const QByteArray &csv,
                                     QString *error)
{
  reset();

  QByteArray data = csv;
  if (data.startsWith("\xEF\xBB\xBF"))
    data.remove(0, 3);

  const QString text = QString::fromUtf8(data);
  QStringList header;
  bool header_seen = false;
  int language_column = -1;
  QString parse_error;
  const bool parsed = parse_csv(
      text,
      [&](const QStringList &fields, int line_number)
      {
        if (!header_seen)
        {
          header = fields;
          header_seen = true;
          for (int i = 1; i < header.size(); ++i)
          {
            if (header[i].trimmed().compare(language_code, Qt::CaseInsensitive) == 0)
            {
              language_column = i;
              break;
            }
          }
          return;
        }
        if (fields.size() == 1 && fields[0].trimmed().isEmpty())
          return;
        if (language_column < 0)
          return;
        if (fields.size() <= language_column)
        {
          warnings_.append(QStringLiteral("line %1: missing column for language '%2'")
                               .arg(line_number)
                               .arg(language_code));
          return;
        }
        const QString source = fields[0].trimmed();
        QString translation = fields[language_column].trimmed();
        if (source.startsWith(QLatin1String("@rule/")))
        {
          addRuleTemplate(source.mid(6), translation, line_number);
          return;
        }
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
      },
      &parse_error);

  if (!parsed)
  {
    reset();
    if (error)
      *error = parse_error;
    return false;
  }
  if (!header_seen)
  {
    reset();
    if (error)
      *error = QStringLiteral("Translation catalog is empty");
    return false;
  }
  if (language_column < 0)
  {
    reset();
    if (error)
      *error = QStringLiteral("No embedded catalog for language '%1'").arg(language_code);
    return false;
  }
  if (entries_.isEmpty())
  {
    reset();
    if (error)
      *error = QStringLiteral("Translation catalog is empty");
    return false;
  }
  language_code_ = language_code;
  return true;
}

void LanguageCatalog::reset()
{
  entries_.clear();
  folded_entries_.clear();
  ambiguous_folded_.clear();
  rule_templates_.clear();
  warnings_.clear();
  language_code_.clear();
}

QString LanguageCatalog::lookupNormalized(const QString &key, bool *found) const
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

QString LanguageCatalog::applyDynamicRules(const QString &text, bool *matched) const
{
  for (qsizetype i = 0; i < dynamic_rules_.size(); ++i)
  {
    const QRegularExpressionMatch m = compiled_rules_[i].match(text);
    if (!m.hasMatch())
      continue;
    const QString out = formatRule(dynamic_rules_[i].id, dynamic_rules_[i].arguments(m));
    if (out.isEmpty())
      continue;
    if (matched)
      *matched = true;
    return out;
  }
  if (matched)
    *matched = false;
  return {};
}

QString LanguageCatalog::formatRule(const QString &rule_id,
                                       const QStringList &arguments) const
{
  auto it = rule_templates_.constFind(rule_id);
  if (it == rule_templates_.constEnd())
    return {};
  QString out = it.value();
  for (qsizetype i = 0; i < arguments.size(); ++i)
    out.replace(QStringLiteral("{%1}").arg(i + 1), arguments.at(i));
  return out;
}

QString LanguageCatalog::colonText() const
{
  if (language_code_ == QLatin1String("zh_CN") || language_code_ == QLatin1String("zh_TW")
      || language_code_ == QLatin1String("ja"))
    return QString(QChar(0xFF1A));
  return QStringLiteral(":");
}

QString LanguageCatalog::translateSingleLine(const QString &raw, TextContext context,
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
  const QString translated = lookupNormalized(key, &found);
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
      out += colonText();
    }
    if (!parsed.ellipsis.isEmpty())
      out += parsed.ellipsis;
    out += parsed.trailing;
    if (changed)
      *changed = (out != raw);
    return out;
  }

  if (translated.isEmpty() || translated == key)
    return raw;

  QString out;
  out.reserve(parsed.leading.size() + translated.size() + 12 + parsed.trailing.size());
  out += parsed.leading;
  out += translated;

  if (context == TextContext::Display && parsed.had_mnemonic)
  {
    out += QLatin1String("(&");
    out += parsed.mnemonic;
    out += QLatin1Char(')');
  }
  if (parsed.had_colon)
    out += colonText();
  if (!parsed.ellipsis.isEmpty())
    out += parsed.ellipsis;
  out += parsed.trailing;

  if (changed)
    *changed = (out != raw);
  return out;
}

QString LanguageCatalog::translate(const QString &raw, TextContext context, bool *changed) const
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
      const QString translated = translateSingleLine(line, context, &line_changed);
      if (line_changed)
      {
        line = translated;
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

QString LanguageCatalog::translateStyleText(const QString &raw, bool *changed) const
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

QString LanguageCatalog::translateRichText(const QString &raw, TextContext context,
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
      const QString translated = translateSingleLine(segment, context, &segment_changed);
      out += segment_changed ? translated : segment;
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
        const QString translated = translateSingleLine(work_decoded, context, &segment_changed);
        if (segment_changed)
        {
          qsizetype b = 0;
          while (b < work.size() && work[b].isSpace())
            ++b;
          qsizetype e = work.size();
          while (e > b && work[e - 1].isSpace())
            --e;
          out += work.left(b);
          QString core_translated = translated;
          const NormalizedText translated_norm = normalize(translated);
          if (!translated_norm.trailing.isEmpty()
              && core_translated.endsWith(translated_norm.trailing))
          {
            core_translated.chop(translated_norm.trailing.size());
          }
          if (!translated_norm.leading.isEmpty()
              && core_translated.startsWith(translated_norm.leading))
          {
            core_translated.remove(0, translated_norm.leading.size());
          }
          out += core_translated;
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
