import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import "Controls.js" as Controls

PlainToolBar {
    id: bar

    property string albumArt
    readonly property bool playing: player.state === MediaPlayer.PlayingState

    signal aboutRequested()

    function formatTime(milliseconds) {
        var seconds = Math.floor(milliseconds / 1000)
        var hours = Math.floor(seconds / 3600)
        var minutes = Math.floor(seconds % 3600 / 60)
        var rest = ("0" + seconds % 60).slice(-2)

        if (hours > 0)
            return hours + ":" + ("0" + minutes).slice(-2) + ":" + rest
        return minutes + ":" + rest
    }

    padding: 6

    RowLayout {
        anchors.fill: parent
        spacing: 8

        ToolButton {
            icon.name: "media-skip-backward"
            icon.color: palette.buttonText
            icon.width: 32
            icon.height: 32
            ToolTip.text: qsTr("Previous track")
            ToolTip.visible: hovered
            onClicked: playlistModel.prevSong()
        }

        ToolButton {
            icon.name: bar.playing ? "media-playback-pause" : "media-playback-start"
            icon.color: palette.buttonText
            icon.width: 32
            icon.height: 32
            ToolTip.text: bar.playing ? qsTr("Pause") : qsTr("Play")
            ToolTip.visible: hovered
            onClicked: bar.playing ? player.pause() : player.play()
        }

        ToolButton {
            icon.name: "media-skip-forward"
            icon.color: palette.buttonText
            icon.width: 32
            icon.height: 32
            ToolTip.text: qsTr("Next track")
            ToolTip.visible: hovered
            onClicked: playlistModel.nextSong()
        }

        Image {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            source: "qrc:/images/record.png"
            sourceSize: Qt.size(128, 128)

            Image {
                anchors.fill: parent
                source: bar.albumArt
                sourceSize: Qt.size(128, 128)
                fillMode: Image.PreserveAspectCrop
                visible: status === Image.Ready
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            RowLayout {
                Layout.fillWidth: true

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    Label {
                        Layout.fillWidth: true
                        text: player.title
                        font.bold: true
                        font.pointSize: Qt.application.font.pointSize * 1.2
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        text: [player.artist, player.album].filter(part => part !== "").join(" – ")
                        elide: Text.ElideRight
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignBottom
                    visible: player.duration > 0
                    text: bar.formatTime(seekSlider.value) + " / " + bar.formatTime(player.duration)
                }
            }

            Slider {
                id: seekSlider
                Layout.fillWidth: true
                from: 0
                to: Math.max(player.duration, 1)
                enabled: player.duration > 0

                Binding on value {
                    when: !seekSlider.pressed
                    value: player.position
                }

                onPressedChanged: if (!pressed) player.position = value
            }
        }

        RowLayout {
            visible: player.pluginControls.volume !== undefined
            spacing: 0

            ToolButton {
                icon.name: "audio-volume-high"
                icon.color: palette.buttonText
                enabled: false
            }

            Slider {
                id: volumeSlider
                Layout.preferredWidth: 110
                from: 0
                to: 100
                stepSize: 1
                ToolTip.text: qsTr("Volume: %1%").arg(Math.round(value))
                ToolTip.visible: hovered || pressed

                Binding on value {
                    when: !volumeSlider.pressed
                    value: player.pluginControls.volume || 0
                }

                onPressedChanged: if (!pressed) Controls.send("volume", Math.round(value))
            }
        }

        ToolButton {
            icon.name: "application-menu"
            icon.color: palette.buttonText
            onClicked: mainMenu.popup()

            Menu {
                id: mainMenu

                MenuItem {
                    text: qsTr("About")
                    icon.name: "help-about"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: bar.aboutRequested()
                }

                MenuItem {
                    text: qsTr("Quit")
                    icon.name: "application-exit"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: Qt.quit()
                }
            }
        }
    }
}
