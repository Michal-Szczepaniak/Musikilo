import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    anchors.centerIn: Overlay.overlay
    width: 420
    modal: true
    title: qsTr("About Musikilo")
    standardButtons: Dialog.Close

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Image {
            Layout.alignment: Qt.AlignHCenter
            source: "qrc:/desktop/musikilo.png"
            sourceSize: Qt.size(96, 96)
        }

        Label {
            Layout.fillWidth: true
            text: "Musikilo " + Qt.application.version
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Made by Michał Szczepaniak.") + "\n" + qsTr("Licensed under GPLv3")
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            text: "<a href=\"https://github.com/Michal-Szczepaniak/Musikilo\">github.com/Michal-Szczepaniak/Musikilo</a>"
            horizontalAlignment: Text.AlignHCenter
            onLinkActivated: link => Qt.openUrlExternally(link)
        }
    }
}
