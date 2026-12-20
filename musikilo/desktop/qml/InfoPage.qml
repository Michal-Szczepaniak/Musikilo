import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ContentPage {
    id: infoPage

    property string iconName: "folder-music-symbolic"
    property string albumArt
    property int queueLength: playlistModel.rowCount()

    title: qsTr("Info")

    Connections {
        target: playlistModel
        function onRowsInserted() { infoPage.queueLength = playlistModel.rowCount() }
        function onRowsRemoved() { infoPage.queueLength = playlistModel.rowCount() }
        function onModelReset() { infoPage.queueLength = playlistModel.rowCount() }
    }

    component InfoLabel: Label {
        Layout.fillWidth: true
        horizontalAlignment: infoPage.horizontal ? Text.AlignLeft : Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    readonly property real verticalRecordSize: Math.min((width - 40) / 2.7, height * 0.45)
    readonly property real horizontalRecordSize: Math.min((width - 40) * 0.6 / 2.7, (height - 40) / 1.35)
    readonly property bool horizontal: horizontalRecordSize > verticalRecordSize

    GridLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: infoPage.horizontal ? undefined : parent.top
        anchors.verticalCenter: infoPage.horizontal ? parent.verticalCenter : undefined
        anchors.margins: 20
        flow: infoPage.horizontal ? GridLayout.LeftToRight : GridLayout.TopToBottom
        columnSpacing: 40
        rowSpacing: 80

        Turntable {
            Layout.fillWidth: !infoPage.horizontal
            Layout.preferredWidth: infoPage.horizontal ? recordSize * 2.7 : -1
            albumArt: infoPage.albumArt
            recordSize: infoPage.horizontal ? infoPage.horizontalRecordSize : infoPage.verticalRecordSize
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 6

            InfoLabel {
                text: player.title === "" ? qsTr("Nothing playing") : player.title
                font.pointSize: Qt.application.font.pointSize * 1.6
                font.bold: true
            }

            InfoLabel {
                visible: player.artist !== ""
                text: player.artist
                font.pointSize: Qt.application.font.pointSize * 1.2
            }

            InfoLabel {
                visible: player.album !== ""
                text: qsTr("Album: %1").arg(player.album)
                opacity: 0.7
            }

            InfoLabel {
                visible: player.bitrate !== "" && player.bitrate !== "0"
                text: qsTr("Bit rate: %1 Kb/s").arg(player.bitrate)
                opacity: 0.7
            }

            InfoLabel {
                visible: playlistModel.currentIndex >= 0 && infoPage.queueLength > 0
                text: qsTr("Track %1 of %2").arg(playlistModel.currentIndex + 1).arg(infoPage.queueLength)
                opacity: 0.7
            }
        }
    }
}
