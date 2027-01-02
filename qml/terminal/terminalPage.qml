pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import UniComm
import "../quick"

Terminal {
    id: root
    required property TerminalPage terminalPage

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

    function dialogOpen(title: string): void {
        terminateDialog.terminalTitle = title
        terminateDialog.open()
    }

    function dialogClose(): void {
        terminateDialog.close()
    }

    Dialog {
        id: terminateDialog
        parent: mainScreen
        anchors.centerIn: parent
        popupType: Popup.Item
        width: 480
        modal: true
        title: qsTr("Close Terminal")
        standardButtons: Dialog.Ok | Dialog.Cancel
        property string terminalTitle

        onAboutToShow: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onAboutToHide: mainOverlay.widgetCount -= 1
        onAccepted: root.terminalPage.closeApprove()
        Component.onCompleted: standardButton(Dialog.Ok).text = qsTr("Terminate")

        Label {
            width: terminateDialog.availableWidth
            text: qsTr("The thread in %1 is still running. Terminate it and close the terminal?").arg(terminateDialog.terminalTitle)
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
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
