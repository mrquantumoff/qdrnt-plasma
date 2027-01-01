/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma Singleton

import QtQuick

import org.kde.kitemmodels as KItemModels

/*
 * Reads the rows of the models of Kicker, which all have the same roles, so that rows of several of them can be shown in
 * one page. An entry stays valid until its model changes.
 */
QtObject {
    id: root

    property var roles: null

    function read(model: var, row: int): var {
        if (roles === null) {
            const result = {}
            for (const name of ["display", "decoration", "description", "url", "favoriteId", "group", "hasActionList", "actionList",
                                "isNewlyInstalled", "isSeparator", "disabled"]) {
                result[name] = model.KItemModels.KRoleNames.role(name)
            }
            roles = result
        }
        const index = model.index(row, 0)
        if (model.data(index, roles.isSeparator) === true || model.data(index, roles.disabled) === true) {
            return null
        }
        return {
            model,
            row,
            name: model.data(index, roles.display) ?? "",
            icon: model.data(index, roles.decoration),
            description: model.data(index, roles.description) ?? "",
            url: model.data(index, roles.url) ?? "",
            favoriteId: model.data(index, roles.favoriteId) ?? "",
            group: model.data(index, roles.group) ?? "",
            hasActionList: model.data(index, roles.hasActionList) === true,
            isNew: model.data(index, roles.isNewlyInstalled) === true,
        }
    }

    function readAll(model: var, limit = Infinity): var {
        const entries = []
        for (let row = 0; row < model.count && entries.length < limit; ++row) {
            const entry = read(model, row)
            if (entry !== null) {
                entries.push(entry)
            }
        }
        return entries
    }

    // It can take a while to put this together, so it isn't a part of the entry
    function actionList(entry: var): var {
        return entry.model.data(entry.model.index(entry.row, 0), roles.actionList) ?? []
    }

    // Applications can be in several categories
    function merged(lists: var): var {
        const known = new Set()
        const entries = []
        for (const entry of [].concat(...lists)) {
            const id = entry.favoriteId || entry.url.toString()
            if (!known.has(id)) {
                known.add(id)
                entries.push(entry)
            }
        }
        if (lists.length > 1) {
            entries.sort((a, b) => a.name.toLocaleLowerCase().localeCompare(b.name.toLocaleLowerCase()))
        }
        return entries
    }
}
