import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: messageBar

    property bool error: false

    function showError(text) {
        message.text = text
        error = true
        visible = true
        hideTimer.stop()
    }

    function showInfo(text) {
        message.text = text
        error = false
        visible = true
        hideTimer.restart()
    }

    visible: false
    implicitHeight: row.implicitHeight + 12
    color: error ? Qt.rgba(0.85, 0.27, 0.33, 0.2) : Qt.rgba(0.24, 0.68, 0.91, 0.2)
    border.color: error ? "#da4453" : "#3daee9"

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 6

        Label {
            id: message
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }

        ToolButton {
            icon.name: "dialog-close"
            icon.color: palette.buttonText
            onClicked: messageBar.visible = false
        }
    }

    Timer {
        id: hideTimer
        interval: 4000
        onTriggered: messageBar.visible = false
    }
}
