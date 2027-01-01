/*
    SPDX-FileCopyrightText: 2015 Bernhard Friedreich <friesoft@gmail.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QProcess>
#include <qqmlregistration.h>

class Command : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE void run(const QString &command)
    {
        QStringList arguments = QProcess::splitCommand(command);
        if (!arguments.isEmpty()) {
            const QString program = arguments.takeFirst();
            QProcess::startDetached(program, arguments);
        }
    }
};
