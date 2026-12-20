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

    Menu {
        id: editMenu
        title: "&Edit"
        popupType: Popup.Window
        implicitWidth: 300
        property var menuSession
        readonly property int historyMenuMaximumHeight: 400

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: editMenu.menuSession = global.documentModule.menuLoad("edit")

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
        }

        MenuItem {
            id: editCutItem
            enabled: editMenu.menuSession ? editMenu.menuSession.copiable : false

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

            onTriggered: global.documentModule.menuCall("cut")
        }

        MenuItem {
            id: editCopyItem
            enabled: editMenu.menuSession ? editMenu.menuSession.copiable : false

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

            onTriggered: global.documentModule.menuCall("copy")
        }

        MenuItem {
            id: editPasteItem
            enabled: editMenu.menuSession ? editMenu.menuSession.pastable : false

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

            onTriggered: global.documentModule.menuCall("paste")
        }

        MenuSeparator {
        }

        MenuItem {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/search.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Search")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+F"
                }
            }

            onTriggered: global.documentModule.menuCall("search")
        }

        MenuItem {
            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/replace.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Replace")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+R"
                }
            }

            onTriggered: global.documentModule.menuCall("replace")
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
        id: navPrevShortcut
        sequence: global.shortcutModule.config.navigation.prev
        onActivated: navPrevItem.triggered()
    }

    Shortcut {
        id: navNextShortcut
        sequence: global.shortcutModule.config.navigation.next
        onActivated: navNextItem.triggered()
    }

    Menu {
        id: navMenu
        title: "&Nav"
        popupType: Popup.Window
        implicitWidth: 300
        property var menuSession

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: navMenu.menuSession = global.documentModule.menuLoad("nav")

        MenuItem {
            id: navPrevItem
            enabled: global.documentModule.canGoBack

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

            onTriggered: global.documentModule.navigationPrev()
        }

        MenuItem {
            id: navNextItem
            enabled: global.documentModule.canGoForward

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

            onTriggered: global.documentModule.navigationNext()
        }

        MenuSeparator {
        }

        MenuItem {
            enabled: navMenu.menuSession ? navMenu.menuSession.navigation : false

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
            }

            onTriggered: global.documentModule.definitionRequest(navMenu.menuSession.documentUrl, navMenu.menuSession.index)
        }

        MenuItem {
            enabled: navMenu.menuSession ? navMenu.menuSession.navigation : false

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
            }

            onTriggered: global.documentModule.referencesRequest(navMenu.menuSession.documentUrl, navMenu.menuSession.index)
        }

        MenuItem {
            enabled: navMenu.menuSession ? navMenu.menuSession.navigation : false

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
            }

            onTriggered: global.documentModule.implementationRequest(navMenu.menuSession.documentUrl, navMenu.menuSession.index)
        }

        MenuItem {
            enabled: navMenu.menuSession ? navMenu.menuSession.navigation : false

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
            }

            onTriggered: global.documentModule.typeDefinitionRequest(navMenu.menuSession.documentUrl, navMenu.menuSession.index)
        }
    }

    Shortcut {
        sequence: "Ctrl+Space"
        onActivated: {
            codeMenu.menuSession = global.documentModule.menuLoad("code")
            codeCompletionItem.triggered()
        }
    }

    Shortcut {
        sequence: "Ctrl+Alt+L"
        onActivated: {
            codeMenu.menuSession = global.documentModule.menuLoad("code")
            codeReformatItem.triggered()
        }
    }

    Shortcut {
        sequence: "Ctrl+Num++"
        onActivated: global.documentModule.foldCurrent(global.documentModule.focusedUrl, ScintillaFoldAction.Expand)
    }

    Shortcut {
        sequence: "Ctrl+Alt+Num++"
        onActivated: global.documentModule.foldRecursively(global.documentModule.focusedUrl, ScintillaFoldAction.Expand)
    }

    Shortcut {
        sequence: "Ctrl+Shift+Num++"
        onActivated: global.documentModule.foldAll(global.documentModule.focusedUrl, ScintillaFoldAction.Expand)
    }

    Shortcut {
        sequence: "Ctrl+Num+-"
        onActivated: global.documentModule.foldCurrent(global.documentModule.focusedUrl, ScintillaFoldAction.Contract)
    }

    Shortcut {
        sequence: "Ctrl+Alt+Num+-"
        onActivated: global.documentModule.foldRecursively(global.documentModule.focusedUrl, ScintillaFoldAction.Contract)
    }

    Shortcut {
        sequence: "Ctrl+Shift+Num+-"
        onActivated: global.documentModule.foldAll(global.documentModule.focusedUrl, ScintillaFoldAction.Contract)
    }

    Menu {
        id: codeMenu
        title: "&Code"
        popupType: Popup.Window
        implicitWidth: 300
        property var menuSession

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: codeMenu.menuSession = global.documentModule.menuLoad("code")

        MenuItem {
            id: codeCompletionItem

            contentItem: RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12; anchors.rightMargin: 12

                IconImage {
                    source: "qrc:/icon/completion.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    color: global.theme.general.fore
                }

                Label {
                    text: qsTr("Completion")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+Space"
                }
            }

            onTriggered: global.documentModule.completionRequest(codeMenu.menuSession.documentUrl, codeMenu.menuSession.index)
        }

        MenuItem {
            id: codeReformatItem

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
                    text: codeMenu.menuSession ? codeMenu.menuSession.text ? qsTr("Reformat Selected") : qsTr("Reformat") : false
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Ctrl+Alt+L"
                }
            }

            onTriggered: {
                if (codeMenu.menuSession.text) {
                    global.documentModule.rangeFormattingRequest(codeMenu.menuSession.documentUrl, codeMenu.menuSession.range)
                } else {
                    global.documentModule.formattingRequest(codeMenu.menuSession.documentUrl)
                }
            }
        }

        FoldingMenu {
            popupType: Popup.Window
            menuSession: codeMenu.menuSession

            onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        }
    }

    Shortcut {
        sequence: "Shift+F10"
        onActivated: {
            execMenu.menuSession = global.documentModule.menuLoad("exec")
            execRunItem.triggered()
        }
    }

    Shortcut {
        sequence: "Shift+F9"
        onActivated: {
            execMenu.menuSession = global.documentModule.menuLoad("exec")
            execDebugItem.triggered()
        }
    }

    Menu {
        id: execMenu
        title: "E&xec"
        popupType: Popup.Window
        implicitWidth: 300
        property var menuSession

        onOpened: contentItem.Window.window.flags |= Qt.WindowDoesNotAcceptFocus
        onAboutToShow: execMenu.menuSession = global.documentModule.menuLoad("exec")

        MenuItem {
            id: execRunItem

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
                    text: qsTr("Run ") + (execMenu.menuSession ? execMenu.menuSession.documentName : "")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Shift+F10"
                }
            }

            onTriggered: global.threadpoolModule.threadStart(RunMode.Run, execMenu.menuSession.documentUrl)
        }

        MenuItem {
            id: execDebugItem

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
                    text: qsTr("Debug ") + (execMenu.menuSession ? execMenu.menuSession.documentName : "")
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: "Shift+F9"
                }
            }

            onTriggered: global.threadpoolModule.threadStart(RunMode.Debug, execMenu.menuSession.documentUrl)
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
