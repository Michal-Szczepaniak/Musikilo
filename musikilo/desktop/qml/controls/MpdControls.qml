import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../Controls.js" as Controls

ColumnLayout {
    spacing: 20

    ControlGroup {
        title: qsTr("Database")

        Button {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Refresh database")
            icon.name: "view-refresh"
            icon.color: palette.buttonText
            onClicked: Controls.send("refresh", true)
        }
    }

    ControlGroup {
        title: qsTr("Outputs")

        Repeater {
            id: outputs
            model: player.pluginControls.outputs

            Switch {
                readonly property int bit: 1 << index

                Layout.fillWidth: true
                text: modelData
                checked: (player.pluginControls.enabledOutputs & bit) !== 0
                onToggled: Controls.send("enabledOutputs", player.pluginControls.enabledOutputs ^ bit)
            }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            visible: outputs.count === 0
            text: qsTr("No outputs")
            opacity: 0.6
        }
    }
}
