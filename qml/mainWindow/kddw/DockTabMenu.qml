import QtQuick
import QtQuick.Controls
import UniComm

Menu {
    id: root
    required property MainWindow mainWindow
    property string dockName
    popupType: Popup.Item

    Connections {
        target: root.mainWindow
        function onDockTabMenuRequested(uniqueName, globalPosition, docked, floating, canDock, canFloat) {
            root.dockName = uniqueName
            dockedItem.checked = docked
            dockedItem.enabled = floating && canDock
            floatItem.checked = floating
            floatItem.enabled = !floating && canFloat
            const pos = root.parent.mapFromGlobal(globalPosition)
            root.popup(pos.x, pos.y)
        }
    }

    MenuItem {
        id: dockedItem
        text: qsTr("Docked")
        checkable: true
        onTriggered: root.mainWindow.dockFloatingSet(root.dockName, false)
    }

    MenuItem {
        id: floatItem
        text: qsTr("Float")
        checkable: true
        onTriggered: root.mainWindow.dockFloatingSet(root.dockName, true)
    }
}
