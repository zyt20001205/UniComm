pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Menu {
    id: root
    required property var menuSession
    title: qsTr("Folding")
    icon.source: "qrc:/icon/fold.svg"
    icon.width: 16; icon.height: 16
    implicitWidth: 350

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Expand")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+NumPad+"
            }
        }

        onTriggered: global.documentModule.foldCurrent(root.menuSession.documentUrl, ScintillaFoldAction.Expand)
    }

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Expand Recursively")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+Alt+NumPad+"
            }
        }

        onTriggered: global.documentModule.foldRecursively(root.menuSession.documentUrl, ScintillaFoldAction.Expand)
    }

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Expand All")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+Shift+NumPad+"
            }
        }

        onTriggered: global.documentModule.foldAll(root.menuSession.documentUrl, ScintillaFoldAction.Expand)
    }

    MenuSeparator {
    }

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Collapse")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+NumPad-"
            }
        }

        onTriggered: global.documentModule.foldCurrent(root.menuSession.documentUrl, ScintillaFoldAction.Contract)
    }

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Collapse Recursively")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+Alt+NumPad-"
            }
        }

        onTriggered: global.documentModule.foldRecursively(root.menuSession.documentUrl, ScintillaFoldAction.Contract)
    }

    MenuItem {
        contentItem: RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12; anchors.rightMargin: 12

            Label {
                text: qsTr("Collapse All")
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "Ctrl+Shift+NumPad-"
            }
        }

        onTriggered: global.documentModule.foldAll(root.menuSession.documentUrl, ScintillaFoldAction.Contract)
    }
}
