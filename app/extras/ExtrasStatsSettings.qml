import QtQuick 2.9
import ExtrasSettings 1.0

Column {
    spacing: 0

    ConsoleCheckBox {
        objectName: "extrasDetailedStats"
        width: parent.width
        text: qsTr("Show detailed performance stats")
        description: qsTr("Adds peak bitrate, frame pacing and per-stage timing to the performance stats.")
        checked: ExtrasSettings.detailedStats
        onCheckedChanged: ExtrasSettings.detailedStats = checked
    }
}
