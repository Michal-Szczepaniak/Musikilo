import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../Controls.js" as Controls

ColumnLayout {
    spacing: 20

    component StreamChooser: ComboBox {
        property string streamsKey
        property string currentKey

        Layout.fillWidth: true
        model: player.pluginControls[streamsKey]
        currentIndex: player.pluginControls[currentKey]
        onActivated: index => Controls.send(currentKey, index)
    }

    component RemoteButton: Button {
        property string command

        Layout.preferredWidth: 110
        Layout.fillWidth: true
        icon.color: palette.buttonText
        onClicked: Controls.send(command, true)
    }

    ControlGroup {
        title: qsTr("Streams")

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 8

            Label { text: qsTr("Audio streams") }
            StreamChooser { streamsKey: "audioStreams"; currentKey: "currentAudioStream" }

            Label { text: qsTr("Video streams") }
            StreamChooser { streamsKey: "videoStreams"; currentKey: "currentVideoStream" }

            Label { text: qsTr("Subtitles") }
            StreamChooser { streamsKey: "subtitles"; currentKey: "currentSubtitle" }
        }
    }

    ControlGroup {
        title: qsTr("Remote")

        GridLayout {
            Layout.alignment: Qt.AlignHCenter
            columns: 3
            columnSpacing: 8
            rowSpacing: 8

            RemoteButton { text: qsTr("Menu"); icon.name: "application-menu"; command: "menu" }
            RemoteButton { text: qsTr("Up"); icon.name: "go-up"; command: "up" }
            RemoteButton { text: qsTr("Home"); icon.name: "go-home"; command: "home" }
            RemoteButton { text: qsTr("Left"); icon.name: "go-previous"; command: "left" }
            RemoteButton { text: qsTr("OK"); icon.name: "dialog-ok"; command: "select" }
            RemoteButton { text: qsTr("Right"); icon.name: "go-next"; command: "right" }
            RemoteButton { text: qsTr("Back"); icon.name: "edit-undo"; command: "back" }
            RemoteButton { text: qsTr("Down"); icon.name: "go-down"; command: "down" }
            RemoteButton { text: qsTr("Stop"); icon.name: "media-playback-stop"; command: "stop" }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            RemoteButton {
                Layout.preferredWidth: 170
                text: qsTr("Previous chapter")
                icon.name: "media-seek-backward"
                command: "prevChapter"
            }

            RemoteButton {
                Layout.preferredWidth: 170
                text: qsTr("Next chapter")
                icon.name: "media-seek-forward"
                command: "nextChapter"
            }
        }
    }
}
