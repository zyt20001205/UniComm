pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

Item {
    Menu {
        id: codeActionMenu
        parent: mainOverlay
        popupType: Popup.Item
        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: qsTr("No fixes available")
            visible: codeActions.count === 0
            height: visible ? implicitHeight : 0
            enabled: false
        }

        Instantiator {
            id: codeActions
            model: []
            delegate: MenuItem {
                required property var modelData
                text: modelData.title
            }
            onObjectAdded: (index, object) => codeActionMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => codeActionMenu.removeItem(object)
        }
    }

    Menu {
        id: suggestionMenu
        parent: mainOverlay
        popupType: Popup.Item
        property list<string> suggestions

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Instantiator {
            model: suggestionMenu.suggestions.slice(0, 5)
            delegate: MenuItem {
                required property string modelData
                text: modelData
            }
            onObjectAdded: (index, object) => suggestionMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => suggestionMenu.removeItem(object)
        }
    }
}
