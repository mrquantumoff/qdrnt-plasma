/*
    SPDX-FileCopyrightText: 2015 Bernhard Friedreich <friesoft@gmail.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    property alias cfg_title: title.text
    property alias cfg_presets: presets.text
    property alias cfg_showTime: showTime.checked
    property alias cfg_showNotification: showNotification.checked
    property alias cfg_notificationText: notificationText.text
    property alias cfg_runCommand: runCommand.checked
    property alias cfg_command: command.text

    Kirigami.FormLayout {
        QQC2.TextField {
            id: title
            Kirigami.FormData.label: i18nc("@label:textbox", "Title:")
            placeholderText: i18nc("@title", "Timer")
        }

        QQC2.TextField {
            id: presets
            Kirigami.FormData.label: i18nc("@label:textbox", "Times to choose from, in minutes:")
            validator: RegularExpressionValidator {
                regularExpression: /[\d.,; ]*/
            }
        }

        QQC2.CheckBox {
            id: showTime
            Kirigami.FormData.label: i18nc("@label", "In a panel:")
            text: i18nc("@option:check", "Show the time")
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        RowLayout {
            Kirigami.FormData.label: i18nc("@label", "When the time is up:")

            QQC2.CheckBox {
                id: showNotification
                text: i18nc("@option:check", "Show notification:")
            }

            QQC2.TextField {
                id: notificationText
                Layout.fillWidth: true
                enabled: showNotification.checked
                placeholderText: i18nc("@info:placeholder", "The time is up")
            }
        }

        RowLayout {
            QQC2.CheckBox {
                id: runCommand
                text: i18nc("@option:check", "Run command:")
            }

            QQC2.TextField {
                id: command
                Layout.fillWidth: true
                enabled: runCommand.checked
            }
        }
    }
}
