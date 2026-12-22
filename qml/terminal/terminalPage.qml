pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import UniComm

TerminalItem {
    id: terminalItem

    onShowContextMenu: (selection, link, pastable) => {
        contextMenu.selection = selection
        contextMenu.link = link
        contextMenu.pastable = pastable
        contextMenu.popup()
    }

    Rectangle {
        visible: terminalItem.activeFocus && preeditInput.length > 0 && height > 0
        x: Math.min(terminalItem.cursorRect.x, terminalItem.width - width)
        y: terminalItem.cursorRect.y
        width: Math.min(preeditInput.implicitWidth, terminalItem.width)
        height: terminalItem.cursorRect.height
        clip: true
        color: global.theme.general.back

        TextInput {
            id: preeditInput
            anchors.fill: parent
            enabled: false
            readOnly: true
            rightPadding: 1
            font: terminalItem.font
            text: terminalItem.preedit.text
            verticalAlignment: TextInput.AlignVCenter
            color: global.theme.general.fore
            cursorPosition: Math.max(0, terminalItem.preedit.cursor)
            cursorVisible: terminalItem.preedit.cursor >= 0
            cursorDelegate: Rectangle {
                visible: preeditInput.cursorVisible
                width: 1
                color: terminalItem.preedit.color.valid ? terminalItem.preedit.color : preeditInput.color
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
            mid: global.theme.general.stroke
            dark: global.theme.general.strokePressed
        }
        size: terminalItem.scrollSize
        position: terminalItem.scrollPosition

        onPositionChanged: {
            if (pressed && position !== terminalItem.scrollPosition) terminalItem.scrollPosition = position
        }
    }

    Menu {
        id: contextMenu
        parent: mainOverlay
        popupType: Popup.Item
        property string selection
        property url link
        property bool pastable

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: qsTr("Copy")
            enabled: contextMenu.selection.length > 0
            icon.source: "qrc:/icon/copy.svg"
            icon.width: 16; icon.height: 16

            onTriggered: global.fileModule.copyToClipboard(contextMenu.selection)
        }

        MenuItem {
            text: qsTr("Paste")
            enabled: contextMenu.pastable
            icon.source: "qrc:/icon/paste.svg"
            icon.width: 16; icon.height: 16

            onTriggered: terminalItem.paste()
        }

        Menu {
            title: qsTr("Link")
            enabled: contextMenu.link.toString().length > 0
            icon.source: "qrc:/icon/link.svg"
            icon.width: 16; icon.height: 16

            MenuItem {
                text: qsTr("Copy")
                icon.source: "qrc:/icon/copy.svg"
                icon.width: 16; icon.height: 16

                onTriggered: global.fileModule.copyToClipboard(contextMenu.link.toString())
            }

            MenuItem {
                text: qsTr("Open")
                icon.source: "qrc:/icon/link.svg"
                icon.width: 16; icon.height: 16

                onTriggered: global.documentModule.documentOpen(contextMenu.link)
            }

            MenuItem {
                text: qsTr("Open Externally")
                icon.source: "qrc:/icon/open.svg"
                icon.width: 16; icon.height: 16

                onTriggered: Qt.openUrlExternally(contextMenu.link)
            }
        }
    }
}
