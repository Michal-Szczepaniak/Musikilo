import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    default property alias content: layout.data

    Layout.fillWidth: true
    padding: 16

    ColumnLayout {
        id: layout
        width: parent.width
        spacing: 10
    }
}
