pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property DocumentModule documentModule

    function contextMenuShow(): void {
        contextMenu.popup()
    }

    function gotoShow(documentUrl: url, index: utf16Index): void {
        gotoDialog.documentUrl = documentUrl
        gotoDialog.index = index
        gotoDialog.open()
    }

    function renameShow(documentUrl: url, index: utf16Index, oldName: string): void {
        renameDialog.documentUrl = documentUrl
        renameDialog.index = index
        renameDialog.oldName = oldName
        renameDialog.open()
    }

    function saveShow(documentUrl: url, documentName: string): void {
        saveDialog.documentUrl = documentUrl
        saveDialog.documentName = documentName
        saveDialog.open()
    }

    Dialog {
        id: gotoDialog
        parent: mainScreen
        anchors.centerIn: parent
        popupType: Popup.Item
        width: 600
        modal: true
        title: qsTr("Goto Line[:Character]")
        standardButtons: Dialog.Ok | Dialog.Cancel
        property url documentUrl
        property utf16Index index

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            gotoField.text = (gotoDialog.index.line + 1) + ":" + gotoDialog.index.character
            gotoField.forceActiveFocus()
            gotoField.selectAll()
        }
        onAccepted: {
            const parts = gotoField.text.split(":")
            const line = parseInt(parts[0]) - 1
            const character = parts.length > 1 ? parseInt(parts[1]) : 0
            root.documentModule.indexSet(gotoDialog.documentUrl, { line: line, character: character })
        }

        TextField {
            id: gotoField
            width: parent.width

            onAccepted: gotoDialog.accept()
            Keys.onEscapePressed: gotoDialog.reject()
        }
    }

    Dialog {
        id: renameDialog
        parent: mainScreen
        anchors.centerIn: parent
        popupType: Popup.Item
        width: 600
        modal: true
        title: qsTr("Rename Symbol")
        standardButtons: Dialog.Ok | Dialog.Cancel
        property url documentUrl
        property utf16Index index
        property string oldName

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            renameField.text = renameDialog.oldName
            renameField.forceActiveFocus()
            renameField.selectAll()
        }
        onAccepted: {
            const newName = renameField.text
            if (newName !== "" && newName !== renameDialog.oldName) {
                root.documentModule.renameRequest(renameDialog.documentUrl, renameDialog.index, newName)
            }
        }

        TextField {
            id: renameField
            width: parent.width

            onAccepted: renameDialog.accept()
            Keys.onEscapePressed: renameDialog.reject()
        }
    }

    Dialog {
        id: saveDialog
        parent: mainScreen
        anchors.centerIn: parent
        popupType: Popup.Item
        width: 600
        modal: true
        title: qsTr("Save and Exit")
        standardButtons: Dialog.Yes | Dialog.No | Dialog.Cancel
        property url documentUrl
        property string documentName
        property int closeDecision: Dialog.Cancel

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
            closeDecision = Dialog.Cancel
        }
        onClosed: {
            mainOverlay.widgetCount -= 1
            if (closeDecision !== Dialog.Cancel)
                root.documentModule.documentClose(documentUrl, closeDecision === Dialog.Yes)
        }
        onAccepted: closeDecision = Dialog.Yes

        Label {
            text: qsTr("Do you want to save changes to " + saveDialog.documentName + "?")
        }

        Component.onCompleted: {
            saveDialog.standardButton(Dialog.No).clicked.connect(function () {
                saveDialog.closeDecision = Dialog.No
            })
        }
    }

    Menu {
        id: contextMenu
        parent: mainOverlay
        popupType: Popup.Item
        focus: false
        implicitWidth: 300
        property var menuSession

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: menuSession = root.documentModule.menuLoad("editor")

        MenuItem {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/play.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.successFore3
                }

                Label {
                    text: qsTr("Run")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Shift+F10"
                }
            }

            onTriggered: global.threadpoolModule.threadStart(RunMode.Run, contextMenu.menuSession.documentUrl)
        }

        MenuItem {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/bug.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.successFore3
                }

                Label {
                    text: qsTr("Debug")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Shift+F9"
                }
            }

            onTriggered: global.threadpoolModule.threadStart(RunMode.Debug, contextMenu.menuSession.documentUrl)
        }

        MenuSeparator {
        }

        FoldingMenu {
            menuSession: contextMenu.menuSession
        }

        MenuItem {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/brush.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: contextMenu.menuSession ? contextMenu.menuSession.text ? qsTr("Reformat Selected") : qsTr("Reformat") : false
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+Alt+L"
                }
            }

            onTriggered: {
                if (contextMenu.menuSession.text) {
                    root.documentModule.rangeFormattingRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.range)
                } else {
                    root.documentModule.formattingRequest(contextMenu.menuSession.documentUrl)
                }
            }
        }

        MenuItem {
            text: qsTr("Rename")
            icon.source: "qrc:/icon/rename.svg"
            icon.width: 16; icon.height: 16

            onTriggered: root.documentModule.prepareRenameRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.index)
        }

        Menu {
            title: qsTr("Navigation")
            icon.source: "qrc:/icon/location.svg"
            icon.width: 16; icon.height: 16
            enabled: contextMenu.menuSession ? contextMenu.menuSession.navigation : false

            MenuItem {
                text: qsTr("Definition(s)")

                onTriggered: root.documentModule.definitionRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.index)
            }

            MenuItem {
                text: qsTr("References(s)")

                onTriggered: root.documentModule.referencesRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.index)
            }

            MenuItem {
                text: qsTr("Implementation(s)")

                onTriggered: root.documentModule.implementationRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.index)
            }

            MenuItem {
                text: qsTr("Type Definition(s)")

                onTriggered: root.documentModule.typeDefinitionRequest(contextMenu.menuSession.documentUrl, contextMenu.menuSession.index)
            }
        }

        MenuSeparator {
        }

        MenuItem {
            id: addWatchItem
            text: qsTr("Add Watch")
            icon.source: "qrc:/icon/eye.svg"
            icon.width: 16; icon.height: 16
            enabled: contextMenu.menuSession ? contextMenu.menuSession.text : false

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) {
                        mainTooltip.text = ""
                    }
                }
                onPointChanged: {
                    if (!addWatchItem.enabled) {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Nothing selected")
                    }
                }
            }

            onTriggered: global.watchModule.dialog.expressionShow(contextMenu.menuSession.documentUrl, contextMenu.menuSession.text)
        }

        MenuItem {
            id: runHereItem
            readonly property var selection: root.documentModule.selection
            text: qsTr("Run Here")
            icon.source: "qrc:/icon/debugContinue.svg"
            icon.width: 16; icon.height: 16
            enabled: global.debugModule.currentThread.length > 0 && selection.line !== undefined

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) {
                        mainTooltip.text = ""
                    }
                }
                onPointChanged: {
                    if (global.debugModule.currentThread.length === 0) {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("No debug sessions")
                    }
                }
            }

            onTriggered: global.threadpoolModule.interpreterStateSet(
                global.debugModule.currentThread, InterpreterState.RunToCursor,
                root.documentModule.focusedUrl, selection.line)
        }

        MenuSeparator {
        }

        Menu {
            title: qsTr("Open In")
            icon.source: "qrc:/icon/open.svg"
            icon.width: 16; icon.height: 16

            MenuItem {
                text: qsTr("Explorer")
                icon.source: "qrc:/icon/folder.svg"
                icon.width: 16; icon.height: 16

                onTriggered: global.fileModule.fileOpenInExplorer(contextMenu.menuSession.documentUrl)
            }

            MenuItem {
                text: qsTr("Application")
                icon.source: "qrc:/icon/apps.svg"
                icon.width: 16; icon.height: 16

                onTriggered: global.fileModule.fileOpenInApplication(contextMenu.menuSession.documentUrl)
            }
        }

        MenuItem {
            text: qsTr("Property")
            icon.source: "qrc:/icon/property.svg"
            icon.width: 16; icon.height: 16

            onTriggered: global.fileModule.dialog.propertyShow(contextMenu.menuSession.documentUrl)
        }
    }
}
