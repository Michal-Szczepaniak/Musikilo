import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../Controls.js" as Controls

ColumnLayout {
    readonly property var syncedNames: player.pluginControls.sync_players
                                       .map(index => player.pluginControls.player_names[index])
                                       .filter(name => name !== undefined)

    spacing: 20

    Component.onCompleted: Controls.send("fetch_sync", true)

    ControlGroup {
        title: qsTr("Player")

        ComboBox {
            Layout.fillWidth: true
            model: player.pluginControls.player_names
            currentIndex: player.pluginControls.active_player
            onActivated: index => Controls.send("active_player", index)
        }
    }

    ControlGroup {
        title: qsTr("Synchronisation")

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: syncedNames.length > 0 ? qsTr("Synchronised with %1").arg(syncedNames.join(", "))
                                         : qsTr("Not synchronised")
            opacity: 0.7
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Synchronise…")
            icon.name: "link"
            icon.color: palette.buttonText
            onClicked: syncDialog.show()
        }
    }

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

    Dialog {
        id: syncDialog

        property var names: []
        property int activePlayer: -1
        property var selected: []
        property bool edited: false

        function show() {
            names = player.pluginControls.player_names.slice()
            activePlayer = player.pluginControls.active_player
            selected = player.pluginControls.sync_players.slice()
            edited = false
            Controls.send("fetch_sync", true)
            open()
        }

        function setSelected(index, checked) {
            var result = selected.filter(i => i !== index)
            if (checked)
                result.push(index)
            selected = result
            edited = true
        }

        anchors.centerIn: Overlay.overlay
        width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 40 : 360)
        modal: true
        title: qsTr("Synchronise with")
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: Controls.send("sync_players", selected)

        Connections {
            target: player
            enabled: syncDialog.visible && !syncDialog.edited
            function onPluginControlsChanged() { syncDialog.selected = player.pluginControls.sync_players.slice() }
        }

        ColumnLayout {
            anchors.left: parent.left
            anchors.right: parent.right

            Repeater {
                model: syncDialog.names

                CheckBox {
                    Layout.fillWidth: true
                    visible: index !== syncDialog.activePlayer
                    text: modelData
                    checked: syncDialog.selected.indexOf(index) !== -1
                    onToggled: syncDialog.setSelected(index, checked)
                }
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                visible: syncDialog.names.length < 2
                text: qsTr("No other players")
                opacity: 0.6
            }
        }
    }
}
