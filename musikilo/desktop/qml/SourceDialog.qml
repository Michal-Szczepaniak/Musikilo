import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "SourceTypes.js" as SourceTypes

Dialog {
    id: dialog

    property string editedCode: ""
    property var values: ({})
    readonly property bool editing: editedCode !== ""
    readonly property var type: SourceTypes.all[typeBox.currentIndex]
    readonly property string code: editing ? editedCode : nameField.text.toLowerCase().replace(/ /g, "-")
    readonly property bool canAccept: nameField.acceptableInput && (editing || !settingsManager.hasPlugin(code))

    function openNew() {
        editedCode = ""
        values = {}
        nameField.text = ""
        typeBox.currentIndex = 0
        open()
    }

    function openEdit(pluginCode) {
        var settings = settingsManager.getPluginSettings(pluginCode)
        editedCode = pluginCode
        values = settings
        nameField.text = settings.name
        typeBox.currentIndex = SourceTypes.all.indexOf(SourceTypes.find(settings.plugin))
        open()
    }

    function setValue(key, value) {
        values[key] = value
        valuesChanged()
    }

    function localPath(url) {
        return decodeURIComponent(url.toString().replace(/^file:\/\//, ""))
    }

    anchors.centerIn: Overlay.overlay
    width: 480
    contentHeight: form.implicitHeight
    modal: true
    title: editing ? qsTr("Edit source") : qsTr("Add source")

    onAccepted: {
        var settings = { plugin: type.code, name: nameField.text }
        for (var field of type.fields)
            settings[field.key] = values[field.key] !== undefined ? values[field.key] : SourceTypes.defaultValue(field)

        settingsManager.setPluginSettings(code, settings)
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("OK")
            enabled: dialog.canAccept
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }

        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }

    ColumnLayout {
        id: form
        width: parent.width
        spacing: 6

        Label {
            text: qsTr("Type")
        }

        ComboBox {
            id: typeBox
            Layout.fillWidth: true
            enabled: !dialog.editing
            model: SourceTypes.all
            textRole: "name"
        }

        Label {
            text: qsTr("Name")
        }

        TextField {
            id: nameField
            Layout.fillWidth: true
            enabled: !dialog.editing
            validator: RegularExpressionValidator { regularExpression: /[0-9A-Za-z ]+/ }
        }

        Label {
            visible: !dialog.editing && settingsManager.hasPlugin(dialog.code)
            text: qsTr("Name already in use")
            color: "#da4453"
        }

        Repeater {
            model: dialog.visible ? dialog.type.fields : []

            Loader {
                readonly property var field: modelData

                Layout.fillWidth: true
                visible: !field.visibleWhen || dialog.values[field.visibleWhen] === true || dialog.values[field.visibleWhen] === "true"
                sourceComponent: {
                    switch (field.type) {
                    case "switch":
                        return switchEditor
                    case "choice":
                        return choiceEditor
                    case "folder":
                        return folderEditor
                    default:
                        return textEditor
                    }
                }
            }
        }
    }

    Component {
        id: textEditor

        ColumnLayout {
            Label {
                text: field.label
            }

            TextField {
                Layout.fillWidth: true
                placeholderText: field.placeholder || ""
                echoMode: field.type === "password" ? TextInput.Password : TextInput.Normal
                Component.onCompleted: text = dialog.values[field.key] || ""
                onTextEdited: dialog.setValue(field.key, text)
            }
        }
    }

    Component {
        id: switchEditor

        CheckBox {
            text: field.label
            Component.onCompleted: checked = dialog.values[field.key] === true || dialog.values[field.key] === "true"
            onToggled: dialog.setValue(field.key, checked)
        }
    }

    Component {
        id: choiceEditor

        ColumnLayout {
            Label {
                text: field.label
            }

            ComboBox {
                Layout.fillWidth: true
                model: field.options
                Component.onCompleted: currentIndex = parseInt(dialog.values[field.key]) || 0
                onActivated: index => dialog.setValue(field.key, index)
            }
        }
    }

    Component {
        id: folderEditor

        ColumnLayout {
            Label {
                text: field.label
            }

            RowLayout {
                TextField {
                    id: folderField
                    Layout.fillWidth: true
                    onTextChanged: dialog.setValue(field.key, text)
                    Component.onCompleted: text = dialog.values[field.key] || dialog.localPath(StandardPaths.writableLocation(StandardPaths.MusicLocation))
                }

                Button {
                    text: qsTr("Browse…")
                    icon.name: "document-open-folder"
                    icon.color: palette.buttonText
                    onClicked: folderDialog.open()
                }
            }

            FolderDialog {
                id: folderDialog
                currentFolder: "file://" + folderField.text
                onAccepted: folderField.text = dialog.localPath(selectedFolder)
            }
        }
    }
}
