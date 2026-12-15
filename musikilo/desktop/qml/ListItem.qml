import QtQuick
import QtQuick.Controls

ItemDelegate {
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    topPadding: 8
    bottomPadding: 8

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.15)
    }
}
