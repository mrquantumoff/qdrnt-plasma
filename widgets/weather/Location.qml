/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQml
import QtPositioning

// In a file of its own, because QtPositioning may not be there
PositionSource {
    id: root

    property bool found: false
    readonly property bool unavailable: !found && (!valid || sourceError !== PositionSource.NoError)
    property double latitude
    property double longitude

    // A position found by Wi-Fi jumps about. The weather is only asked for again some kilometres away, and not all the time
    readonly property int distance: 3000
    property double accuracy: Infinity
    property var here: null
    readonly property Timer pause: Timer {
        interval: 600000
        onTriggered: root.follow()
    }

    function follow(): void {
        if (!position.latitudeValid || !position.longitudeValid) {
            return;
        }
        const now = position.coordinate;
        const error = position.horizontalAccuracyValid ? position.horizontalAccuracy : Infinity;
        // the first position may only be that of the provider
        const better = error < accuracy / 4;
        if (here && (here.distanceTo(now) < distance || (pause.running && !better))) {
            return;
        }
        here = QtPositioning.coordinate(now.latitude, now.longitude);
        accuracy = error;
        latitude = now.latitude;
        longitude = now.longitude;
        found = true;
        pause.restart();
    }
    onPositionChanged: follow()
    Component.onCompleted: follow()

    active: true
    preferredPositioningMethods: PositionSource.NonSatellitePositioningMethods
}
