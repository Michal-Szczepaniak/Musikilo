import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ContentPage {
    property string iconName: "view-media-playlist"

    title: qsTr("Play Queue")

    ListView {
        id: queue
        anchors.fill: parent
        clip: true
        model: playlistModel
        focus: true
        ScrollBar.vertical: ScrollBar {}

        Keys.onDeletePressed: playlistModel.remove(currentIndex)

        delegate: ListItem {
            readonly property bool isPlaying: index === playlistModel.currentIndex

            width: ListView.view.width
            text: name
            font.bold: isPlaying
            icon.name: !isPlaying ? "" : player.state === MediaPlayer.PlayingState ? "media-playback-start" : "media-playback-pause"
            icon.color: highlighted ? palette.highlightedText : palette.text
            highlighted: ListView.isCurrentItem
            onClicked: {
                queue.currentIndex = index
                queue.forceActiveFocus()
            }
            onDoubleClicked: playlistModel.currentIndex = index

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: contextMenu.popup()
            }

            Menu {
                id: contextMenu

                MenuItem {
                    text: qsTr("Play")
                    icon.name: "media-playback-start"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: playlistModel.currentIndex = index
                }

                MenuItem {
                    text: qsTr("Remove")
                    icon.name: "list-remove"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: playlistModel.remove(index)
                }
            }
        }

        Connections {
            target: playlistModel
            function onCurrentIndexChanged() { queue.positionViewAtIndex(playlistModel.currentIndex, ListView.Contain) }
        }
    }

    footer: PlainToolBar {
        RowLayout {
            anchors.fill: parent

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                text: qsTr("%n track(s)", "", queue.count)
                opacity: 0.7
            }

            ToolButton {
                icon.name: "media-playlist-repeat"
                icon.color: palette.buttonText
                checkable: true
                checked: player.repeat
                onToggled: player.repeat = checked
                ToolTip.text: qsTr("Repeat")
                ToolTip.visible: hovered
            }

            ToolButton {
                icon.name: "media-playlist-repeat-song"
                icon.color: palette.buttonText
                checkable: true
                checked: player.single
                onToggled: player.single = checked
                ToolTip.text: qsTr("Single")
                ToolTip.visible: hovered
            }

            ToolButton {
                icon.name: "media-playlist-shuffle"
                icon.color: palette.buttonText
                checkable: true
                checked: player.shuffle
                onToggled: player.shuffle = checked
                ToolTip.text: qsTr("Shuffle")
                ToolTip.visible: hovered
            }

            ToolButton {
                icon.source: "qrc:/images/icon-m-pacman.svg"
                icon.color: palette.buttonText
                visible: settingsManager.currentPluginType === "nextcloud" || settingsManager.currentPluginType === "mpd"
                checkable: true
                checked: player.consume
                onToggled: player.consume = checked
                ToolTip.text: qsTr("Consume")
                ToolTip.visible: hovered
            }
        }
    }
}
