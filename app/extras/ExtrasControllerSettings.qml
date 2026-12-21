import QtQuick 2.9
import QtQuick.Controls 2.5
import ExtrasSettings 1.0

Column {
    spacing: 0

    ConsoleSettingRow {
        width: parent.width
        labelItem: ConsoleText { text: qsTr("Controller type on the host") }
        description: qsTr("Which controller the host shows to games. Automatic follows the connected controller. This works when the host's gamepad setting is automatic. Changes apply to the next stream.")
        editor: AutoResizingComboBox {
            objectName: "extrasControllerType"
            model: [qsTr("Automatic"), qsTr("Xbox"), qsTr("DualShock 4"), qsTr("DualSense")]
            currentIndex: ExtrasSettings.controllerType
            onActivated: ExtrasSettings.controllerType = currentIndex
        }
    }

    ConsoleSettingRow {
        width: parent.width
        labelItem: ConsoleText { text: qsTr("Hold for 3 seconds to switch to Xbox and back") }
        description: qsTr("Switches one controller between its type above and Xbox while streaming. If the type above is Xbox, it switches to Automatic. The game sees the controller disconnect and reconnect.")
        editor: AutoResizingComboBox {
            objectName: "extrasTypeSwitchChord"
            model: [qsTr("Off"), qsTr("Share + Options"), qsTr("Share + L3 + R3")]
            currentIndex: ExtrasSettings.typeSwitchChord
            onActivated: ExtrasSettings.typeSwitchChord = currentIndex
        }
    }

    ConsoleSettingRow {
        width: parent.width
        labelItem: ConsoleText { text: qsTr("DualSense audio") }
        description: qsTr("Without HD haptics, the controller uses ordinary rumble. Changes apply to the next stream.")
        editor: AutoResizingComboBox {
            objectName: "extrasControllerAudio"
            model: [qsTr("Speaker and HD haptics"), qsTr("HD haptics only"), qsTr("Off")]
            currentIndex: ExtrasSettings.controllerAudio
            onActivated: ExtrasSettings.controllerAudio = currentIndex
        }
    }

    ConsoleSettingRow {
        width: parent.width
        labelItem: ConsoleText { text: qsTr("DualSense speaker volume (%)") }
        description: qsTr("Applied on top of the volume the game sets, for the speaker and for headphones plugged into the controller. Above 100, loud sounds can distort.")
        editor: ConsoleSpinBox {
            objectName: "extrasSpeakerVolume"
            enabled: ExtrasSettings.controllerAudio === 0
            from: 0
            to: 200
            stepSize: 10
            editable: true
            value: ExtrasSettings.speakerVolume
            onValueModified: ExtrasSettings.speakerVolume = value
            onSettingsCommitted: function(newValue) { ExtrasSettings.speakerVolume = newValue }
            Keys.onLeftPressed: function(event) { if (!settingsRowHost || !settingsRowHost.settingsNavigation || !settingsRowHost.settingsNavigation.handleRowKey(settingsRowHost, event)) ExtrasSettings.speakerVolume = value - stepSize }
            Keys.onRightPressed: function(event) { if (!settingsRowHost || !settingsRowHost.settingsNavigation || !settingsRowHost.settingsNavigation.handleRowKey(settingsRowHost, event)) ExtrasSettings.speakerVolume = value + stepSize }
            Accessible.name: qsTr("DualSense speaker volume in percent")
        }
    }

    ConsoleCheckBox {
        objectName: "extrasBatteryWarning"
        width: parent.width
        text: qsTr("Warn when a controller battery is low")
        description: qsTr("Shows a message on the stream at about 20% and again at about 5%.")
        checked: ExtrasSettings.batteryWarning
        onCheckedChanged: ExtrasSettings.batteryWarning = checked
    }
}
