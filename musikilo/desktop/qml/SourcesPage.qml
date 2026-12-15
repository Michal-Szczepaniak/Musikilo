import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "SourceTypes.js" as SourceTypes

ContentPage {
    property string iconName: "network-server-symbolic"

    title: qsTr("Sources")

    ListView {
        id: sourcesList
        anchors.fill: parent
        clip: true
        model: settingsManager.plugins
        ScrollBar.vertical: ScrollBar {}

        delegate: ListItem {
            readonly property var settings: settingsManager.getPluginSettings(modelData)
            readonly property var type: SourceTypes.find(settings.plugin)
            readonly property bool active: settingsManager.currentPlugin === modelData

            width: ListView.view.width
            text: qsTr("%1 (%2)").arg(settings.name).arg(type ? type.name : settings.plugin)
            font.bold: active
            highlighted: active
            icon.name: type && type.iconName ? type.iconName : ""
            icon.source: type && type.iconSource ? type.iconSource : ""
            icon.color: highlighted ? palette.highlightedText : palette.text
            onClicked: settingsManager.currentPlugin = modelData

            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: contextMenu.popup()
            }

            Menu {
                id: contextMenu

                MenuItem {
                    text: qsTr("Edit")
                    icon.name: "document-edit"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: sourceDialog.openEdit(modelData)
                }

                MenuItem {
                    text: qsTr("Test")
                    icon.name: "network-connect"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: settingsManager.testPlugin(modelData)
                }

                MenuItem {
                    text: qsTr("Remove")
                    icon.name: "edit-delete"
                    icon.color: highlighted ? palette.highlightedText : palette.text
                    onTriggered: removeDialog.ask(modelData, settings.name)
                }
            }
        }
    }

    Label {
        anchors.centerIn: parent
        visible: sourcesList.count === 0
        text: qsTr("Add a source to start listening")
        opacity: 0.6
    }

    footer: PlainToolBar {
        RowLayout {
            ToolButton {
                text: qsTr("Add source")
                icon.name: "list-add"
                icon.color: palette.buttonText
                display: AbstractButton.TextBesideIcon
                onClicked: sourceDialog.openNew()
            }
        }
    }

    SourceDialog {
        id: sourceDialog
    }

    Dialog {
        id: removeDialog

        property string pluginCode

        function ask(code, name) {
            pluginCode = code
            removeLabel.text = qsTr("Remove source “%1”?").arg(name)
            open()
        }

        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Remove source")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: settingsManager.removePlugin(pluginCode)

        Label {
            id: removeLabel
        }
    }
}
