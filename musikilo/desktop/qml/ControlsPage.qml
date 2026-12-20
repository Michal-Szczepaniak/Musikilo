import QtQuick
import QtQuick.Controls

ContentPage {
    property string iconName: "configure"

    title: qsTr("Controls")

    ScrollView {
        id: scrollView
        anchors.fill: parent
        contentWidth: availableWidth

        Item {
            width: scrollView.availableWidth
            implicitHeight: controlsLoader.height + 48

            Loader {
                id: controlsLoader
                anchors.horizontalCenter: parent.horizontalCenter
                y: 24
                width: Math.min(parent.width - 48, 560)
                source: {
                    switch (settingsManager.currentPluginType) {
                    case "mpd":
                        return "controls/MpdControls.qml"
                    case "squeezebox":
                        return "controls/SqueezeBoxControls.qml"
                    case "tauon":
                        return "controls/TauonControls.qml"
                    case "kodi":
                        return "controls/KodiControls.qml"
                    case "qobuz":
                        return "controls/QobuzControls.qml"
                    default:
                        return ""
                    }
                }
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: controlsLoader.source == ""
        text: qsTr("No controls available for this source")
        opacity: 0.6
    }
}
