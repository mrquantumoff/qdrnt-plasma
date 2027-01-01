/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.plasma.private.volume

TrayRow {
    id: root

    required property Item applet
    // PipeWire has this one when there is no other
    readonly property var sink: PreferredDevice.sink?.name === "auto_null" ? null : PreferredDevice.sink
    readonly property bool ready: sink !== null && sink !== undefined

    name: sink?.description ?? ""
    page: applet.plasmoid.title
    icon.name: AudioIcon.forVolume(Math.round(value / PulseAudio.NormalVolume * 100), sink?.muted ?? true, "")
    button.checked: sink?.muted ?? false
    to: Math.max(PulseAudio.NormalVolume, sink?.volume ?? 0)
    value: sink?.volume ?? 0
    quiet: sink?.muted ?? false
    onClicked: sink.muted = !sink.muted
    onMoved: value => {
        sink.muted = false;
        sink.volume = value;
    }
    onOpened: applet.expanded = true
}
