/*
    Copyright (C) 2019 Michał Szczepaniak

    This file is part of Musikilo.

    Musikilo is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Musikilo is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Musikilo. If not, see <http://www.gnu.org/licenses/>.
*/

import QtQuick 2.0
import Sailfish.Silica 1.0

Item {
    id: qobuzControlsPage

    implicitHeight: swipeView.height; implicitWidth: swipeView.width

    function send(key, value) {
        var controls = player.pluginControls
        controls[key] = value
        player.pluginControls = controls
    }

    SilicaFlickable {
        anchors.fill: parent
        flickableDirection: Flickable.VerticalFlick
        contentHeight: header.height + col.height

        PageHeader {
            id: header
            title: qsTr("Qobuz controls")
        }

        Column {
            id: col
            anchors.top: header.bottom
            width: parent.width
            spacing: Theme.paddingMedium

            Repeater {
                model: [
                    { type: "track", add: qsTr("Add track to favorites"), remove: qsTr("Remove track from favorites") },
                    { type: "album", add: qsTr("Add album to favorites"), remove: qsTr("Remove album from favorites") },
                    { type: "artist", add: qsTr("Add artist to favorites"), remove: qsTr("Remove artist from favorites") }
                ]

                Button {
                    readonly property bool favorite: player.pluginControls["favorite_" + modelData.type]

                    anchors.horizontalCenter: parent.horizontalCenter
                    enabled: player.pluginControls["has_" + modelData.type]
                    text: favorite ? modelData.remove : modelData.add
                    onClicked: send("favorite_" + modelData.type, !favorite)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: text !== ""
                text: player.pluginControls.status
                color: Theme.highlightColor
                wrapMode: Text.Wrap
            }

            SectionHeader {
                text: qsTr("Playlists")
            }

            TextField {
                id: playlistName
                width: parent.width
                label: qsTr("New playlist name")
                placeholderText: label
                EnterKey.enabled: text.trim() !== ""
                EnterKey.iconSource: "image://theme/icon-m-add"
                EnterKey.onClicked: {
                    send("create_playlist", text)
                    text = ""
                    focus = false
                }
            }

            Repeater {
                model: player.pluginControls.playlists

                ListItem {
                    id: playlistItem
                    menu: ContextMenu {
                        MenuItem {
                            text: qsTr("Remove track")
                            visible: player.pluginControls.has_track
                            onClicked: send("remove_from_playlist", index)
                        }

                        MenuItem {
                            text: qsTr("Delete")
                            onClicked: {
                                var playlistId = player.pluginControls.playlist_ids[index]
                                playlistItem.remorseDelete(function() { send("delete_playlist", playlistId) })
                            }
                        }
                    }
                    onClicked: if (player.pluginControls.has_track) send("add_to_playlist", index)

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * Theme.horizontalPageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        truncationMode: TruncationMode.Fade
                    }
                }
            }
        }
    }
}
