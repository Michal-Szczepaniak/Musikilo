import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import com.verdanditeam.musikilo

ApplicationWindow {
    id: window

    property string albumArt: ""

    width: 1100
    height: 700
    visible: true
    title: player.title === "" ? "Musikilo" : qsTr("%1 — Musikilo").arg(player.title)

    header: PlaybackBar {
        albumArt: window.albumArt
        onAboutRequested: aboutDialog.open()
    }

    Settings {
        id: appSettings

        property alias width: window.width
        property alias height: window.height
        property alias page: sidebar.currentIndex
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        MessageBar {
            id: messageBar
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Sidebar {
                id: sidebar
                Layout.fillHeight: true
                pages: pageStack.children
            }

            StackLayout {
                id: pageStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: sidebar.currentIndex

                PlayQueue {}
                FoldersPage {}
                InfoPage { albumArt: window.albumArt }
                ControlsPage {}
                SourcesPage {}
            }
        }
    }

    AboutDialog {
        id: aboutDialog
    }

    AlbumArtFetcher {
        id: albumArtFetcher
        onGotAlbumArt: url => window.albumArt = url
    }

    Timer {
        id: albumArtTimer
        interval: 1000
        onTriggered: albumArtFetcher.searchAlbumArt(player.title, player.artist, player.album)
    }

    Connections {
        target: player
        function onMetadataChanged() { albumArtTimer.restart() }
        function onErrorOccured(error) { messageBar.showError(error) }
    }

    Connections {
        target: fileModel
        function onErrorOccured(error) { messageBar.showError(error) }
    }

    Connections {
        target: playlistModel
        function onErrorOccured(error) { messageBar.showError(error) }
    }

    Connections {
        target: settingsManager
        function onTestSucceeded() { messageBar.showInfo(qsTr("Test successful")) }
        function onTestFailed(message) { messageBar.showError(qsTr("Test failed: %1").arg(message)) }
        function onCurrentPluginChanged() {
            if (settingsManager.currentPlugin !== "")
                appSettings.setValue("lastSource", settingsManager.currentPlugin)
        }
    }

    Shortcut {
        sequence: StandardKey.Quit
        onActivated: Qt.quit()
    }

    Component.onCompleted: {
        var lastSource = appSettings.value("lastSource", "")
        if (settingsManager.plugins.indexOf(lastSource) !== -1)
            settingsManager.currentPlugin = lastSource
    }
}
