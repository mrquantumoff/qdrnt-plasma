/*
 * SPDX-FileCopyrightText: 2014 David Edmundson <david@davidedmundson.co.uk>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 */

#include "filesystemnoteloader.h"

#include "markdown.h"
#include "note.h"

#include <QDateTime>
#include <QDebug>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocumentFragment>
#include <QUuid>

#include <optional>

#include <KDirWatch>
#include <KIO/CopyJob>

// A note in a file of its own, which has what the editor has: HTML. Or one that is synced: then the text is in the
// sync file, and its own file is a copy of it, for when sync is turned off or the sync file can't be reached.
class FileNote : public Note
{
    Q_OBJECT
public:
    FileNote(const QString &path, const QString &id, const QString &localPath = QString());
    void save(const QString &text) override;
    void setEdited(bool edited) override;

    static QString recordPath(const QString &localPath);

private:
    void load();
    void loadSynced();
    void fileSystemChanged(const QString &path);
    QString toNoteText(const QString &contents) const;
    QByteArray toFileContents(const QString &text) const;
    bool write(const QString &text);
    bool setAside(const QByteArray &contents);
    void setContents(const QByteArray &contents);
    void keepCopy(const QString &text);

    const QString m_path;
    const QString m_localPath;
    const bool m_synced;
    const bool m_markdown;
    bool m_plainText;
    //* what the file had when it was last read or written
    QByteArray m_contents;
    //* the copy has changes that the sync file hasn't
    bool m_pending = false;
    KDirWatch *m_watcher;
};

static std::optional<QByteArray> read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? std::optional(file.readAll()) : std::nullopt;
}

static bool writeFile(const QString &path, const QByteArray &contents)
{
    QSaveFile file(path);
    file.setDirectWriteFallback(true);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size() && file.commit();
}

static QString plain(const QString &html)
{
    return QTextDocumentFragment::fromHtml(html).toPlainText();
}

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
    QFile::remove(FileNote::recordPath(m_notesDir.absoluteFilePath(id)));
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
                const QString from = m_notesDir.absoluteFilePath(id);
                const QString to = m_notesDir.absoluteFilePath(idToUse);
                QFile::copy(from, to);
                QFile::copy(FileNote::recordPath(from), FileNote::recordPath(to));
                m_idToApplet.insert(idToUse, appletId);
            }
        } else {
            m_idToApplet.insert(idToUse, appletId);
        }
    }

    const QString localPath = m_notesDir.absoluteFilePath(idToUse);
    if (!syncPath.isEmpty()) {
        return new FileNote(syncPath, idToUse, localPath);
    }
    QFile::remove(FileNote::recordPath(localPath));
    return new FileNote(localPath, idToUse);
}

FileNote::FileNote(const QString &path, const QString &id, const QString &localPath)
    : Note(id)
    , m_path(path)
    , m_localPath(localPath)
    , m_synced(!localPath.isEmpty())
    , m_markdown(m_synced && path.endsWith(QLatin1String(".md"), Qt::CaseInsensitive))
    , m_plainText(m_synced && !m_markdown)
    , m_watcher(new KDirWatch(this))
{
    if (m_synced) {
        const QSettings record(recordPath(m_localPath), QSettings::IniFormat);
        const QString own = QString::fromUtf8(read(m_localPath).value_or(QByteArray()));
        const bool hasText = !plain(own).trimmed().isEmpty();
        if (record.value("File").toString() == m_path) {
            setContents(record.value("Contents").toByteArray());
            m_pending = record.value("Pending").toBool();
            setNoteText(own);
        } else if (const auto there = read(m_path); !there || there->isEmpty()) {
            // a new file starts with what the note had so far
            m_pending = hasText;
            setNoteText(own);
        } else if (hasText && (record.value("File").toString().isEmpty() || record.value("Pending").toBool()) && plain(own) != plain(toNoteText(QString::fromUtf8(*there)))) {
            // the file goes first, but no other one has what was in this note
            if (!setAside(toFileContents(own))) {
                qWarning() << "Could not keep the text that the note had before" << m_path;
                QFile::copy(m_localPath, m_localPath + QStringLiteral(".before-sync"));
            }
        }
    }

    m_watcher->addFile(path);

    connect(m_watcher, &KDirWatch::created, this, &FileNote::fileSystemChanged);
    connect(m_watcher, &KDirWatch::dirty, this, &FileNote::fileSystemChanged);

    load();
}

QString FileNote::recordPath(const QString &localPath)
{
    return localPath + QStringLiteral(".sync");
}

void FileNote::load()
{
    // save() compares what is in the file now with what was in it before the text was changed
    if (isEdited()) {
        return;
    }
    if (m_synced) {
        loadSynced();
    } else if (const auto contents = read(m_path)) {
        setNoteText(QString::fromUtf8(*contents));
    }
}

void FileNote::loadSynced()
{
    const auto contents = read(m_path);
    if (m_pending) {
        if (!contents || contents->isEmpty() || *contents == m_contents) {
            write(noteText());
            return;
        }
        if (!setAside(toFileContents(noteText()))) {
            return;
        }
        m_pending = false;
    } else if (!contents || (*contents == m_contents && !noteText().isEmpty())) {
        // without the file, the copy is still there to read
        return;
    }

    setContents(*contents);
    const QString noteText = toNoteText(QString::fromUtf8(m_contents));
    keepCopy(noteText);
    setNoteText(noteText);
}

void FileNote::setContents(const QByteArray &contents)
{
    m_contents = contents;
    // A sync file is usually plain text or Markdown shared with other programs, keep it that way
    m_plainText = !m_markdown && !Qt::mightBeRichText(QString::fromUtf8(contents));
}

QString FileNote::toNoteText(const QString &contents) const
{
    if (m_markdown) {
        return Markdown::toHtml(QString(contents).replace(QLatin1String("\r\n"), QLatin1String("\n")));
    }
    return m_plainText ? QTextDocumentFragment::fromPlainText(contents).toHtml() : contents;
}

QByteArray FileNote::toFileContents(const QString &text) const
{
    if (!m_markdown && !m_plainText) {
        return text.toUtf8();
    }
    QString old = QString::fromUtf8(m_contents);
    const bool windows = old.contains(QLatin1String("\r\n"));
    old.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    QString contents = m_markdown ? Markdown::fromHtml(text, old) : plain(text);
    if (windows) {
        contents.replace(QLatin1Char('\n'), QLatin1String("\r\n"));
    }
    return contents.toUtf8();
}

void FileNote::save(const QString &text)
{
    if (text == noteText()) {
        return;
    }
    if (!m_synced) {
        write(text);
        return;
    }

    const auto now = read(m_path);
    const QByteArray contents = toFileContents(text);
    if (contents == m_contents && !m_pending) {
        // nothing that the file can have
        keepCopy(text);
        setNoteText(text);
        return;
    }
    if (now && *now != m_contents && *now != contents && !now->trimmed().isEmpty() && !setAside(*now)) {
        m_pending = true;
        keepCopy(text);
        setNoteText(text);
        return;
    }
    write(text);
}

// Takes the text as it is in the editor, which keeps its undo history then
bool FileNote::write(const QString &text)
{
    const QByteArray contents = m_synced ? toFileContents(text) : text.toUtf8();
    const bool written = writeFile(m_path, contents);
    if (written) {
        m_contents = contents;
    } else {
        qWarning() << "Could not write notes to file" << m_path;
    }
    if (m_synced) {
        m_pending = !written;
        keepCopy(text);
    }
    setNoteText(text);
    return written;
}

// Another file next to the sync file, so that it gets to the other computers as well
bool FileNote::setAside(const QByteArray &contents)
{
    const QFileInfo info(m_path);
    const QString suffix = info.suffix().isEmpty() ? QString() : QLatin1Char('.') + info.suffix();
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH.mm.ss"));
    QString path;
    int count = 1;
    do {
        path = info.dir().filePath(QStringLiteral("%1 (other version %2%3)%4").arg(info.completeBaseName(), time, count > 1 ? QStringLiteral(" %1").arg(count) : QString(), suffix));
        ++count;
    } while (QFileInfo::exists(path));
    if (!writeFile(path, contents)) {
        return false;
    }
    setOtherVersion(path);
    return true;
}

void FileNote::keepCopy(const QString &text)
{
    if (!writeFile(m_localPath, text.toUtf8())) {
        qWarning() << "Could not write" << m_localPath;
    }
    QSettings record(recordPath(m_localPath), QSettings::IniFormat);
    record.setValue("File", m_path);
    record.setValue("Contents", m_contents);
    record.setValue("Pending", m_pending);
}

void FileNote::setEdited(bool edited)
{
    Note::setEdited(edited);
    if (m_synced) {
        load();
    }
}

void FileNote::fileSystemChanged(const QString &path)
{
    if (path == m_path) {
        load();
    }
}

#include "filesystemnoteloader.moc"
