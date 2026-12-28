/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCMUtils

KCMUtils.SimpleKCM {
    id: page

    headerPaddingEnabled: false
    header: Kirigami.InlineMessage {
        position: Kirigami.InlineMessage.Position.Header
        type: Kirigami.MessageType.Warning
        visible: !kcm.supported
        text: i18n("KWin cannot run the veil, motion and gestures at the moment. After an update they are rebuilt first: log out and in again in a few minutes.")
    }

    // a slider with its value next to it
    component Amount: RowLayout {
        id: amount

        required property string setting
        required property string label
        property alias from: slider.from
        property alias to: slider.to
        property alias stepSize: slider.stepSize
        property string valueText

        Kirigami.FormData.label: label
        Kirigami.FormData.buddyFor: slider
        spacing: Kirigami.Units.smallSpacing

        QQC2.Slider {
            id: slider

            Layout.preferredWidth: Kirigami.Units.gridUnit * 14
            value: kcm.settings[amount.setting]
            // the steps of a double are not exact, and would never be the default again
            onMoved: kcm.settings[amount.setting] = Number(value.toFixed(1))
            Kirigami.StyleHints.tickMarkStepSize: -1
            Accessible.name: amount.label
            Accessible.description: amount.valueText

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: amount.setting
                extraEnabledConditions: kcm.settings.veilEnabled
            }
        }

        QQC2.Label {
            Layout.minimumWidth: Kirigami.Units.gridUnit * 4
            text: amount.valueText
            textFormat: Text.PlainText
            enabled: slider.enabled
        }
    }

    component Hint: QQC2.Label {
        Layout.maximumWidth: Kirigami.Units.gridUnit * 24
        font: Kirigami.Theme.smallFont
        color: Kirigami.Theme.disabledTextColor
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
    }

    Kirigami.FormLayout {
        QQC2.ComboBox {
            Kirigami.FormData.label: i18n("Reduce transparency:")
            model: [i18nc("@item:inlistbox reduce transparency", "Off"), i18nc("@item:inlistbox reduce transparency", "In games and when blur is not available"), i18nc("@item:inlistbox reduce transparency", "Always")]
            currentIndex: kcm.settings.reduceTransparency
            onActivated: index => kcm.settings.reduceTransparency = index
            Accessible.name: Kirigami.FormData.label

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "reduceTransparency"
            }
        }

        Hint {
            text: i18n("Windows, panels and menus are solid, and the blur and the veil take no graphics power. You can set a key for it under Shortcuts → KWin.")
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        QQC2.CheckBox {
            Kirigami.FormData.label: i18n("Veil:")
            text: i18n("Soften what surrounds the window in use")
            checked: kcm.settings.veilEnabled
            onToggled: kcm.settings.veilEnabled = checked

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "veilEnabled"
            }
        }

        QQC2.CheckBox {
            text: i18n("Also around dialogs")
            checked: kcm.settings.veilDialogs
            onToggled: kcm.settings.veilDialogs = checked

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "veilDialogs"
                extraEnabledConditions: kcm.settings.veilEnabled
            }
        }

        QQC2.CheckBox {
            text: i18n("Also around menus")
            checked: kcm.settings.veilMenus
            onToggled: kcm.settings.veilMenus = checked

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "veilMenus"
                extraEnabledConditions: kcm.settings.veilEnabled
            }
        }

        Amount {
            setting: "veilBlur"
            label: i18n("Blur:")
            from: 0
            to: 4
            stepSize: 0.1
            valueText: kcm.settings.veilBlur > 0 ? i18nc("@label blur radius", "%1 px", kcm.settings.veilBlur.toLocaleString(Qt.locale(), "f", 1)) : i18nc("@label no blur", "None")
        }

        Amount {
            setting: "veilSaturation"
            label: i18n("Color:")
            from: 0
            to: 100
            stepSize: 1
            valueText: i18nc("@label how much color is left", "%1%", kcm.settings.veilSaturation)
        }

        Amount {
            setting: "veilReach"
            label: i18n("Reach:")
            from: 20
            to: 400
            stepSize: 10
            valueText: i18nc("@label distance", "%1 px", Math.round(kcm.settings.veilReach))
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        QQC2.CheckBox {
            Kirigami.FormData.label: i18n("Motion:")
            text: i18n("Windows, popups and menus grow out of what opened them")
            checked: kcm.settings.motionEnabled
            onToggled: kcm.settings.motionEnabled = checked

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "motionEnabled"
            }
        }

        Hint {
            text: i18n("Replaces Plasma's own animations for opening, closing, minimizing and maximizing.")
        }

        QQC2.Button {
            text: i18n("Animation Speed…")
            icon.name: "preferences-desktop-animations"
            onClicked: KCMUtils.KCMLauncher.openSystemSettings("kcm_animations")
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        QQC2.CheckBox {
            Kirigami.FormData.label: i18n("Gestures:")
            text: i18n("Desktops and the overview follow your fingers on the touchpad")
            checked: kcm.settings.gesturesEnabled
            onToggled: kcm.settings.gesturesEnabled = checked

            KCMUtils.SettingStateBinding {
                configObject: kcm.settings
                settingName: "gesturesEnabled"
            }
        }
    }
}
