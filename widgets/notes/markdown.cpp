/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "markdown.h"

#include <QFontInfo>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Markdown
{
// What Qt's importer indents a quote by
static constexpr int QuoteMargin = 40;

// A paragraph, as far as Markdown can tell it from another one
struct Paragraph {
    QString look;
    QTextBlock block;
    bool rule = false;
    bool code = false;
    int quote = 0;
    int indent = 0;
    QTextList *list = nullptr;
    QTextTable *table = nullptr;

    bool operator==(const Paragraph &other) const
    {
        return look == other.look;
    }
    // without an empty line between them, these two are one thing
    bool belongsTo(const Paragraph &other) const
    {
        return (code && other.code) || (quote && other.quote) || (list && list == other.list) || (table && table == other.table);
    }
};

// What stands between empty lines in the source: a paragraph, a whole list, a table, a code block...
struct Piece {
    QString source;
    QList<Paragraph> paragraphs;
};

static bool isCode(const QTextCharFormat &format)
{
    return QFontInfo(format.font()).fixedPitch();
}

static bool isCode(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    // a paragraph has a space above and below it, the lines of code have none
    if (block.textList() || QTextCursor(block).currentTable() || format.headingLevel() || format.topMargin() > 0 || format.bottomMargin() > 0) {
        return false;
    }
    if (block.length() <= 1) {
        return isCode(block.charFormat());
    }
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        if (!isCode(it.fragment().charFormat())) {
            return false;
        }
    }
    return true;
}

static QList<Paragraph> paragraphs(const QTextDocument &document)
{
    QList<Paragraph> result;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        const QTextBlockFormat format = block.blockFormat();
        const bool rule = format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        Paragraph paragraph;
        paragraph.block = block;
        paragraph.rule = rule;
        paragraph.code = isCode(block);
        paragraph.indent = format.indent();
        if (block.text().trimmed().isEmpty() && !rule && !paragraph.code) {
            continue;
        }
        QStringList look;
        if (rule) {
            look << u"rule"_s;
        }
        if (paragraph.indent && !block.textList()) {
            look << u"indent %1"_s.arg(paragraph.indent);
        }
        if (paragraph.code) {
            look << u"code"_s << block.text();
        } else {
            if (format.headingLevel()) {
                look << u"heading %1"_s.arg(format.headingLevel());
            }
            if ((paragraph.list = block.textList())) {
                const QTextListFormat list = paragraph.list->format();
                look << u"list %1 %2"_s.arg(list.indent()).arg(list.style() <= QTextListFormat::ListDecimal ? list.style() : 0) << QString::number(int(format.marker()));
            } else if (format.rightMargin() == QuoteMargin && format.leftMargin() >= QuoteMargin) {
                paragraph.quote = int(format.leftMargin()) / QuoteMargin;
                look << u"quote %1"_s.arg(paragraph.quote);
            }
            if ((paragraph.table = QTextCursor(block).currentTable())) {
                const QTextTableCell cell = paragraph.table->cellAt(block.position());
                look << u"cell %1 %2 of %3"_s.arg(cell.row()).arg(cell.column()).arg(paragraph.table->columns());
            }
            // these are bold anyway
            const bool title = format.headingLevel() || (paragraph.table && paragraph.table->cellAt(block.position()).row() == 0);
            QString style;
            for (auto it = block.begin(); !it.atEnd(); ++it) {
                const QTextCharFormat text = it.fragment().charFormat();
                QString now;
                if (text.isImageFormat()) {
                    now = u"image %1 %2"_s.arg(text.toImageFormat().name(), text.property(QTextFormat::ImageAltText).toString());
                } else {
                    const bool link = text.isAnchor();
                    now = u"%1%2%3%4%5 %6"_s.arg(text.fontWeight() >= QFont::DemiBold && !title)
                              .arg(text.fontItalic())
                              .arg(text.fontStrikeOut())
                              .arg(text.fontUnderline() && !link)
                              .arg(isCode(text))
                              .arg(link ? text.anchorHref() : QString());
                }
                if (now != style || look.isEmpty()) {
                    look << (style = now) << QString();
                }
                look.last() += it.fragment().text();
            }
            look.last() = look.last().trimmed();
        }
        paragraph.look = look.join(QChar(0));
        result.append(paragraph);
    }
    // the empty lines inside code are a part of it, those around it are not
    for (qsizetype i = 0; i < result.size();) {
        const auto empty = [&](qsizetype at) {
            return at >= 0 && at < result.size() && result[at].code && result[at].block.length() <= 1;
        };
        const auto touches = [&](qsizetype at, int step) {
            while (empty(at)) {
                at += step;
            }
            return at >= 0 && at < result.size() && result[at].code;
        };
        if (empty(i) && !(touches(i, -1) && touches(i, 1))) {
            result.removeAt(i);
        } else {
            ++i;
        }
    }
    return result;
}

// What the editor can do but Markdown can't
static void simplify(QTextDocument &document)
{
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        QTextCursor cursor(block);
        // text typed on a horizontal line
        if (QTextBlockFormat format = block.blockFormat(); block.length() > 1 && format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)) {
            format.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
            cursor.setBlockFormat(format);
        }
        // a second line in the cell of a table
        if (const QTextTable *table = cursor.currentTable()) {
            const QTextTableCell cell = table->cellAt(cursor);
            while (block.next().isValid() && block.next().position() <= cell.lastPosition()) {
                cursor.setPosition(block.position() + block.length() - 1);
                cursor.deleteChar();
                cursor.insertText(u" "_s);
                block = cursor.block();
            }
        }
    }
}

static QString frontMatter(const QString &source)
{
    static const QRegularExpression expression(u"\\A---\\n(?:.*\\n)*?---(?:\\n\\n*|\\z)"_s);
    return expression.match(source).captured();
}

static QList<Piece> pieces(const QString &source)
{
    static const QRegularExpression fence(u"^\\s*(`{3,}(?=[^`]*$)|~{3,})"_s);
    static const QRegularExpression item(u"^ {0,3}([-+*]|\\d+[.)])(\\s|$)"_s);
    static const QRegularExpression heading(u"^#{1,6}(\\s|$)"_s);
    static const QRegularExpression definition(u"^ {0,3}\\[[^\\]]+\\]:\\s*\\S"_s);

    QList<Piece> result;
    QString definitions;
    QString open; // the fence of the code block that these lines are in
    bool comment = false;
    bool list = false;
    bool closed = true; // the next line starts a piece, unless it can't
    const QStringList lines = source.split(u'\n');
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines[i];
        const QString text = i + 1 < lines.size() ? line + u'\n' : line;
        if (text.isEmpty()) {
            break;
        }
        const bool empty = line.trimmed().isEmpty();
        const QString mark = fence.match(line).captured(1);
        const bool indented = line.startsWith(u' ') || line.startsWith(u'\t');
        if (open.isEmpty() && !comment && !empty) {
            const bool isItem = item.match(line).hasMatch();
            const bool starts = closed || (!indented && !list && (!mark.isEmpty() || heading.match(line).hasMatch()));
            if (result.isEmpty() || (starts && !indented && !(list && isItem))) {
                result.append(Piece());
                list = isItem;
            }
            closed = !list && !indented && heading.match(line).hasMatch();
        }
        if (result.isEmpty()) {
            result.append(Piece());
        }
        result.last().source += text;
        if (!open.isEmpty()) {
            if (mark.startsWith(open) && line.trimmed() == mark) {
                open.clear();
                closed = !list;
            }
        } else if (!mark.isEmpty() && !comment) {
            open = mark;
        } else if (empty) {
            closed = closed || !comment;
        } else {
            comment = line.lastIndexOf("<!--"_L1) > line.lastIndexOf("-->"_L1) || (comment && !line.contains("-->"_L1));
            if (!comment && definition.match(line).hasMatch()) {
                definitions += text;
            }
        }
    }

    for (Piece &piece : result) {
        QTextDocument document;
        // the empty line, because a line at the very start would begin the front matter
        document.setHtml(toHtml(u'\n' + piece.source + u"\n\n"_s + definitions));
        piece.paragraphs = paragraphs(document);
        for (Paragraph &paragraph : piece.paragraphs) {
            // they go with the document
            paragraph.block = QTextBlock();
            paragraph.list = nullptr;
            paragraph.table = nullptr;
        }
    }
    return result;
}

// For each piece the first of the paragraphs that it still is, or -1
static QList<qsizetype> align(const QList<Piece> &pieces, const QList<Paragraph> &now)
{
    const auto fits = [&](qsizetype piece, qsizetype at) {
        const QList<Paragraph> &was = pieces[piece].paragraphs;
        const qsizetype end = at + was.size();
        if (was.isEmpty() || end > now.size() || !std::equal(was.begin(), was.end(), now.begin() + at)) {
            return false;
        }
        // not when something was added to the list, quote or code. Two in a row are only told apart by the source
        const auto apart = [&](qsizetype other, qsizetype edge, bool front) {
            if (edge < 0 || edge >= now.size() || !now[front ? at : end - 1].belongsTo(now[edge])) {
                return true;
            }
            if (other < 0 || other >= pieces.size() || pieces[other].paragraphs.isEmpty()) {
                return false;
            }
            return now[edge] == (front ? pieces[other].paragraphs.last() : pieces[other].paragraphs.first());
        };
        return apart(piece - 1, at - 1, true) && apart(piece + 1, end, false);
    };

    QList<qsizetype> result(pieces.size(), -1);
    qsizetype first = 0;
    qsizetype start = 0;
    for (; first < pieces.size(); ++first) {
        const bool hidden = pieces[first].paragraphs.isEmpty();
        if (!hidden && !fits(first, start)) {
            break;
        }
        if (!hidden) {
            result[first] = start;
            start += pieces[first].paragraphs.size();
        }
    }
    qsizetype last = pieces.size();
    qsizetype end = now.size();
    for (; last > first; --last) {
        const qsizetype size = pieces[last - 1].paragraphs.size();
        if (size && (end - size < start || !fits(last - 1, end - size))) {
            break;
        }
        if (size) {
            end -= size;
            result[last - 1] = end;
        }
    }

    // in between, as many paragraphs as possible
    const qsizetype rows = last - first;
    const qsizetype columns = end - start + 1;
    QList<int> kept((rows + 1) * columns, 0);
    const auto at = [&](qsizetype row, qsizetype column) -> int & {
        return kept[row * columns + column];
    };
    const auto fitsHere = [&](qsizetype row, qsizetype column) {
        return column + pieces[first + row].paragraphs.size() < columns && fits(first + row, start + column);
    };
    for (qsizetype row = rows - 1; row >= 0; --row) {
        for (qsizetype column = columns - 1; column >= 0; --column) {
            int best = at(row + 1, column);
            if (column + 1 < columns) {
                best = std::max(best, at(row, column + 1));
            }
            if (fitsHere(row, column)) {
                const qsizetype size = pieces[first + row].paragraphs.size();
                best = std::max(best, int(size) + at(row + 1, column + size));
            }
            at(row, column) = best;
        }
    }
    for (qsizetype row = 0, column = 0; row < rows && column < columns;) {
        if (at(row, column) == at(row + 1, column)) {
            ++row;
        } else if (column + 1 < columns && at(row, column) == at(row, column + 1)) {
            ++column;
        } else {
            result[first + row] = start + column;
            column += pieces[first + row].paragraphs.size();
            ++row;
        }
    }
    return result;
}

// A piece can look different on its own than in the whole document. Those become one with what is around them
static QList<Piece> settled(const QList<Piece> &pieces, const QList<Paragraph> &whole)
{
    const QList<qsizetype> places = align(pieces, whole);
    QList<Piece> result;
    qsizetype done = 0;
    for (qsizetype i = 0; i <= pieces.size();) {
        if (i < pieces.size() && (places[i] == done || pieces[i].paragraphs.isEmpty())) {
            result.append(pieces[i]);
            done += pieces[i].paragraphs.size();
            ++i;
            continue;
        }
        Piece piece;
        for (; i < pieces.size() && places[i] < 0; ++i) {
            piece.source += pieces[i].source;
        }
        const qsizetype end = i < pieces.size() ? places[i] : whole.size();
        if (piece.source.isEmpty() && done < end && !result.isEmpty()) {
            piece = result.takeLast();
        }
        piece.paragraphs += whole.sliced(done, end - done);
        done = end;
        if (!piece.source.isEmpty()) {
            result.append(piece);
        }
        if (i == pieces.size()) {
            break;
        }
    }
    return result;
}

static QString escaped(const QString &text, qsizetype start, bool all, bool cell)
{
    static const QRegularExpression entity(u"\\G&#?\\w+;"_s);
    static const QRegularExpression link(u"\\G\\[[^\\]]*\\][(\\[:]"_s);
    static const QRegularExpression mark(u"^\\s*(?:#{1,6}(?=\\s|$)|[-+*](?=\\s|$)|\\d{1,9}(?=[.)](?:\\s|$))|>|[-=~]{2})"_s);
    QString result;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text[i];
        const QChar before = i > 0 ? text[i - 1] : QChar(u' ');
        const QChar after = i + 1 < text.size() ? text[i + 1] : QChar(u' ');
        bool escape = false;
        switch (c.unicode()) {
        case u'\\':
            escape = after.isPunct() || after.isSymbol();
            break;
        case u'`':
            escape = true;
            break;
        case u'*':
            escape = !before.isSpace() || !after.isSpace();
            break;
        case u'_':
            escape = (!before.isSpace() || !after.isSpace()) && !(before.isLetterOrNumber() && after.isLetterOrNumber());
            break;
        case u'~':
            escape = before == c || after == c;
            break;
        case u'<':
            escape = after.isLetter() || QStringView(u"/!?").contains(after);
            break;
        case u'&':
            escape = entity.match(text, i).hasMatch();
            break;
        case u'[':
            escape = link.match(text, i).hasMatch();
            break;
        case u'|':
            escape = cell;
            break;
        case 0x2028:
            result += "\\\n"_L1;
            continue;
        }
        if (escape || (all && QStringView(u"\\`*_~<>&[]#").contains(c))) {
            result += u'\\';
        }
        result += c;
    }
    if (start == 0 && !cell) {
        if (const auto match = mark.match(result); match.hasMatch()) {
            const bool number = match.captured().back().isDigit();
            result.insert(number ? match.capturedEnd() : match.capturedEnd() - match.captured().trimmed().size(), u'\\');
        }
    }
    return result;
}

static QString inCode(const QString &text)
{
    QString ticks = u"`"_s;
    while (text.contains(ticks)) {
        ticks += u'`';
    }
    const QString gap = ticks.size() > 1 ? u" "_s : QString();
    return ticks + gap + text + gap + ticks;
}

struct Run {
    QString text;
    QTextCharFormat format;
    qsizetype start;
};

// The runs with the marks of one style after the other around those that have it, from links down to code
static QString styled(const QList<Run> &runs, int style, bool all, bool title, bool cell)
{
    enum { Link, StrikeOut, Bold, Italic, Underline, Plain };
    const auto value = [&](const Run &run) -> QString {
        const QTextCharFormat &format = run.format;
        switch (style) {
        case Link:
            return format.isAnchor() && !format.isImageFormat() ? format.anchorHref() : QString();
        case StrikeOut:
            return format.fontStrikeOut() ? u"~~"_s : QString();
        case Bold:
            return format.fontWeight() >= QFont::DemiBold && !title ? u"**"_s : QString();
        case Italic:
            return format.fontItalic() ? u"*"_s : QString();
        default:
            return format.fontUnderline() && !format.isAnchor() ? u"_"_s : QString();
        }
    };
    QString result;
    for (qsizetype i = 0; i < runs.size();) {
        if (style == Plain) {
            const auto &[text, format, start] = runs[i++];
            if (format.isImageFormat()) {
                const QTextImageFormat image = format.toImageFormat();
                const QString caption = image.property(QTextFormat::ImageTitle).toString();
                result += u"![%1](%2%3)"_s.arg(image.property(QTextFormat::ImageAltText).toString(), image.name(), caption.isEmpty() ? QString() : u" \"%1\""_s.arg(caption));
            } else {
                result += isCode(format) && !text.trimmed().isEmpty() ? inCode(text) : escaped(text, start, all, cell);
            }
            continue;
        }
        const QString mark = value(runs[i]);
        QList<Run> same;
        for (; i < runs.size() && value(runs[i]) == mark; ++i) {
            same << runs[i];
        }
        const QString inside = styled(same, style + 1, all, title, cell);
        const QString text = inside.trimmed();
        if (mark.isEmpty() || text.isEmpty()) {
            result += inside;
            continue;
        }
        // no style begins or ends with a space
        const qsizetype start = inside.indexOf(text);
        result += inside.left(start);
        if (style != Link) {
            result += mark + text + mark;
        } else if (same.size() == 1 && same.first().text == mark && mark.contains("://"_L1)) {
            result += u'<' + mark + u'>';
        } else {
            static const QRegularExpression odd(u"[\\s()]"_s);
            result += u'[' + text + (mark.contains(odd) ? "](<%1>)"_L1 : "](%1)"_L1).arg(mark);
        }
        result += inside.mid(start + text.size());
    }
    return result;
}

static QString line(const QTextBlock &block, bool all, bool title = false, bool cell = false)
{
    QList<Run> runs;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        // code in two pieces would be two codes
        if (!runs.isEmpty() && isCode(runs.last().format) && isCode(fragment.charFormat()) && runs.last().format.anchorHref() == fragment.charFormat().anchorHref()
            && !fragment.charFormat().isImageFormat()) {
            runs.last().text += fragment.text();
        } else {
            runs.append({fragment.text(), fragment.charFormat(), fragment.position() - block.position()});
        }
    }
    return styled(runs, 0, all, title, cell).trimmed();
}

static QString table(const QTextTable *table, bool all)
{
    QString result;
    for (int row = 0; row < table->rows(); ++row) {
        QString under;
        for (int column = 0; column < table->columns(); ++column) {
            const QTextBlock block = table->cellAt(row, column).firstCursorPosition().block();
            const Qt::Alignment alignment = block.blockFormat().alignment();
            result += "| "_L1 + line(block, all, row == 0, true) + u' ';
            under += alignment & Qt::AlignRight ? "| --: "_L1 : alignment & Qt::AlignHCenter ? "| :-: "_L1 : "| --- "_L1;
        }
        result += "|\n"_L1;
        if (row == 0) {
            result += under + "|\n"_L1;
        }
    }
    return result;
}

// What was in the source, for what the editor doesn't know
struct Habits {
    QStringList languages;
    QString bullet;
};

static QString written(const QList<Paragraph> &all, qsizetype from, qsizetype to, Habits habits, bool careful)
{
    qsizetype codes = 0;
    for (qsizetype i = from; i < to; ++i) {
        codes += all[i].code && (i == from || !all[i - 1].code);
    }
    if (codes != habits.languages.size()) {
        habits.languages.clear();
    }

    QString result;
    QList<int> widths; // of the marks of the lists that this is in
    QHash<int, QTextList *> lists; // the last one of each depth
    QString bullet = habits.bullet.isEmpty() ? u"-"_s : habits.bullet;
    bool second = false;
    const auto shifted = [](QString text, qsizetype by, bool first) {
        const QString space(by, u' ');
        text.replace(u'\n', u'\n' + space);
        return first ? space + text : text;
    };
    for (qsizetype i = from; i < to; ++i) {
        const Paragraph &paragraph = all[i];
        const Paragraph *previous = i > from ? &all[i - 1] : nullptr;
        if (paragraph.list) {
            const QTextListFormat format = paragraph.list->format();
            const int depth = std::clamp(format.indent(), 1, int(widths.size()) + 1);
            widths.resize(depth - 1);
            const auto known = lists.constFind(depth);
            const bool ordered = format.style() <= QTextListFormat::ListDecimal;
            if (previous && previous->list && known != lists.constEnd() && *known != paragraph.list && previous->list->format().indent() >= depth) {
                result += u'\n';
                // two lists in a row are only two if their marks differ
                if (ordered && (*known)->format().style() <= QTextListFormat::ListDecimal) {
                    second = !second;
                } else if (!ordered && (*known)->format().style() > QTextListFormat::ListDecimal) {
                    bullet = bullet == "-"_L1 ? u"*"_s : u"-"_s;
                }
            }
            lists.removeIf([depth](const auto &it) {
                return it.key() > depth;
            });
            lists[depth] = paragraph.list;
            QString mark = bullet + u' ';
            if (ordered) {
                mark = QString::number(format.start() + paragraph.list->itemNumber(paragraph.block)) + (second ? ") "_L1 : ". "_L1);
            }
            int width = 0;
            for (const int other : std::as_const(widths)) {
                width += other;
            }
            widths << int(mark.size());
            switch (paragraph.block.blockFormat().marker()) {
            case QTextBlockFormat::MarkerType::Unchecked:
                mark += "[ ] "_L1;
                break;
            case QTextBlockFormat::MarkerType::Checked:
                mark += "[x] "_L1;
                break;
            default:
                break;
            }
            if (previous && !previous->list) {
                result += u'\n';
            }
            result += QString(width, u' ') + mark + shifted(line(paragraph.block, careful), width + widths.last(), false) + u'\n';
            continue;
        }

        // a second paragraph or the code of a list's item stands below its text
        int width = 0;
        widths.resize(std::min(int(widths.size()), paragraph.indent));
        for (const int other : std::as_const(widths)) {
            width += other;
        }
        const QString quote = u"> "_s.repeated(paragraph.quote);
        if (previous) {
            result += paragraph.quote && previous->quote ? u"> "_s.repeated(std::min(paragraph.quote, previous->quote)).trimmed() + u'\n' : u"\n"_s;
        }
        QString text;
        if (paragraph.code) {
            QStringList lines;
            for (; i < to && all[i].code; ++i) {
                lines << all[i].block.text();
            }
            --i;
            text = lines.join(u'\n');
            QString fence = u"```"_s;
            while (text.contains(fence)) {
                fence += u'`';
            }
            text = fence + (habits.languages.isEmpty() ? QString() : habits.languages.takeFirst()) + u'\n' + text + u'\n' + fence;
        } else if (paragraph.table) {
            while (i + 1 < to && all[i + 1].table == paragraph.table) {
                ++i;
            }
            text = table(paragraph.table, careful).trimmed();
        } else if (paragraph.rule) {
            text = u"***"_s;
        } else if (const int level = paragraph.block.blockFormat().headingLevel()) {
            text = QString(level, u'#') + u' ' + line(paragraph.block, careful, true);
        } else {
            text = line(paragraph.block, careful);
        }
        if (paragraph.quote) {
            text = quote + text.replace(u'\n', u'\n' + quote);
        }
        result += shifted(text, width, true) + u'\n';
    }
    return result;
}

QString toHtml(const QString &markdown)
{
    QTextDocument document;
    document.setMarkdown(markdown);
    // Links come in the colour of the scheme, which is too pale on paper in a dark one
    QList<QPair<int, int>> links;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            if (const QTextFragment fragment = it.fragment(); fragment.charFormat().isAnchor()) {
                links.append({fragment.position(), fragment.position() + fragment.length()});
            }
        }
    }
    QTextCharFormat format;
    format.setForeground(QColor(0x3b, 0x6f, 0xd4));
    for (const auto &[start, end] : std::as_const(links)) {
        QTextCursor cursor(&document);
        cursor.setPosition(start);
        cursor.setPosition(end, QTextCursor::KeepAnchor);
        cursor.mergeCharFormat(format);
    }
    return document.toHtml();
}

// The text of `now`, with the source of every piece that is still the same
static QString composed(const QList<Paragraph> &now, const QList<Piece> &old, const QString &head, bool careful)
{
    const QList<qsizetype> places = align(old, now);
    QString result = head;
    qsizetype done = 0;
    qsizetype copied = -1; // the last piece in the result as it was
    const auto add = [&result](const QString &text) {
        if (!result.isEmpty() && !result.endsWith("\n\n"_L1)) {
            result += result.endsWith(u'\n') ? "\n"_L1 : "\n\n"_L1;
        }
        result += text;
    };
    const auto write = [&](qsizetype end, const Habits &habits) {
        if (done < end) {
            copied = -1;
            add(written(now, done, end, habits, careful));
            done = end;
        }
    };

    // the first and the last line of a code block
    static const QRegularExpression fence(u"^[ \\t]*(?:`{3,}|~{3,})(.*)$"_s, QRegularExpression::MultilineOption);
    static const QRegularExpression bullet(u"^([-+*])\\s"_s);
    for (qsizetype i = 0; i < old.size();) {
        if (old[i].paragraphs.isEmpty() || (places[i] >= 0 && places[i] == done)) {
            // as it was after the piece before it, which may be without an empty line
            if (i > 0 && copied == i - 1) {
                result += old[i].source;
            } else {
                add(old[i].source);
            }
            done += old[i].paragraphs.size();
            copied = i++;
            continue;
        }
        Habits habits;
        QStringList hidden;
        for (; i < old.size() && places[i] < 0; ++i) {
            if (old[i].paragraphs.isEmpty()) {
                hidden << old[i].source;
                continue;
            }
            if (habits.bullet.isEmpty()) {
                habits.bullet = bullet.match(old[i].source).captured(1);
            }
            bool opens = true;
            for (const auto &match : fence.globalMatch(old[i].source)) {
                if (opens) {
                    habits.languages << match.captured(1);
                }
                opens = !opens;
            }
        }
        write(i < old.size() ? places[i] : now.size(), habits);
        for (const QString &text : std::as_const(hidden)) {
            add(text);
        }
    }
    write(now.size(), {});
    return result;
}

QString fromHtml(const QString &html, const QString &source)
{
    QTextDocument document;
    document.setHtml(html);
    simplify(document);
    const QList<Paragraph> now = paragraphs(document);
    QTextDocument before;
    before.setHtml(toHtml(source));
    const QList<Paragraph> was = paragraphs(before);
    if (was == now) {
        return source;
    }

    const QString head = frontMatter(source);
    if (now.isEmpty()) {
        return head;
    }
    const QList<Piece> old = settled(pieces(source.mid(head.size())), was);
    const auto reads = [&now](const QString &markdown) {
        QTextDocument document;
        document.setHtml(toHtml(markdown));
        return paragraphs(document) == now;
    };
    const QString result = composed(now, old, head, false);
    if (reads(result)) {
        return result;
    }
    // with more backslashes than it usually needs, or without what was around it
    for (const QString &other : {composed(now, old, head, true), composed(now, {}, head, true)}) {
        if (reads(other)) {
            return other;
        }
    }
    return result;
}
}
