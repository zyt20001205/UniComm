import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

Item {
    id: root
    required property url source

    function timeText(milliseconds) {
        const seconds = Math.floor(milliseconds / 1000)
        const minutes = Math.floor(seconds / 60)
        const hours = Math.floor(minutes / 60)
        const mm = hours ? String(minutes % 60).padStart(2, "0") : String(minutes)
        return (hours ? hours + ":" : "") + mm + ":" + String(seconds % 60).padStart(2, "0")
    }

    MediaPlayer {
        id: player
        source: root.source
        audioOutput: AudioOutput {
        }
        videoOutput: video
        onPositionChanged: (position) => {
            if (!progress.pressed && player.duration > 0) progress.value = position / player.duration
        }
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            VideoOutput {
                id: video
                anchors.fill: parent
                visible: player.hasVideo
            }
            Label {
                anchors.centerIn: parent
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                visible: player.error !== MediaPlayer.NoError
                text: player.errorString
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                flat: true
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                Layout.preferredWidth: 24; Layout.preferredHeight: 24
                icon.width: 16; icon.height: 16
                icon.source: player.playing ? "qrc:/icon/pause.svg" : "qrc:/icon/play.svg"
                Accessible.name: player.playing ? qsTr("Pause") : qsTr("Play")
                enabled: player.error === MediaPlayer.NoError
                onClicked: player.playing ? player.pause() : player.play()
            }
            Slider {
                id: progress
                Layout.fillWidth: true
                enabled: player.seekable && player.duration > 0
                Accessible.name: qsTr("Playback position")
                onPressedChanged: if (!pressed && enabled) player.position = Math.round(value * player.duration)
                onMoved: if (!pressed) player.position = Math.round(value * player.duration)
            }
            Label {
                text: root.timeText(progress.pressed ? progress.value * player.duration : player.position)
                    + " / " + root.timeText(player.duration)
            }
            Button {
                id: rateButton
                flat: true
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                Layout.preferredWidth: implicitContentWidth + 8; Layout.preferredHeight: 24
                Layout.rightMargin: 8
                text: player.playbackRate + "×"
                onClicked: {
                    const position = mainOverlay.mapFromGlobal(rateButton.mapToGlobal(width, 0))
                    rateMenu.popup(position.x - rateMenu.implicitWidth, position.y - rateMenu.implicitHeight)
                }
            }
        }
    }

    Menu {
        id: rateMenu
        parent: mainOverlay
        popupType: Popup.Item
        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Repeater {
            model: [0.5, 1, 1.25, 1.5, 2]
            delegate: MenuItem {
                required property real modelData
                text: modelData + "×"
                enabled: player.playbackRate !== modelData
                onTriggered: player.playbackRate = modelData
            }
        }
    }
}
