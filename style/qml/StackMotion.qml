/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Templates as T

// The change of pages in one StackView. The transitions only say which page comes and
// goes, and keep the old one until it is gone; ItemMover moves them.
QtObject {
    id: root

    required property T.StackView view
    required property var mover
    // of push, pop and replace, those that are not an application's own
    required property var replaced
    // a page must not pass over what is beside the view
    required property bool clips

    readonly property int travel: 72
    readonly property int forward: view.mirrored ? -1 : 1

    // Kickoff and the volume applet have one pair of transitions that they turn around,
    // and Kickoff's search goes up and down
    readonly property bool turns: view.reverseTransitions !== undefined
    property bool upright: false

    function deeper(): point {
        return Qt.point(forward * travel, 0);
    }
    function higher(): point {
        return Qt.point(-forward * travel, 0);
    }
    function beside(back: bool): point {
        if (!turns) {
            return back ? higher() : deeper();
        }
        if (!view.movementTransitionsEnabled) {
            return Qt.point(0, 0);
        }
        const way = view.reverseTransitions === back ? -travel : travel;
        return upright ? Qt.point(0, way) : Qt.point(forward * way, 0);
    }

    // Kickoff makes the current page the content item, and a control hides its old one at once.
    // Its search has no results any more when it leaves
    property Item leaving
    function keepLeaving(): void {
        if (view.busy && leaving && !leaving.parent && leaving.objectName !== "searchView") {
            leaving.parent = view;
            leaving.visible = true;
        }
    }
    readonly property Connections content: Connections {
        target: root.view
        function onContentItemChanged(): void { root.keepLeaving() }
    }

    component Enter: Transition {
        id: enter

        required property var from

        SequentialAnimation {
            ScriptAction { script: root.mover.enter(enter.ViewTransition.item, enter.from()) }
            PauseAnimation { duration: root.mover.moveTime }
            ScriptAction { script: root.mover.finish(enter.ViewTransition.item) }
        }
    }
    component Exit: Transition {
        id: exit

        required property var to

        SequentialAnimation {
            ScriptAction {
                script: {
                    root.leaving = exit.ViewTransition.item;
                    root.keepLeaving();
                    root.mover.exit(root.leaving, exit.to());
                }
            }
            PauseAnimation { duration: root.mover.moveTime }
            ScriptAction { script: root.mover.finish(exit.ViewTransition.item) }
        }
    }

    readonly property Transition pushEnter: Enter { from: () => root.deeper() }
    readonly property Transition pushExit: Exit { to: () => root.higher() }
    readonly property Transition popEnter: Enter { from: () => root.higher() }
    readonly property Transition popExit: Exit { to: () => root.deeper() }
    readonly property Transition replaceEnter: Enter { from: () => root.beside(false) }
    readonly property Transition replaceExit: Exit { to: () => root.beside(true) }

    readonly property Binding clip: Binding {
        target: root.view
        property: "clip"
        value: true
        when: root.clips && root.view.busy
    }

    Component.onCompleted: {
        upright = turns && (view.replaceEnter?.animations ?? []).some(a => a.properties === "y");
        for (const change of replaced) {
            view[change + "Enter"] = root[change + "Enter"];
            view[change + "Exit"] = root[change + "Exit"];
        }
    }
}
