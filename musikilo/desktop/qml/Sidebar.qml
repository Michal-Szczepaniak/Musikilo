import QtQuick
import QtQuick.Controls

Pane {
    id: sidebar

    property var pages: []
    property int currentIndex: 0

    padding: 0
    implicitWidth: 96

    background: Rectangle {
        color: palette.window
    }

    ListView {
        anchors.fill: parent
        model: sidebar.pages
        currentIndex: sidebar.currentIndex

        delegate: ItemDelegate {
            width: ListView.view.width
            height: 72
            topInset: 0
            bottomInset: 0
            leftInset: 0
            rightInset: 0
            display: AbstractButton.TextUnderIcon
            icon.name: modelData.iconName
            icon.color: highlighted ? palette.highlightedText : palette.text
            icon.width: 32
            icon.height: 32
            text: modelData.title
            highlighted: index === sidebar.currentIndex
            onClicked: sidebar.currentIndex = index

            background: Rectangle {
                color: highlighted ? palette.highlight
                     : hovered ? Qt.rgba(palette.highlight.r, palette.highlight.g, palette.highlight.b, 0.3)
                     : "transparent"
            }
        }
    }
}
