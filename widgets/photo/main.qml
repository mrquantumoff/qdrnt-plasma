/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import Qt.labs.folderlistmodel
import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

PlasmoidItem {
    id: root

    readonly property var config: Plasmoid.configuration
    readonly property var nameFilters: ["*.png", "*.jpg", "*.jpeg", "*.webp", "*.avif", "*.jxl", "*.heic", "*.bmp", "*.gif", "*.svg", "*.svgz"]

    // an address of a file, or of a folder if it ends with a slash
    readonly property var files: config.sources.filter(source => !source.endsWith("/"))
    readonly property var folders: config.sources.filter(source => source.endsWith("/"))
    property var pictures: []
    property url current

    function collect(): void {
        const found = files.slice();
        for (let i = 0; i < listings.count; ++i) {
            const listing = listings.objectAt(i);
            for (let row = 0; row < (listing?.count ?? 0); ++row) {
                found.push(listing.get(row, "fileUrl").toString());
            }
        }
        pictures = found;
        if (!found.includes(current.toString())) {
            current = found.length === 0 ? "" : config.shuffle ? found[Math.floor(Math.random() * found.length)] : found[0];
        }
    }

    function go(by: int): void {
        const count = pictures.length;
        if (count < 2) {
            return;
        }
        const at = pictures.indexOf(current.toString());
        // any but this one
        current = pictures[(at + (config.shuffle ? 1 + Math.floor(Math.random() * (count - 1)) : by) + count) % count];
        timer.restart();
    }

    function add(urls: var): void {
        const sources = config.sources.slice();
        for (const url of urls) {
            const address = url.toString();
            const known = nameFilters.some(filter => address.toLowerCase().endsWith(filter.slice(1)));
            const source = known || address.endsWith("/") ? address : address + "/";
            if (address.startsWith("file:") && !sources.includes(source)) {
                sources.push(source);
            }
        }
        config.sources = sources;
    }

    onFilesChanged: Qt.callLater(collect)
    onFoldersChanged: Qt.callLater(collect)

    Instantiator {
        id: listings
        model: root.folders
        delegate: FolderListModel {
            required property string modelData
            folder: modelData
            showDirs: false
            nameFilters: root.nameFilters
            caseSensitive: false
            onCountChanged: Qt.callLater(root.collect)
            onStatusChanged: Qt.callLater(root.collect)
        }
    }

    Timer {
        id: timer
        interval: Math.max(5, root.config.interval) * 1000
        repeat: true
        running: root.config.interval > 0 && root.pictures.length > 1
        onTriggered: root.go(1)
    }

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Plasmoid.icon: "view-preview"
    switchWidth: Kirigami.Units.gridUnit * 5
    switchHeight: Kirigami.Units.gridUnit * 4
    toolTipSubText: current.toString() ? decodeURIComponent(current.toString().split("/").pop()) : ""

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Next Picture")
            icon.name: "go-next"
            visible: root.pictures.length > 1
            onTriggered: root.go(1)
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Open Picture")
            icon.name: "document-open"
            visible: root.current.toString() !== ""
            onTriggered: Qt.openUrlExternally(root.current)
        }
    ]

    fullRepresentation: Frame {
        applet: root
        Layout.minimumWidth: Kirigami.Units.gridUnit * 5
        Layout.minimumHeight: Kirigami.Units.gridUnit * 4
        Layout.preferredWidth: Kirigami.Units.gridUnit * 16
        Layout.preferredHeight: Kirigami.Units.gridUnit * 12
    }
}
