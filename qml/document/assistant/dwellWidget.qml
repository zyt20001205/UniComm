pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

Item {
    id: root
    required property QtObject dwellWidget
    readonly property alias actionMenu: codeActionMenu
    readonly property alias spellingMenu: suggestionMenu

    Menu {
        id: codeActionMenu
        parent: mainOverlay
        popupType: Popup.Item
        width: {
            let widest = 0
            for (let i = 0; i < count; ++i)
                widest = Math.max(widest, itemAt(i).implicitWidth)
            return Math.min(600, Math.max(implicitWidth, widest + leftPadding + rightPadding))
        }
        onAboutToShow: codeActions.model = []
        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Connections {
            target: global.documentModule
            enabled: codeActionMenu.visible
            function onResponseCodeAction(documentUrl, result) {
                codeActions.model = result
            }
        }

        MenuItem {
            text: qsTr("No fixes available")
            visible: codeActions.count === 0
            height: visible ? implicitHeight : -(ListView.view?.spacing ?? 0)
            enabled: false
        }

        Instantiator {
            id: codeActions
            model: []
            delegate: MenuItem {
                required property var modelData
                text: modelData.title
                enabled: root.dwellWidget.codeActionEnabled(modelData)
                onTriggered: root.dwellWidget.codeActionAccept(modelData)
            }
            onObjectAdded: (index, object) => codeActionMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => codeActionMenu.removeItem(object)
        }
    }

    Menu {
        id: suggestionMenu
        parent: mainOverlay
        popupType: Popup.Item
        property string word

        onAboutToShow: suggestionItems.model = global.nuspellModule.suggest(word, 5)
        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Instantiator {
            id: suggestionItems
            model: []
            delegate: MenuItem {
                required property string modelData
                text: modelData
                onTriggered: root.dwellWidget.suggestionAccept(modelData)
            }
            onObjectAdded: (index, object) => suggestionMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => suggestionMenu.removeItem(object)
        }
    }
}
