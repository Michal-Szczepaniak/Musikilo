import QtQuick
import QtQuick.Effects
import QtQuick.Shapes
import QtMultimedia

Item {
    id: turntable

    property string albumArt
    property real recordSize: 300
    readonly property bool playing: player.state === MediaPlayer.PlayingState
    readonly property real progress: player.duration > 0 ? player.position / player.duration : 0

    implicitHeight: recordSize * 1.35

    Image {
        id: record
        x: (turntable.width - width) / 2
        y: turntable.recordSize * 0.35
        width: turntable.recordSize
        height: width
        source: "qrc:/images/record.png"
        sourceSize: Qt.size(width * 2, height * 2)

        FrameAnimation {
            running: turntable.playing
            onTriggered: record.rotation = (record.rotation + frameTime * 36) % 360
        }

        Item {
            anchors.centerIn: parent
            width: parent.width * 0.8
            height: width
            visible: albumImage.status === Image.Ready

            Image {
                id: albumImage
                anchors.fill: parent
                source: turntable.albumArt
                sourceSize: Qt.size(width * 2, height * 2)
                fillMode: Image.PreserveAspectCrop
                visible: false
            }

            Shape {
                id: ringMask
                anchors.fill: parent
                visible: false
                layer.enabled: true
                layer.smooth: true
                layer.samples: 4

                ShapePath {
                    fillRule: ShapePath.OddEvenFill
                    fillColor: "black"
                    strokeWidth: -1

                    PathAngleArc {
                        centerX: ringMask.width / 2
                        centerY: ringMask.height / 2
                        radiusX: ringMask.width / 2
                        radiusY: ringMask.height / 2
                        sweepAngle: 360
                    }

                    PathAngleArc {
                        centerX: ringMask.width / 2
                        centerY: ringMask.height / 2
                        radiusX: ringMask.width * 0.12
                        radiusY: ringMask.height * 0.12
                        sweepAngle: 360
                    }
                }
            }

            MultiEffect {
                anchors.fill: parent
                source: albumImage
                maskEnabled: true
                maskSource: ringMask
                maskThresholdMin: 0.5
                maskSpreadAtMin: 1.0
            }
        }
    }

    Image {
        width: turntable.recordSize * 1.5
        height: width
        x: record.x + record.width / 3
        y: record.y - height / 2.4
        source: "qrc:/images/stylus.png"
        sourceSize: Qt.size(width * 2, height * 2)
        rotation: player.state === MediaPlayer.StoppedState ? -20 : turntable.progress * 23 - 8

        Behavior on rotation {
            RotationAnimation {
                duration: 1000
            }
        }
    }

    TapHandler {
        onTapped: turntable.playing ? player.pause() : player.play()
    }
}
