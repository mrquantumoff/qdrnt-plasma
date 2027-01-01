/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.SimpleKCM {
    id: root

    property var cfg_sources: []
    property alias cfg_interval: interval.value
    property alias cfg_shuffle: shuffle.checked
    property bool cfg_fit

    function add(urls: var): void {
        cfg_sources = cfg_sources.concat(urls.map(url => url.toString()).filter(url => !cfg_sources.includes(url)));
    }

    Kirigami.FormLayout {
        ColumnLayout {
            Kirigami.FormData.label: i18nc("@label", "Pictures:")
            Kirigami.FormData.labelAlignment: Qt.AlignTop
            spacing: Kirigami.Units.smallSpacing

            Repeater {
                model: root.cfg_sources

                RowLayout {
                    id: source
                    required property string modelData
                    required property int index

                    Kirigami.Icon {
                        implicitWidth: Kirigami.Units.iconSizes.small
                        implicitHeight: implicitWidth
                        source: source.modelData.endsWith("/") ? "folder-symbolic" : "image-x-generic-symbolic"
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
                        text: decodeURIComponent(source.modelData.replace("file://", ""))
                        textFormat: Text.PlainText
                        elide: Text.ElideMiddle
                    }
                    QQC2.ToolButton {
                        icon.name: "edit-delete-remove-symbolic"
                        text: i18nc("@action:button", "Remove from the List")
                        display: QQC2.AbstractButton.IconOnly
                        onClicked: root.cfg_sources = root.cfg_sources.filter((_, at) => at !== source.index)

                        QQC2.ToolTip.text: text
                        QQC2.ToolTip.visible: hovered
                    }
                }
            }
            RowLayout {
                QQC2.Button {
                    icon.name: "image-x-generic-symbolic"
                    text: i18nc("@action:button", "Add Pictures…")
                    onClicked: files.open()
                }
                QQC2.Button {
                    icon.name: "folder-symbolic"
                    text: i18nc("@action:button", "Add Folder…")
                    onClicked: folder.open()
                }
            }
        }

        QQC2.SpinBox {
            id: interval
            Kirigami.FormData.label: i18nc("@label:spinbox", "Next picture after:")
            from: 0
            to: 86400
            stepSize: 10
            textFromValue: (value, locale) => value === 0 ? i18nc("@item:valuesuffix no automatic change of the picture", "Never") : i18ncp("@item:valuesuffix", "%1 second", "%1 seconds", value)
            valueFromText: (text, locale) => parseInt(text) || 0
        }
        QQC2.CheckBox {
            id: shuffle
            text: i18nc("@option:check", "In random order")
        }

        QQC2.RadioButton {
            Kirigami.FormData.label: i18nc("@label", "A picture of another shape:")
            text: i18nc("@option:radio", "Fills the frame")
            checked: !root.cfg_fit
            onToggled: root.cfg_fit = !checked
        }
        QQC2.RadioButton {
            text: i18nc("@option:radio", "Is shown whole")
            checked: root.cfg_fit
            onToggled: root.cfg_fit = checked
        }
    }

    FileDialog {
        id: files
        title: i18nc("@title:window", "Add Pictures")
        fileMode: FileDialog.OpenFiles
        currentFolder: StandardPaths.standardLocations(StandardPaths.PicturesLocation)[0] ?? ""
        nameFilters: [i18nc("@item:inlistbox name of a file filter", "Pictures") + " (*.png *.jpg *.jpeg *.webp *.avif *.jxl *.heic *.bmp *.gif *.svg *.svgz)"]
        onAccepted: root.add(selectedFiles)
    }
    FolderDialog {
        id: folder
        title: i18nc("@title:window", "Add a Folder")
        onAccepted: root.add([selectedFolder.toString().replace(/\/?$/, "/")])
    }
}
