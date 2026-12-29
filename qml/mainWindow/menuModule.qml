pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Dialogs
import QtQuick.Layouts

import UniComm

MenuBar {
    id: root
    required property MenuModule menuModule
    spacing: 5
    leftPadding: 12; rightPadding: 24; topPadding: 0; bottomPadding: 0

    background: Rectangle {
        color: global.theme.general.back

        Button {
            id: themeButton
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 24; height: 24
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            checkable: true
            icon.source: checked ? "qrc:/icon/checkmark.svg" :
                global.theme.mode === 0 ? "qrc:/icon/themeDark.svg" : "qrc:/icon/themeLight.svg"
            icon.width: 16; icon.height: 16

            onToggled: {
                if (!checked) {
                    global.mainWindow.themeSet(global.theme.mode === 0 ? 1 : 0)
                }
            }

            Timer {
                interval: 1000
                running: parent.checked
                onTriggered: parent.checked = false
            }
        }
    }

    Shortcut {
        id: openFileShortcut
        sequence: global.shortcutModule.config.workspace.openFile
        onActivated: openFileItem.triggered()
    }

    Shortcut {
        id: openWorkspaceShortcut
        sequence: global.shortcutModule.config.workspace.openWorkspace
        onActivated: openWorkspaceItem.triggered()
    }

    Shortcut {
        id: saveWorkspaceShortcut
        sequence: global.shortcutModule.config.workspace.saveWorkspace
        onActivated: saveWorkspaceItem.triggered()
    }

    Shortcut {
        id: saveWorkspaceAsShortcut
        sequence: global.shortcutModule.config.workspace.saveWorkspaceAs
        onActivated: saveWorkspaceAsItem.triggered()
    }

    Menu {
        id: fileMenu
        title: "&File"
        popupType: Popup.Window
        implicitWidth: 300

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus

        MenuItem {
            id: openFileItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/document.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Open File")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: openFileShortcut.nativeText
                }
            }

            onTriggered: openFileItemDialog.open()

            FileDialog {
                id: openFileItemDialog
                fileMode: FileDialog.OpenFile
                nameFilters: ["All files (*)"]
                onAccepted: global.documentModule.documentOpen(selectedFile)
            }
        }

        MenuItem {
            id: openWorkspaceItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/home.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Open Workspace")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: openWorkspaceShortcut.nativeText
                }
            }

            onTriggered: Qt.callLater(() => global.mainWindow.workspaceOpen())
        }

        MenuItem {
            id: saveWorkspaceItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/save.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Save Workspace")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: saveWorkspaceShortcut.nativeText
                }
            }

            onTriggered: global.mainWindow.workspaceSave("")
        }

        MenuItem {
            id: saveWorkspaceAsItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/saveAs.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Save Workspace As")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: saveWorkspaceAsShortcut.nativeText
                }
            }

            onTriggered: saveDialog.open()

            FileDialog {
                id: saveDialog
                currentFolder: StandardPaths.standardLocations(StandardPaths.DesktopLocation)[0]
                fileMode: FileDialog.SaveFile
                nameFilters: ["Json (*.json)"]
                currentFile: currentFolder + "/config.json"
                onAccepted: global.mainWindow.workspaceSave(selectedFile)
            }
        }
    }

    Shortcut {
        id: editDuplicateShortcut
        sequence: global.shortcutModule.config.edit.duplicate
        onActivated: global.documentModule.actionSet(DocumentAction.Duplicate)
    }

    Shortcut {
        id: editSearchShortcut
        sequence: global.shortcutModule.config.edit.search
        onActivated: global.documentModule.actionSet(DocumentAction.Search)
    }

    Shortcut {
        id: editReplaceShortcut
        sequence: global.shortcutModule.config.edit.replace
        onActivated: global.documentModule.actionSet(DocumentAction.Replace)
    }

    Shortcut {
        id: editSearchWorkspaceShortcut
        sequence: global.shortcutModule.config.edit.searchWorkspace
        onActivated: global.documentModule.actionSet(DocumentAction.SearchWorkspace)
    }

    Menu {
        id: editMenu
        title: "&Edit"
        popupType: Popup.Window
        implicitWidth: 300
        property var cutState
        property var copyState
        property var pasteState
        property var duplicateState
        property var searchState
        property var replaceState
        readonly property int historyMenuMaximumHeight: 400

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: {
            cutState = global.documentModule.actionGet(DocumentAction.Cut)
            copyState = global.documentModule.actionGet(DocumentAction.Copy)
            pasteState = global.documentModule.actionGet(DocumentAction.Paste)
            duplicateState = global.documentModule.actionGet(DocumentAction.Duplicate)
            searchState = global.documentModule.actionGet(DocumentAction.Search)
            replaceState = global.documentModule.actionGet(DocumentAction.Replace)
        }

        Menu {
            id: editUndoMenu
            title: qsTr("Undo")
            popupType: Popup.Window
            enabled: global.undoModule.canUndo
            implicitWidth: 300
            implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                     editMenu.historyMenuMaximumHeight)
            icon.source: "qrc:/icon/undo.svg"
            icon.width: 16; icon.height: 16

            onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
            onAboutToShow: editUndoInstantiator.model = global.undoModule.undoHistory()

            Instantiator {
                id: editUndoInstantiator
                model: []
                delegate: MenuItem {
                    required property var modelData
                    text: qsTr("%1. %2").arg(modelData.steps).arg(modelData.text)
                    onTriggered: global.undoModule.undoTo(modelData.targetIndex)
                }

                onObjectAdded: (index, object) => editUndoMenu.addItem(object)
                onObjectRemoved: (index, object) => editUndoMenu.removeItem(object)
            }
        }

        Menu {
            id: editRedoMenu
            title: qsTr("Redo")
            popupType: Popup.Window
            enabled: global.undoModule.canRedo
            implicitWidth: 300
            implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                     editMenu.historyMenuMaximumHeight)
            icon.source: "qrc:/icon/redo.svg"
            icon.width: 16; icon.height: 16

            onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
            onAboutToShow: editRedoInstantiator.model = global.undoModule.redoHistory()

            Instantiator {
                id: editRedoInstantiator
                model: []
                delegate: MenuItem {
                    required property var modelData
                    text: qsTr("%1. %2").arg(modelData.steps).arg(modelData.text)
                    onTriggered: global.undoModule.redoTo(modelData.targetIndex)
                }

                onObjectAdded: (index, object) => editRedoMenu.addItem(object)
                onObjectRemoved: (index, object) => editRedoMenu.removeItem(object)
            }
        }

        MenuSeparator {
            visible: editCutItem.visible || editCopyItem.visible || editPasteItem.visible || editDuplicateItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: editCutItem
            visible: editMenu.cutState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.cutState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/cut.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editCutItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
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

            onTriggered: global.documentModule.actionSet(DocumentAction.Cut)
        }

        MenuItem {
            id: editCopyItem
            visible: editMenu.copyState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.copyState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/copy.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editCopyItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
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

            onTriggered: global.documentModule.actionSet(DocumentAction.Copy)
        }

        MenuItem {
            id: editPasteItem
            visible: editMenu.pasteState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.pasteState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/paste.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editPasteItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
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

            onTriggered: global.documentModule.actionSet(DocumentAction.Paste)
        }

        MenuItem {
            id: editDuplicateItem
            visible: editMenu.duplicateState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.duplicateState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/documentMultiple.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editDuplicateItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Duplicate")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: editDuplicateShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Duplicate)
        }

        MenuSeparator {
            visible: editSearchItem.visible || editReplaceItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: editSearchItem
            visible: editMenu.searchState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.searchState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/search.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editSearchItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Search")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: editSearchShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Search)
        }

        MenuItem {
            id: editReplaceItem
            visible: editMenu.replaceState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: editMenu.replaceState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/replace.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editReplaceItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Replace")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: editReplaceShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Replace)
        }

        MenuSeparator {
        }

        MenuItem {
            id: editSearchWorkspaceItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/search.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: editSearchWorkspaceItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Find in Files…")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: editSearchWorkspaceShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.SearchWorkspace)
        }
    }

    Menu {
        id: viewMenu
        title: "&View"
        popupType: Popup.Window

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.explorerModule)
            text: qsTr("Explorer")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.portModule)
            text: qsTr("Port")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.threadpoolModule)
            text: qsTr("Threadpool")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuSeparator {
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.diagnosticsModule)
            text: qsTr("Diagnostics")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.structureModule)
            text: qsTr("Structure")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuSeparator {
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.breakpointModule)
            text: qsTr("Breakpoint")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.debugModule)
            text: qsTr("Debug")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.watchModule)
            text: qsTr("Watch")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuSeparator {
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.logModule)
            text: qsTr("Log")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.gitModule)
            text: qsTr("Git")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.serviceModule)
            text: qsTr("Services")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }

        Menu {
            id: terminalMenu
            title: qsTr("Terminal")
            popupType: Popup.Window

            onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus

            MenuItem {
                text: qsTr("Manage")

                onTriggered: global.terminalModule.terminalManage()
            }

            MenuSeparator {
            }

            Instantiator {
                id: terminalInstantiator
                model: global.terminalModule.terminals
                delegate: MenuItem {
                    required property var modelData
                    text: modelData.name
                    onTriggered: global.terminalModule.terminalOpen(modelData.id)
                }

                onObjectAdded: (index, object) => terminalMenu.insertItem(index + 2, object)
                onObjectRemoved: (index, object) => terminalMenu.removeItem(object)
            }
        }

        MenuSeparator {
        }

        MenuItem {
            readonly property var dockAction: root.menuModule.toggleActionGet(global.agentModule)
            text: qsTr("Agent")
            checkable: true
            checked: dockAction.checked

            onTriggered: dockAction.toggle()
        }
    }

    Shortcut {
        id: navGotoShortcut
        sequence: global.shortcutModule.config.navigate.goto
        onActivated: global.documentModule.actionSet(DocumentAction.Goto)
    }

    Shortcut {
        id: navPrevShortcut
        sequence: global.shortcutModule.config.navigate.prev
        onActivated: global.documentModule.actionSet(DocumentAction.Prev)
    }

    Shortcut {
        id: navNextShortcut
        sequence: global.shortcutModule.config.navigate.next
        onActivated: global.documentModule.actionSet(DocumentAction.Next)
    }

    Shortcut {
        id: navDefinitionShortcut
        sequence: global.shortcutModule.config.navigate.definition
        onActivated: global.documentModule.actionSet(DocumentAction.Definition)
    }

    Shortcut {
        id: navReferencesShortcut
        sequence: global.shortcutModule.config.navigate.references
        onActivated: global.documentModule.actionSet(DocumentAction.References)
    }

    Shortcut {
        id: navImplementationShortcut
        sequence: global.shortcutModule.config.navigate.implementation
        onActivated: global.documentModule.actionSet(DocumentAction.Implementation)
    }

    Shortcut {
        id: navTypeDefinitionShortcut
        sequence: global.shortcutModule.config.navigate.typeDefinition
        onActivated: global.documentModule.actionSet(DocumentAction.TypeDefinition)
    }

    Menu {
        id: navMenu
        title: "&Navigate"
        popupType: Popup.Window
        implicitWidth: 300

        // navigate
        property var gotoState
        property bool prevState
        property bool nextState

        // code
        property var definitionState
        property var referencesState
        property var implementationState
        property var typeDefinitionState

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: {
            // navigate
            gotoState = global.documentModule.actionGet(DocumentAction.Goto)
            prevState = global.documentModule.actionGet(DocumentAction.Prev)
            nextState = global.documentModule.actionGet(DocumentAction.Next)

            // code
            definitionState = global.documentModule.actionGet(DocumentAction.Definition)
            referencesState = global.documentModule.actionGet(DocumentAction.References)
            implementationState = global.documentModule.actionGet(DocumentAction.Implementation)
            typeDefinitionState = global.documentModule.actionGet(DocumentAction.TypeDefinition)
        }

        MenuItem {
            id: navGotoItem
            visible: navMenu.gotoState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: navMenu.gotoState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/location.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: navGotoItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Go to Line")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navGotoShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Goto)
        }

        MenuSeparator {
            visible: navGotoItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: navPrevItem
            enabled: navMenu.prevState

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/arrowLeft.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: navPrevItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Prev")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navPrevShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Prev)
        }

        MenuItem {
            id: navNextItem
            enabled: navMenu.nextState

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/arrowRight.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: navNextItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Next")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navNextShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Next)
        }

        MenuSeparator {
            visible: navDefinitionItem.visible || navReferencesItem.visible || navImplementationItem.visible || navTypeDefinitionItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        MenuItem {
            id: navDefinitionItem
            visible: navMenu.definitionState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: navMenu.definitionState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Item {
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16;
                }

                Label {
                    text: qsTr("Definition(s)")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navDefinitionShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Definition)
        }

        MenuItem {
            id: navReferencesItem
            visible: navMenu.referencesState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: navMenu.referencesState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Item {
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16;
                }

                Label {
                    text: qsTr("Reference(s)")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navReferencesShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.References)
        }

        MenuItem {
            id: navImplementationItem
            visible: navMenu.implementationState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: navMenu.implementationState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Item {
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16;
                }

                Label {
                    text: qsTr("Implementation(s)")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navImplementationShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Implementation)
        }

        MenuItem {
            id: navTypeDefinitionItem
            visible: navMenu.typeDefinitionState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: navMenu.typeDefinitionState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                Item {
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16;
                }

                Label {
                    text: qsTr("Type Definition(s)")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: navTypeDefinitionShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.TypeDefinition)
        }
    }

    Shortcut {
        id: codeCompletionShortcut
        sequence: global.shortcutModule.config.code.completion
        onActivated: global.documentModule.actionSet(DocumentAction.Completion)
    }

    Shortcut {
        id: codeReformatShortcut
        sequence: global.shortcutModule.config.code.reformat
        onActivated: global.documentModule.actionSet(DocumentAction.Reformat)
    }

    Shortcut {
        id: codeCommentShortcut
        sequence: global.shortcutModule.config.code.comment
        onActivated: global.documentModule.actionSet(DocumentAction.Comment)
    }

    Shortcut {
        id: codeRenameShortcut
        sequence: global.shortcutModule.config.code.rename
        onActivated: global.documentModule.actionSet(DocumentAction.Rename)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.expand
        onActivated: global.documentModule.actionSet(DocumentAction.Expand)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.expandRecursively
        onActivated: global.documentModule.actionSet(DocumentAction.ExpandRecursively)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.expandAll
        onActivated: global.documentModule.actionSet(DocumentAction.ExpandAll)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.collapse
        onActivated: global.documentModule.actionSet(DocumentAction.Collapse)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.collapseRecursively
        onActivated: global.documentModule.actionSet(DocumentAction.CollapseRecursively)
    }

    Shortcut {
        sequence: global.shortcutModule.config.code.collapseAll
        onActivated: global.documentModule.actionSet(DocumentAction.CollapseAll)
    }

    Menu {
        id: codeMenu
        title: "&Code"
        popupType: Popup.Window
        implicitWidth: 300

        // editor
        property bool copiable

        // folding
        property var expandState

        // code
        property var completionState
        property var reformatState
        property var commentState
        property var renameState

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: {
            // editor
            copiable = global.documentModule.actionGet(DocumentAction.Copy) === true

            // folding
            expandState = global.documentModule.actionGet(DocumentAction.Expand)

            // code
            completionState = global.documentModule.actionGet(DocumentAction.Completion)
            reformatState = global.documentModule.actionGet(DocumentAction.Reformat)
            commentState = global.documentModule.actionGet(DocumentAction.Comment)
            renameState = global.documentModule.actionGet(DocumentAction.Rename)
        }

        MenuItem {
            id: codeCompletionItem
            visible: codeMenu.completionState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: codeMenu.completionState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/completion.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: codeCompletionItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Completion")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: codeCompletionShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Completion)
        }

        MenuItem {
            id: codeReformatItem
            visible: codeMenu.reformatState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: codeMenu.reformatState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/brush.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: codeReformatItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: codeMenu.copiable ? qsTr("Reformat Selected") : qsTr("Reformat")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: codeReformatShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Reformat)
        }

        MenuItem {
            id: codeCommentItem
            visible: codeMenu.commentState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: codeMenu.commentState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/chat.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: codeCommentItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Comment")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: codeCommentShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Comment)
        }

        MenuItem {
            id: codeRenameItem
            visible: codeMenu.renameState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: codeMenu.renameState === true

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/rename.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: codeRenameItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Rename")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: codeRenameShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Rename)
        }

        MenuSeparator {
            visible: codeCompletionItem.visible || codeReformatItem.visible || codeCommentItem.visible || codeRenameItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        FoldingMenu {
            enabled: codeMenu.expandState === true
            popupType: Popup.Window

            onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        }
    }

    Shortcut {
        id: execRunShortcut
        sequence: global.shortcutModule.config.exec.run
        onActivated: global.documentModule.actionSet(DocumentAction.Run)
    }

    Shortcut {
        id: execDebugShortcut
        sequence: global.shortcutModule.config.exec.debug
        onActivated: global.documentModule.actionSet(DocumentAction.Debug)
    }

    Shortcut {
        id: execTerminateShortcut
        sequence: global.shortcutModule.config.exec.terminate
        enabled: execMenu.running || execMenu.paused
        autoRepeat: false
        onActivated: global.threadpoolModule.threadStatusSet(global.debugModule.currentThread, ThreadStatus.Terminating)
    }

    Shortcut {
        id: execResumeShortcut
        sequence: global.shortcutModule.config.exec.resume
        enabled: execMenu.paused
        onActivated: global.threadpoolModule.interpreterStateSet(global.debugModule.currentThread, InterpreterState.Resume)
    }

    Shortcut {
        id: execPauseShortcut
        sequence: global.shortcutModule.config.exec.pause
        enabled: execMenu.running
        onActivated: global.threadpoolModule.interpreterStateSet(global.debugModule.currentThread, InterpreterState.Pause)
    }

    Shortcut {
        id: execStepOverShortcut
        sequence: global.shortcutModule.config.exec.stepOver
        enabled: execMenu.paused
        onActivated: global.threadpoolModule.interpreterStateSet(global.debugModule.currentThread, InterpreterState.StepOver)
    }

    Shortcut {
        id: execStepIntoShortcut
        sequence: global.shortcutModule.config.exec.stepInto
        enabled: execMenu.paused
        onActivated: global.threadpoolModule.interpreterStateSet(global.debugModule.currentThread, InterpreterState.StepInto)
    }

    Shortcut {
        id: execStepOutShortcut
        sequence: global.shortcutModule.config.exec.stepOut
        enabled: execMenu.paused
        onActivated: global.threadpoolModule.interpreterStateSet(global.debugModule.currentThread, InterpreterState.StepOut)
    }

    Shortcut {
        id: execRunToCursorShortcut
        sequence: global.shortcutModule.config.exec.runToCursor
        enabled: execMenu.running || execMenu.paused
        onActivated: global.documentModule.actionSet(DocumentAction.RunToCursor)
    }

    Shortcut {
        id: execToggleBreakpointShortcut
        sequence: global.shortcutModule.config.exec.toggleBreakpoint
        autoRepeat: false
        onActivated: global.documentModule.actionSet(DocumentAction.ToggleBreakpoint)
    }

    Menu {
        id: execMenu
        title: "E&xec"
        popupType: Popup.Window
        implicitWidth: 300

        // document
        property string documentName

        // execution
        property var runState
        property var debugState

        // debug
        readonly property var thread: global.threadpoolModule.threads[global.debugModule.currentThread]
        readonly property bool running: thread?.mode === RunMode.Debug && thread.status === ThreadStatus.Running
        readonly property bool paused: thread?.mode === RunMode.Debug && thread.status === ThreadStatus.Paused
        property var runToCursorState
        property var toggleBreakpointState

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: {
            // document
            documentName = global.documentModule.actionGet(DocumentAction.DocumentName) ?? ""

            // execution
            runState = global.documentModule.actionGet(DocumentAction.Run)
            debugState = global.documentModule.actionGet(DocumentAction.Debug)

            // debug
            runToCursorState = global.documentModule.actionGet(DocumentAction.RunToCursor)
            toggleBreakpointState = global.documentModule.actionGet(DocumentAction.ToggleBreakpoint)
        }

        MenuItem {
            id: execRunItem
            visible: execMenu.runState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: execMenu.runState === true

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
                    text: qsTr("Run ") + execMenu.documentName
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: execRunShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Run)
        }

        MenuItem {
            id: execDebugItem
            visible: execMenu.debugState != null
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: execMenu.debugState === true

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
                    text: qsTr("Debug ") + execMenu.documentName
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: execDebugShortcut.nativeText
                }
            }

            onTriggered: global.documentModule.actionSet(DocumentAction.Debug)
        }

        MenuSeparator {
            visible: execRunItem.visible || execDebugItem.visible
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
        }

        component DebugItem: MenuItem {
            id: item
            required property Shortcut hotkey
            enabled: hotkey.enabled

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: item.icon.source
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: item.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: item.text
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: item.hotkey.nativeText
                }
            }

            onTriggered: hotkey.activated()
        }

        DebugItem {
            text: qsTr("Terminate")
            icon.source: "qrc:/icon/stop.svg"
            hotkey: execTerminateShortcut
        }

        DebugItem {
            text: qsTr("Resume")
            icon.source: "qrc:/icon/play.svg"
            hotkey: execResumeShortcut
        }

        DebugItem {
            text: qsTr("Pause")
            icon.source: "qrc:/icon/pause.svg"
            hotkey: execPauseShortcut
        }

        DebugItem {
            text: qsTr("Step Over")
            icon.source: "qrc:/icon/debugStepOver.svg"
            hotkey: execStepOverShortcut
        }

        DebugItem {
            text: qsTr("Step Into")
            icon.source: "qrc:/icon/debugStepInto.svg"
            hotkey: execStepIntoShortcut
        }

        DebugItem {
            text: qsTr("Step Out")
            icon.source: "qrc:/icon/debugStepOut.svg"
            hotkey: execStepOutShortcut
        }

        DebugItem {
            text: qsTr("Run to Cursor")
            icon.source: "qrc:/icon/debugContinue.svg"
            hotkey: execRunToCursorShortcut
            enabled: hotkey.enabled && execMenu.runToCursorState === true
        }

        DebugItem {
            text: qsTr("Toggle Breakpoint")
            icon.source: "qrc:/icon/breakpoint.svg"
            hotkey: execToggleBreakpointShortcut
            enabled: hotkey.enabled && execMenu.toggleBreakpointState === true
        }
    }

    Menu {
        id: gitMenu
        title: "&Git"
        popupType: Popup.Window
        enabled: global.serviceModule.git.available
        readonly property bool repoIdle: global.serviceModule.git.hasRepo && global.gitModule.gitStatus === GitOperationState.Idle

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus

        MenuItem {
            id: fetchItem
            enabled: gitMenu.repoIdle
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/arrowDownLeft.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: fetchItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Fetch")
                }

                Item {
                    Layout.fillWidth: true
                }
            }

            onTriggered: global.gitModule.fetch()
        }

        MenuItem {
            id: commitItem
            enabled: gitMenu.repoIdle
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/gitCommit.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: commitItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Commit")
                }

                Item {
                    Layout.fillWidth: true
                }
            }

            onTriggered: global.gitCommitModule.commitShow()
        }

        MenuItem {
            id: pushItem
            enabled: gitMenu.repoIdle
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/arrowUpRight.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: pushItem.enabled ? global.theme.general.fore : global.theme.general.foreDisabled
                }

                Label {
                    text: qsTr("Push")
                }

                Item {
                    Layout.fillWidth: true
                }
            }

            onTriggered: global.gitModule.pushShow()
        }

        MenuSeparator {
        }

        MenuItem {
            text: qsTr("Manage…")
            icon.source: "qrc:/icon/settings.svg"
            icon.width: 16; icon.height: 16

            onTriggered: global.serviceModule.git.manage()
        }
    }

    Menu {
        id: settingsMenu
        title: "&Settings"
        popupType: Popup.Window

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus

        MenuItem {
            text: qsTr("Preferences…")
            icon.source: "qrc:/icon/settings.svg"
            icon.width: 16; icon.height: 16

            onTriggered: global.settingModule.open()
        }
    }
}
