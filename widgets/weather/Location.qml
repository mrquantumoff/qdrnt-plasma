/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtPositioning

// In a file of its own, because QtPositioning may not be there
PositionSource {
    readonly property bool found: position.latitudeValid && position.longitudeValid
    readonly property bool unavailable: !found && (!valid || sourceError !== PositionSource.NoError)
    readonly property double latitude: position.coordinate.latitude
    readonly property double longitude: position.coordinate.longitude

    active: true
    preferredPositioningMethods: PositionSource.NonSatellitePositioningMethods
}
