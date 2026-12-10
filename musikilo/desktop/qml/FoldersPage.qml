import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ContentPage {
    property string iconName: "folder-music-symbolic"

    title: qsTr("Folders")

    Connections {
        target: settingsManager
        function onPluginReady() {
            searchField.clear()
            fileModel.getFilesList("/")
        }
    }

    header: PlainToolBar {
        visible: fileModel.searchable

        RowLayout {
            anchors.fill: parent

            TextField {
                id: searchField
                Layout.fillWidth: true
                placeholderText: qsTr("Search")
                onAccepted: fileModel.search(text)
            }

            ToolButton {
                text: qsTr("Search")
                icon.name: "edit-find"
                icon.color: palette.buttonText
                display: AbstractButton.IconOnly
                enabled: searchField.text.trim() !== ""
                onClicked: fileModel.search(searchField.text)
            }
        }
    }

    ListView {
        id: filesList
        anchors.fill: parent
        clip: true
        model: fileModel
        ScrollBar.vertical: ScrollBar {}

        delegate: ListItem {
            readonly property string filePath: path

            width: ListView.view.width
            text: name
            icon.name: isDir ? "folder-symbolic" : "audio-x-generic"
            icon.color: highlighted ? palette.highlightedText : palette.text
            highlighted: ListView.isCurrentItem
            onClicked: filesList.currentIndex = index
            onDoubleClicked: isDir ? fileModel.getFilesList(path) : playlistModel.addSong(path)

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: contextMenu.popup()
            }

            Menu {
                id: contextMenu

                MenuItem {
                    text: qsTr("Add to play queue")
                    icon.name: "media-playlist-append"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: playlistModel.addSong(path)
                }

                MenuItem {
                    text: qsTr("Replace play queue")
                    icon.name: "media-playback-start"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: playlistModel.playSong(path)
                }
            }
        }
    }

    footer: PlainToolBar {
        RowLayout {
            enabled: filesList.currentItem !== null

            ToolButton {
                text: qsTr("Add to play queue")
                icon.name: "media-playlist-append"
                icon.color: palette.buttonText
                display: AbstractButton.TextBesideIcon
                onClicked: playlistModel.addSong(filesList.currentItem.filePath)
            }

            ToolButton {
                text: qsTr("Replace play queue")
                icon.name: "media-playback-start"
                icon.color: palette.buttonText
                display: AbstractButton.TextBesideIcon
                onClicked: playlistModel.playSong(filesList.currentItem.filePath)
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: filesList.count === 0
        text: settingsManager.currentPlugin === "" ? qsTr("Choose a source in Sources") : qsTr("Nothing here")
        opacity: 0.6
    }
}
