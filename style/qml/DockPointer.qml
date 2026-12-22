/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick

// Where the pointer is over the task manager.
HoverHandler {
    // the cells below handle hovering too
    blocking: false
    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
}
