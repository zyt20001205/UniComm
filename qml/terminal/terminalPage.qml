pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import UniComm
import "../quick"

Terminal {
    id: root

    colors {
        base: global.theme.general.back
        text: global.theme.general.fore
        mid: global.theme.general.stroke
        dark: global.theme.general.strokePressed
    }

    onShowContextMenu: (selection, link, pastable) => {
        contextMenu.selection = selection
        contextMenu.link = link
        contextMenu.pastable = pastable
        contextMenu.popup()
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

            onTriggered: root.paste()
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
