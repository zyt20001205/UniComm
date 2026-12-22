pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import UniComm

TerminalItem {
    id: root
    property alias colors: root.palette

    Rectangle {
        visible: root.activeFocus && preeditInput.length > 0 && height > 0
        x: Math.min(root.cursorRect.x, root.width - width)
        y: root.cursorRect.y
        width: Math.min(preeditInput.implicitWidth, root.width)
        height: root.cursorRect.height
        clip: true
        color: root.palette.base

        TextInput {
            id: preeditInput
            anchors.fill: parent
            enabled: false
            readOnly: true
            rightPadding: 1
            font: root.font
            text: root.preedit.text
            verticalAlignment: TextInput.AlignVCenter
            color: root.palette.text
            cursorPosition: Math.max(0, root.preedit.cursor)
            cursorVisible: root.preedit.cursor >= 0
            cursorDelegate: Rectangle {
                visible: preeditInput.cursorVisible
                width: 1
                color: root.preedit.color.valid ? root.preedit.color : preeditInput.color
            }
        }
    }

    ScrollBar {
        minimumSize: Math.min(1, 20 / Math.max(1, height))
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        z: 10

        palette {
            mid: root.palette.mid
            dark: root.palette.dark
        }
        size: root.scrollSize
        position: root.scrollPosition

        onPositionChanged: {
            if (pressed && position !== root.scrollPosition) root.scrollPosition = position
        }
    }
}
