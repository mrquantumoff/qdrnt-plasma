/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

/*
 * A grid of applications.
 */
LauncherPage {
    id: root

    required property var entries

    readonly property int capacity: grid.columns * grid.rows

    pages: Array.from({ length: Math.ceil(entries.length / capacity) }, (_, page) => ({
        cells: entries.slice(page * capacity, (page + 1) * capacity).map((entry, index) => gridCell(entry, index, topMargin)),
        sections: [],
    }))
}
