import QtQuick 2.9
import ExtrasSettings 1.0

Column {
    spacing: 0

    ConsoleCheckBox {
        objectName: "extrasTenBitSdr"
        width: parent.width
        text: qsTr("10-bit SDR when HDR is off")
        description: qsTr("Smoother gradients. Needs HEVC, AV1 or PyroWave. A host without support for this option may turn HDR on.")
        checked: ExtrasSettings.tenBitSdr
        onCheckedChanged: ExtrasSettings.tenBitSdr = checked
    }
}
