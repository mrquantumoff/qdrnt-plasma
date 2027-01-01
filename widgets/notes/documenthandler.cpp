/*
    This file is part of the Qt Quick Controls module of the Qt Toolkit.
    SPDX-FileCopyrightText: 2013 Digia Plc and /or its subsidiary(-ies) <http://www.qt-project.org/legal>

    SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * This file was imported from Qt into Plasma
 * I expect this to become public API at some point
 * at which point we should delete this
 */

#include "documenthandler.h"

#include <QClipboard>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextList>

#include <KTextToHTML>

#include <array>
#include <functional>

using namespace Qt::StringLiterals;

DocumentHandler::DocumentHandler()
    : m_target(nullptr)
    , m_doc(nullptr)
    , m_cursorPosition(-1)
    , m_selectionStart(0)
    , m_selectionEnd(0)
{
}

void DocumentHandler::setTarget(QQuickItem *target)
{
    if (m_doc) {
        disconnect(m_doc, nullptr, this, nullptr);
    }
    m_doc = nullptr;
    m_target = target;
    if (!m_target) {
        return;
    }

    QVariant doc = m_target->property("textDocument");
    if (doc.canConvert<QQuickTextDocument *>()) {
        QQuickTextDocument *qqdoc = doc.value<QQuickTextDocument *>();
        if (qqdoc) {
            m_doc = qqdoc->textDocument();
        }
    }
    if (m_doc) {
        connect(m_doc, &QTextDocument::contentsChange, this, [this](int position, int charsRemoved, int charsAdded) {
            m_insertedEnd = charsAdded > charsRemoved ? position + charsAdded : -1;
        });
    }
    Q_EMIT targetChanged();
}

QString DocumentHandler::documentTitle() const
{
    return m_documentTitle;
}

void DocumentHandler::setDocumentTitle(QString arg)
{
    if (m_documentTitle != arg) {
        m_documentTitle = arg;
        Q_EMIT documentTitleChanged();
    }
}

void DocumentHandler::pasteWithoutFormatting()
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return;
    }

    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        return;
    }

    const QMimeData *mimeData = clipboard->mimeData();
    if (!mimeData) {
        return;
    }

    QString content = KTextToHTML::convertToHtml(mimeData->text(), KTextToHTML::Options(KTextToHTML::PreserveSpaces));

    if (content.endsWith("</a>"_L1, Qt::CaseInsensitive)) {
        content += " "_L1;
    }

    cursor.insertHtml(content);
}

void DocumentHandler::setText(const QString &arg)
{
    if (m_text != arg) {
        m_text = arg;
        Q_EMIT textChanged();
    }
}

QString DocumentHandler::text() const
{
    return m_text;
}

void DocumentHandler::setCursorPosition(int position)
{
    if (position == m_cursorPosition) {
        return;
    }

    m_cursorPosition = position;

    reset();
}

void DocumentHandler::reset()
{
    Q_EMIT fontFamilyChanged();
    Q_EMIT alignmentChanged();
    Q_EMIT boldChanged();
    Q_EMIT italicChanged();
    Q_EMIT underlineChanged();
    Q_EMIT strikeOutChanged();
    Q_EMIT fontSizeChanged();
    Q_EMIT textColorChanged();
}

QTextCursor DocumentHandler::textCursor() const
{
    if (!m_doc) {
        return QTextCursor();
    }
    QTextCursor cursor = QTextCursor(m_doc);
    if (m_selectionStart != m_selectionEnd) {
        cursor.setPosition(m_selectionStart);
        cursor.setPosition(m_selectionEnd, QTextCursor::KeepAnchor);
    } else {
        cursor.setPosition(m_cursorPosition);
    }
    return cursor;
}

void DocumentHandler::mergeFormatOnWordOrSelection(const QTextCharFormat &format)
{
    QTextCursor cursor = textCursor();
    if (!cursor.hasSelection()) {
        cursor.select(QTextCursor::WordUnderCursor);
    }
    cursor.mergeCharFormat(format);
}

void DocumentHandler::setSelectionStart(int position)
{
    m_selectionStart = position;
}

void DocumentHandler::setSelectionEnd(int position)
{
    m_selectionEnd = position;
}

void DocumentHandler::setAlignment(Qt::Alignment a)
{
    QTextBlockFormat fmt;
    fmt.setAlignment((Qt::Alignment)a);
    QTextCursor cursor = QTextCursor(m_doc);
    cursor.setPosition(m_selectionStart, QTextCursor::MoveAnchor);
    cursor.setPosition(m_selectionEnd, QTextCursor::KeepAnchor);
    cursor.mergeBlockFormat(fmt);
    Q_EMIT alignmentChanged();
}

Qt::Alignment DocumentHandler::alignment() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return Qt::AlignLeft;
    }
    return textCursor().blockFormat().alignment();
}

bool DocumentHandler::bold() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return false;
    }
    return textCursor().charFormat().fontWeight() == QFont::Bold;
}

bool DocumentHandler::italic() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return false;
    }
    return textCursor().charFormat().fontItalic();
}

bool DocumentHandler::underline() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return false;
    }
    return textCursor().charFormat().fontUnderline();
}

bool DocumentHandler::strikeOut() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return false;
    }
    return textCursor().charFormat().fontStrikeOut();
}

void DocumentHandler::setBold(bool arg)
{
    QTextCharFormat fmt;
    fmt.setFontWeight(arg ? QFont::Bold : QFont::Normal);
    mergeFormatOnWordOrSelection(fmt);
    Q_EMIT boldChanged();
}

void DocumentHandler::setItalic(bool arg)
{
    QTextCharFormat fmt;
    fmt.setFontItalic(arg);
    mergeFormatOnWordOrSelection(fmt);
    Q_EMIT italicChanged();
}

void DocumentHandler::setUnderline(bool arg)
{
    QTextCharFormat fmt;
    fmt.setFontUnderline(arg);
    mergeFormatOnWordOrSelection(fmt);
    Q_EMIT underlineChanged();
}

void DocumentHandler::setStrikeOut(bool arg)
{
    QTextCharFormat fmt;
    fmt.setFontStrikeOut(arg);
    mergeFormatOnWordOrSelection(fmt);
    Q_EMIT strikeOutChanged();
}

int DocumentHandler::fontSize() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return 0;
    }
    QTextCharFormat format = cursor.charFormat();
    return format.font().pointSize();
}

void DocumentHandler::setFontSize(int arg)
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return;
    }
    QTextCharFormat format;
    format.setFontPointSize(arg);
    mergeFormatOnWordOrSelection(format);
    // Also set the block char format, otherwise the old block font will stay and
    // end up taking effect if the user deletes all the text.
    cursor.mergeBlockCharFormat(format);

    Q_EMIT fontSizeChanged();
}

int DocumentHandler::defaultFontSize() const
{
    return m_doc ? m_doc->defaultFont().pointSize() : 0;
}

void DocumentHandler::setDefaultFontSize(int arg)
{
    if (!m_doc) {
        return;
    }

    auto font = m_doc->defaultFont();
    font.setPointSize(arg);
    m_doc->setDefaultFont(font);
    Q_EMIT defaultFontSizeChanged();
}

QColor DocumentHandler::textColor() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return QColor(Qt::black);
    }
    QTextCharFormat format = cursor.charFormat();
    return format.foreground().color();
}

void DocumentHandler::setTextColor(const QColor &c)
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return;
    }
    QTextCharFormat format;
    format.setForeground(QBrush(c));
    mergeFormatOnWordOrSelection(format);
    Q_EMIT textColorChanged();
}

QString DocumentHandler::fontFamily() const
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return QString();
    }
    QTextCharFormat format = cursor.charFormat();
    return format.font().family();
}

void DocumentHandler::setFontFamily(const QString &arg)
{
    QTextCursor cursor = textCursor();
    if (cursor.isNull()) {
        return;
    }
    QTextCharFormat format;
    format.setFontFamilies({arg});
    mergeFormatOnWordOrSelection(format);
    Q_EMIT fontFamilyChanged();
}

QStringList DocumentHandler::defaultFontSizes() const
{
    // uhm... this is quite ugly
    QStringList sizes;
    const QList<int> standardSizes = QFontDatabase::standardSizes();
    sizes.reserve(standardSizes.count());
    for (int size : standardSizes) {
        sizes.append(QString::number(size));
    }
    return sizes;
}

QString DocumentHandler::strip(const QString text)
{
    return QTextDocumentFragment::fromHtml(text).toPlainText();
}

QString DocumentHandler::stripAndSimplify(const QString text)
{
    QString myText = text;
    QString plainText = QTextDocumentFragment::fromHtml(myText).toPlainText();
    // Normalize all whitespace to increase the fuzziness of the match
    plainText = plainText.simplified();
    return plainText;
}

QString DocumentHandler::strippedClipboardText()
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        return QString();
    }

    return stripAndSimplify(clipboard->text());
}

bool DocumentHandler::endEmptyListItem()
{
    QTextCursor cursor = textCursor();
    QTextList *list = cursor.currentList();
    if (!list || cursor.hasSelection() || !cursor.block().text().isEmpty()) {
        return false;
    }
    cursor.beginEditBlock();
    list->remove(cursor.block());
    QTextBlockFormat blockFormat = cursor.blockFormat();
    blockFormat.setIndent(0);
    cursor.setBlockFormat(blockFormat);
    cursor.endEditBlock();
    return true;
}

void DocumentHandler::autoFormat()
{
    const int pendingPosition = std::exchange(m_pendingPosition, -1);
    if (!m_doc || !m_target) {
        return;
    }
    const int position = m_target->property("cursorPosition").toInt();
    // Only what was just typed, not deletions; in a list the change also covers the other items
    if (std::exchange(m_insertedEnd, -1) < position || position < 1) {
        return;
    }
    QTextCursor cursor(m_doc);
    cursor.setPosition(position);
    const QChar typed = m_doc->characterAt(position - 1);

    // A horizontal line has no text of its own, what is typed on it would not be saved
    if (QTextBlockFormat format = cursor.blockFormat(); cursor.block().length() > 1 && format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)) {
        format.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        cursor.joinPreviousEditBlock();
        cursor.setBlockFormat(format);
        cursor.endEditBlock();
    }

    if (typed == QChar::ParagraphSeparator) {
        QTextCharFormat charFormat = cursor.blockCharFormat();
        QTextBlockFormat blockFormat = cursor.blockFormat();
        if (pendingPosition == position - 1) {
            // New line right after Markdown formatting: start it unformatted
            charFormat = m_pendingFormat;
        } else if (blockFormat.headingLevel() > 0 && cursor.block().text().isEmpty()) {
            // New line after a heading: start a normal paragraph
            blockFormat.setHeadingLevel(0);
            charFormat.clearProperty(QTextFormat::FontSizeAdjustment);
            charFormat.setFontWeight(QFont::Normal);
        } else {
            return;
        }
        cursor.joinPreviousEditBlock();
        cursor.setBlockFormat(blockFormat);
        cursor.setBlockCharFormat(charFormat);
        cursor.endEditBlock();
        m_pendingPosition = position;
        m_pendingFormat = charFormat;
        return;
    }

    if (pendingPosition == position - 1) {
        // The text area gave the character the formatting before it, which was the Markdown formatting
        cursor.setPosition(pendingPosition, QTextCursor::KeepAnchor);
        cursor.joinPreviousEditBlock();
        cursor.setCharFormat(m_pendingFormat);
        cursor.endEditBlock();
        cursor.setPosition(position);
    }

    if (typed == QLatin1Char(' ')) {
        autoFormatBlock(cursor);
    } else {
        autoFormatInline(cursor, typed);
    }
}

bool DocumentHandler::autoFormatBlock(QTextCursor &cursor)
{
    if (cursor.blockFormat().headingLevel() > 0) {
        return false;
    }

    static const QRegularExpression heading(u"^(#{1,6}) $"_s);
    static const QRegularExpression bulletList(u"^[-*+] $"_s);
    static const QRegularExpression numberedList(u"^(\\d{1,9})[.)] $"_s);

    const QString marker = cursor.block().text().left(cursor.positionInBlock());
    QRegularExpressionMatch match;
    if (!cursor.currentList() && (match = heading.match(marker)).hasMatch()) {
        const int level = match.capturedLength(1);
        cursor.beginEditBlock();
        cursor.movePosition(QTextCursor::StartOfBlock, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
        QTextBlockFormat blockFormat;
        blockFormat.setHeadingLevel(level);
        cursor.mergeBlockFormat(blockFormat);
        // Same as QTextDocument::setMarkdown() and HTML headings
        QTextCharFormat charFormat;
        charFormat.setProperty(QTextFormat::FontSizeAdjustment, 4 - level);
        charFormat.setFontWeight(QFont::Bold);
        cursor.mergeBlockCharFormat(charFormat);
        cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cursor.mergeCharFormat(charFormat);
        cursor.endEditBlock();
        return true;
    }

    QTextListFormat listFormat;
    if (bulletList.match(marker).hasMatch()) {
        listFormat.setStyle(QTextListFormat::ListDisc);
    } else if ((match = numberedList.match(marker)).hasMatch()) {
        listFormat.setStyle(QTextListFormat::ListDecimal);
        listFormat.setStart(match.captured(1).toInt());
    } else {
        return false;
    }
    cursor.beginEditBlock();
    cursor.movePosition(QTextCursor::StartOfBlock, QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    // Typing the marker again on an item the list already continued to only removes it
    if (!cursor.currentList() || cursor.currentList()->format().style() != listFormat.style()) {
        cursor.createList(listFormat);
    }
    cursor.endEditBlock();
    return true;
}

bool DocumentHandler::autoFormatInline(QTextCursor &cursor, QChar typed)
{
    struct Rule {
        QChar delimiter;
        QRegularExpression pattern;
        std::function<void(QTextCharFormat &)> apply;
    };
    // Opening delimiter, then text that neither starts nor ends with a space, then the closing delimiter just typed
    static const std::array<Rule, 6> rules = {{
        {u'`',
         QRegularExpression(u"(?:^|[^`])(`)([^`]+)(`)$"_s),
         [](QTextCharFormat &format) {
             // The family really used, so that the note shows it again when loaded
             format.setFontFamilies({QFontInfo(QFontDatabase::systemFont(QFontDatabase::FixedFont)).family()});
             format.setFontFixedPitch(true);
         }},
        {u'~',
         QRegularExpression(u"(?:^|[^~])(~~)([^~\\s](?:[^~]*[^~\\s])?)(~~)$"_s),
         [](QTextCharFormat &format) {
             format.setFontStrikeOut(true);
         }},
        {u'*',
         QRegularExpression(u"(?:^|[^*])(\\*\\*)([^*\\s](?:[^*]*[^*\\s])?)(\\*\\*)$"_s),
         [](QTextCharFormat &format) {
             format.setFontWeight(QFont::Bold);
         }},
        {u'_',
         QRegularExpression(u"(?:^|\\W)(__)([^_\\s](?:[^_]*[^_\\s])?)(__)$"_s, QRegularExpression::UseUnicodePropertiesOption),
         [](QTextCharFormat &format) {
             format.setFontWeight(QFont::Bold);
         }},
        {u'*',
         QRegularExpression(u"(?:^|[^*])(\\*)([^*\\s](?:[^*]*[^*\\s])?)(\\*)$"_s),
         [](QTextCharFormat &format) {
             format.setFontItalic(true);
         }},
        {u'_',
         QRegularExpression(u"(?:^|\\W)(_)([^_\\s](?:[^_]*[^_\\s])?)(_)$"_s, QRegularExpression::UseUnicodePropertiesOption),
         [](QTextCharFormat &format) {
             format.setFontItalic(true);
         }},
    }};

    const QTextBlock block = cursor.block();
    const QString text = block.text().left(cursor.positionInBlock());
    for (const Rule &rule : rules) {
        if (rule.delimiter != typed) {
            continue;
        }
        const QRegularExpressionMatch match = rule.pattern.match(text);
        if (!match.hasMatch()) {
            continue;
        }
        const int openingStart = block.position() + match.capturedStart(1);
        const int delimiterLength = match.capturedLength(1);
        const int innerLength = match.capturedLength(2);

        // What the user was typing with before the closing delimiter, to go on with after it
        const QTextCharFormat plainFormat = cursor.charFormat();
        QTextCharFormat format;
        rule.apply(format);

        cursor.beginEditBlock();
        cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor, delimiterLength);
        cursor.removeSelectedText();
        cursor.setPosition(openingStart);
        cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, delimiterLength);
        cursor.removeSelectedText();
        cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, innerLength);
        cursor.mergeCharFormat(format);
        cursor.endEditBlock();

        m_pendingPosition = openingStart + innerLength;
        m_pendingFormat = plainFormat;
        return true;
    }
    return false;
}
