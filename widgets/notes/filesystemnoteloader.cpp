/*
 * SPDX-FileCopyrightText: 2014 David Edmundson <david@davidedmundson.co.uk>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 */

#include "filesystemnoteloader.h"

#include "note.h"

#include <QDebug>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QUuid>

#include <KDirWatch>
#include <KIO/CopyJob>

class FileNote : public Note
{
    Q_OBJECT
public:
    FileNote(const QString &path, const QString &id, const QString &localPath = QString());
    void load();
    void save(const QString &text) override;

private:
    void fileSystemChanged(const QString &path);
    QString toNoteText(const QString &contents) const;
    QString toFileContents(const QString &text) const;
    QString m_path;
    QString m_localPath;
    bool m_plainText = false;
    bool m_markdown = false;
    KDirWatch *m_watcher;
};

FileSystemNoteLoader::FileSystemNoteLoader()
{
    const QString genericDataLocation = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const QString suffix = QStringLiteral("plasma_notes");
    QDir(genericDataLocation).mkdir(suffix);
    m_notesDir.setPath(genericDataLocation + QDir::separator() + suffix);
}

QStringList FileSystemNoteLoader::allNoteIds()
{
    return m_notesDir.entryList(QStringList{QStringLiteral("*.txt")});
}

void FileSystemNoteLoader::deleteNoteResources(const QString &id)
{
    const QUrl url = QUrl::fromLocalFile(m_notesDir.absoluteFilePath(id));
    KIO::Job *job = KIO::trash(url);
    if (!job->exec()) {
        m_notesDir.remove(id);
    }
    m_idToApplet.remove(id);
}

Note *FileSystemNoteLoader::loadNote(const QString &id, uint appletId, const QString &syncPath)
{
    QString idToUse = id;

    if (idToUse.isEmpty()) {
        idToUse = QUuid::createUuid().toString().mid(1, 34);
        m_idToApplet.insert(idToUse, appletId);
    } else {
        if (m_idToApplet.contains(id)) {
            uint existingApplet = m_idToApplet.value(id);
            if (existingApplet != appletId) {
                // If two applets are using the same note id, which can
                // happen if e.g. the panel is cloned, we copy the
                // note file to a new id and assign one file per applet.
                // This avoids having different applets using the same
                // file.
                idToUse = QUuid::createUuid().toString().mid(1, 34);
                QFile::copy(m_notesDir.absoluteFilePath(id), m_notesDir.absoluteFilePath(idToUse));
                m_idToApplet.insert(idToUse, appletId);
            }
        } else {
            m_idToApplet.insert(idToUse, appletId);
        }
    }

    if (!syncPath.isEmpty()) {
        FileNote *note = new FileNote(syncPath, idToUse, m_notesDir.absoluteFilePath(idToUse));
        // Start an empty or new sync file with what the note had so far
        QFile localFile(m_notesDir.absoluteFilePath(idToUse));
        if (QFileInfo(syncPath).size() == 0 && localFile.open(QIODevice::ReadOnly)) {
            note->save(QString::fromUtf8(localFile.readAll()));
        }
        return note;
    }

    return new FileNote(m_notesDir.absoluteFilePath(idToUse), idToUse);
}

FileNote::FileNote(const QString &path, const QString &id, const QString &localPath)
    : Note(id)
    , m_path(path)
    , m_localPath(localPath)
    , m_plainText(!localPath.isEmpty())
    , m_markdown(!localPath.isEmpty() && path.endsWith(QLatin1String(".md"), Qt::CaseInsensitive))
    , m_watcher(new KDirWatch(this))
{
    m_watcher->addFile(path);

    connect(m_watcher, &KDirWatch::created, this, &FileNote::fileSystemChanged);
    connect(m_watcher, &KDirWatch::dirty, this, &FileNote::fileSystemChanged);

    load();
}

void FileNote::load()
{
    QFile file(m_path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(file.readAll());
        // A sync file is usually plain text or Markdown shared with other programs, keep it that way
        m_plainText = !m_localPath.isEmpty() && (m_markdown || !Qt::mightBeRichText(text));
        setNoteText(toNoteText(text));
    }
}

QString FileNote::toNoteText(const QString &contents) const
{
    if (m_markdown) {
        QTextDocument document;
        document.setMarkdown(contents);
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
    return m_plainText ? QTextDocumentFragment::fromPlainText(contents).toHtml() : contents;
}

QString FileNote::toFileContents(const QString &text) const
{
    if (m_markdown) {
        QTextDocument document;
        document.setHtml(text);
        return document.toMarkdown();
    }
    return m_plainText ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
}

void FileNote::save(const QString &text)
{
    const QString contents = toFileContents(text);
    const QString newNoteText = toNoteText(contents);
    if (newNoteText == noteText()) {
        return;
    }

    m_watcher->removeFile(m_path);

    QFile file(m_path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(contents.toUtf8());
    } else {
        qWarning() << "Could not write notes to file" << m_path;
        // Keep the note in its own file so nothing typed is lost
        QFile localFile(m_localPath);
        if (!m_localPath.isEmpty() && localFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            localFile.write(newNoteText.toUtf8());
        }
    }
    setNoteText(newNoteText);

    m_watcher->addFile(m_path);
}

void FileNote::fileSystemChanged(const QString &path)
{
    if (path == m_path) {
        load();
    }
}

#include "filesystemnoteloader.moc"
