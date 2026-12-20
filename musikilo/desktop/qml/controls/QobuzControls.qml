import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../Controls.js" as Controls

ColumnLayout {
    spacing: 20

    component FavoriteButton: Button {
        property string type
        property string addText
        property string removeText
        readonly property bool favorite: player.pluginControls["favorite_" + type]

        Layout.fillWidth: true
        enabled: player.pluginControls["has_" + type]
        text: favorite ? removeText : addText
        onClicked: Controls.send("favorite_" + type, !favorite)
    }

    ControlGroup {
        title: qsTr("Current track")
        enabled: player.pluginControls.has_track

        FavoriteButton {
            type: "track"
            addText: qsTr("Add track to favorites")
            removeText: qsTr("Remove track from favorites")
        }

        FavoriteButton {
            type: "album"
            addText: qsTr("Add album to favorites")
            removeText: qsTr("Remove album from favorites")
        }

        FavoriteButton {
            type: "artist"
            addText: qsTr("Add artist to favorites")
            removeText: qsTr("Remove artist from favorites")
        }

    }

    ControlGroup {
        title: qsTr("Playlists")

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: playlistName
                Layout.fillWidth: true
                placeholderText: qsTr("New playlist name")
                onAccepted: createButton.clicked()
            }

            Button {
                id: createButton
                text: qsTr("Create")
                enabled: playlistName.text.trim() !== ""
                onClicked: {
                    Controls.send("create_playlist", playlistName.text)
                    playlistName.clear()
                }
            }
        }

        Repeater {
            model: player.pluginControls.playlists

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: modelData
                    elide: Text.ElideRight
                }

                Button {
                    text: qsTr("Add track")
                    enabled: player.pluginControls.has_track
                    onClicked: Controls.send("add_to_playlist", index)
                }

                Button {
                    text: qsTr("Remove track")
                    enabled: player.pluginControls.has_track
                    onClicked: Controls.send("remove_from_playlist", index)
                }

                Button {
                    text: qsTr("Delete")
                    onClicked: {
                        deleteDialog.playlistId = player.pluginControls.playlist_ids[index]
                        deleteDialog.playlistName = modelData
                        deleteDialog.open()
                    }
                }
            }
        }
    }

    Label {
        visible: text !== ""
        text: player.pluginControls.status
        opacity: 0.7
    }

    Dialog {
        id: deleteDialog

        property string playlistId
        property string playlistName

        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Delete playlist")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: Controls.send("delete_playlist", playlistId)

        Label {
            text: qsTr("Delete \"%1\" from Qobuz?").arg(deleteDialog.playlistName)
        }
    }
}
