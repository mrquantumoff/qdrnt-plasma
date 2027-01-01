/*
 * SPDX-FileCopyrightText: 2014 David Edmundson <david@davidedmundson.co.uk>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 */

#ifndef NOTE_H
#define NOTE_H

#include <QObject>
#include <qqmlregistration.h>

class Note : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Create through NoteManager")
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString noteText READ noteText NOTIFY noteTextChanged)
    // the text was changed in the plasmoid and not saved yet
    Q_PROPERTY(bool edited READ isEdited WRITE setEdited NOTIFY editedChanged)
    // the file that got the text this note could not have as well, after a change in two places
    Q_PROPERTY(QString otherVersion READ otherVersion NOTIFY otherVersionChanged)

public:
    explicit Note(const QString &id);
    QString id() const;

    // what's in the plasmoid
    // backends save this and write into storedText
    QString noteText() const;
    void setNoteText(const QString &text);

    bool isEdited() const;
    virtual void setEdited(bool edited);

    QString otherVersion() const;
    void setOtherVersion(const QString &path);
    Q_INVOKABLE void forgetOtherVersion();

public Q_SLOTS:
    virtual void save(const QString &text) = 0;

    // FUTURE
    //     status  None, Ready, Loading, Error

Q_SIGNALS:
    void noteTextChanged();
    void editedChanged();
    void otherVersionChanged();

private:
    const QString m_id;
    QString m_noteText;
    bool m_edited = false;
    QString m_otherVersion;
};

#endif // NOTE_H
