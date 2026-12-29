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
        implicitWidth: 300

        // document
        property url documentUrl

        // editor
        property var cutState
        property var copyState
        property var pasteState
        property var duplicateState

        // folding
        property var expandState

        // code
        property var reformatState
        property var renameState
        property var definitionState
        property var referencesState
        property var implementationState
        property var typeDefinitionState

        // execution
        property var runState
        property var debugState

        // debug
        property var watchState
        property var runToCursorState

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            // document
            documentUrl = root.documentModule.actionGet(DocumentAction.DocumentUrl) ?? ""

            // editor
            cutState = root.documentModule.actionGet(DocumentAction.Cut)
            copyState = root.documentModule.actionGet(DocumentAction.Copy)
            pasteState = root.documentModule.actionGet(DocumentAction.Paste)
            duplicateState = root.documentModule.actionGet(DocumentAction.Duplicate)

            // folding
            expandState = root.documentModule.actionGet(DocumentAction.Expand)

            // code
            reformatState = root.documentModule.actionGet(DocumentAction.Reformat)
            renameState = root.documentModule.actionGet(DocumentAction.Rename)
            definitionState = root.documentModule.actionGet(DocumentAction.Definition)
            referencesState = root.documentModule.actionGet(DocumentAction.References)
            implementationState = root.documentModule.actionGet(DocumentAction.Implementation)
            typeDefinitionState = root.documentModule.actionGet(DocumentAction.TypeDefinition)

            // execution
            runState = root.documentModule.actionGet(DocumentAction.Run)
            debugState = root.documentModule.actionGet(DocumentAction.Debug)

            // debug
            watchState = root.documentModule.actionGet(DocumentAction.Watch)
            runToCursorState = root.documentModule.actionGet(DocumentAction.RunToCursor)
        }

        MenuItem {
            id: cutItem
            visible: contextMenu.cutState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.cutState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/cut.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: cutItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Cut")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+X"
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Cut)
        }

        MenuItem {
            id: copyItem
            visible: contextMenu.copyState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.copyState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/copy.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: copyItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Copy")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+C"
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Copy)
        }

        MenuItem {
            id: pasteItem
            visible: contextMenu.pasteState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.pasteState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/paste.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: pasteItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Paste")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+V"
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Paste)
        }

        MenuItem {
            id: duplicateItem
            visible: contextMenu.duplicateState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.duplicateState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/documentMultiple.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: duplicateItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Duplicate")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: KeySequence.nativeText(global.shortcutModule.config.edit.duplicate)
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Duplicate)
        }

        MenuSeparator {
            visible: cutItem.visible || copyItem.visible || pasteItem.visible || duplicateItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: runItem
            visible: contextMenu.runState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.runState === true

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
                    text: KeySequence.nativeText(global.shortcutModule.config.exec.run)
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Run)
        }

        MenuItem {
            id: debugItem
            visible: contextMenu.debugState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.debugState === true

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
                    text: KeySequence.nativeText(global.shortcutModule.config.exec.debug)
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Debug)
        }

        MenuSeparator {
            visible: runItem.visible || debugItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: reformatItem
            visible: contextMenu.reformatState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.reformatState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/brush.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: reformatItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: contextMenu.copyState === true ? qsTr("Reformat Selected") : qsTr("Reformat")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: KeySequence.nativeText(global.shortcutModule.config.code.reformat)
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Reformat)
        }

        MenuItem {
            id: renameItem
            visible: contextMenu.renameState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.renameState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/rename.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: renameItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Rename")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: KeySequence.nativeText(global.shortcutModule.config.code.rename)
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.Rename)
        }

        MenuSeparator {
            visible: reformatItem.visible || renameItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        Menu {
            id: gotoMenu
            title: qsTr("Go To")
            implicitWidth: 350
            readonly property var shortcuts: global.shortcutModule.config.navigate
            icon.source: "qrc:/icon/location.svg"
            icon.width: 16; icon.height: 16
            enabled: contextMenu.definitionState === true
                     || contextMenu.referencesState === true
                     || contextMenu.implementationState === true
                     || contextMenu.typeDefinitionState === true

            MenuItem {
                visible: contextMenu.definitionState != null
                height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
                enabled: contextMenu.definitionState === true

                contentItem: RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Label {
                        text: qsTr("Definition(s)")
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: KeySequence.nativeText(gotoMenu.shortcuts.definition)
                    }
                }

                onTriggered: root.documentModule.actionSet(DocumentAction.Definition)
            }

            MenuItem {
                visible: contextMenu.referencesState != null
                height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
                enabled: contextMenu.referencesState === true

                contentItem: RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Label {
                        text: qsTr("Reference(s)")
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: KeySequence.nativeText(gotoMenu.shortcuts.references)
                    }
                }

                onTriggered: root.documentModule.actionSet(DocumentAction.References)
            }

            MenuItem {
                visible: contextMenu.implementationState != null
                height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
                enabled: contextMenu.implementationState === true

                contentItem: RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Label {
                        text: qsTr("Implementation(s)")
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: KeySequence.nativeText(gotoMenu.shortcuts.implementation)
                    }
                }

                onTriggered: root.documentModule.actionSet(DocumentAction.Implementation)
            }

            MenuItem {
                visible: contextMenu.typeDefinitionState != null
                height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
                enabled: contextMenu.typeDefinitionState === true

                contentItem: RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12; anchors.rightMargin: 12

                    Label {
                        text: qsTr("Type Definition(s)")
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: KeySequence.nativeText(gotoMenu.shortcuts.typeDefinition)
                    }
                }

                onTriggered: root.documentModule.actionSet(DocumentAction.TypeDefinition)
            }
        }

        MenuSeparator {
        }

        FoldingMenu {
            enabled: contextMenu.expandState === true
        }

        MenuSeparator {
            visible: addWatchItem.visible || runHereItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: addWatchItem
            text: qsTr("Add Watch")
            icon.source: "qrc:/icon/eye.svg"
            icon.width: 16; icon.height: 16
            visible: contextMenu.watchState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.watchState === true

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

            onTriggered: root.documentModule.actionSet(DocumentAction.Watch)
        }

        MenuItem {
            id: runHereItem
            text: qsTr("Run Here")
            icon.source: "qrc:/icon/debugContinue.svg"
            icon.width: 16; icon.height: 16
            visible: contextMenu.runToCursorState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: contextMenu.runToCursorState === true

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) {
                        mainTooltip.text = ""
                    }
                }
                onPointChanged: {
                    if (!runHereItem.enabled) {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("No debug sessions")
                    }
                }
            }

            onTriggered: root.documentModule.actionSet(DocumentAction.RunToCursor)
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

                onTriggered: global.fileModule.fileOpenInExplorer(contextMenu.documentUrl)
            }

            MenuItem {
                text: qsTr("Application")
                icon.source: "qrc:/icon/apps.svg"
                icon.width: 16; icon.height: 16

                onTriggered: global.fileModule.fileOpenInApplication(contextMenu.documentUrl)
            }
        }

        MenuItem {
            text: qsTr("Property")
            icon.source: "qrc:/icon/property.svg"
            icon.width: 16; icon.height: 16

            onTriggered: global.fileModule.dialog.propertyShow(contextMenu.documentUrl)
        }
    }
}
