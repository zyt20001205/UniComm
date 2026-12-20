pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Menu {
    id: root
    title: qsTr("Folding")
    icon.source: "qrc:/icon/fold.svg"
    icon.width: 16; icon.height: 16
    implicitWidth: 350
    readonly property var shortcuts: global.shortcutModule.config.code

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
                text: KeySequence.nativeText(root.shortcuts.expand)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.Expand)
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
                text: KeySequence.nativeText(root.shortcuts.expandRecursively)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.ExpandRecursively)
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
                text: KeySequence.nativeText(root.shortcuts.expandAll)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.ExpandAll)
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
                text: KeySequence.nativeText(root.shortcuts.collapse)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.Collapse)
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
                text: KeySequence.nativeText(root.shortcuts.collapseRecursively)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.CollapseRecursively)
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
                text: KeySequence.nativeText(root.shortcuts.collapseAll)
            }
        }

        onTriggered: global.documentModule.actionSet(DocumentAction.CollapseAll)
    }
}
