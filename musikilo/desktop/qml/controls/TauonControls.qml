import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../Controls.js" as Controls

ColumnLayout {
    spacing: 20

    ControlGroup {
        title: qsTr("Playlist")

        ComboBox {
            Layout.fillWidth: true
            model: player.pluginControls.playlists
            currentIndex: player.pluginControls.active_playlist
            onActivated: index => Controls.send("active_playlist", index)
        }
    }
}
