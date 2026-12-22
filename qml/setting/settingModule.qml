pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SettingModule settingModule
    readonly property int handleWidth: 5
    implicitWidth: treeView.SplitView.minimumWidth + handleWidth + pages.SplitView.minimumWidth

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    SplitView {
        anchors.fill: parent
        orientation: Qt.Horizontal

        handle: Item {
            implicitWidth: root.handleWidth

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top; anchors.bottom: parent.bottom
                width: 1
                color: global.theme.general.stroke
            }
        }

        TreeView {
            id: treeView
            SplitView.preferredWidth: 180; SplitView.minimumWidth: 140
            clip: true
            focus: true
            acceptedButtons: Qt.NoButton
            selectionBehavior: TableView.SelectRows
            selectionMode: TableView.SingleSelection
            model: root.settingModule?.model ?? null

            selectionModel: ItemSelectionModel {
                model: treeView.model
                onCurrentChanged: (current, previous) => {
                    if (!current.valid || model.hasChildren(current)) return
                    root.settingModule.page = model.data(current, SettingModule.PageRole)
                    if (root.settingModule.page === SettingModule.Shortcut)
                        shortcutPage.group = model.data(current, SettingModule.GroupRole)
                }
            }

            Component.onCompleted: {
                expand(0)
                selectionModel.setCurrentIndex(treeView.index(1, 0), ItemSelectionModel.ClearAndSelect)
            }

            ScrollBar.vertical: ScrollBar {
                id: treeScrollBar
                minimumSize: Math.min(1, 20 / Math.max(1, height))
                palette.mid: global.theme.general.stroke
                palette.dark: global.theme.general.strokePressed
            }

            delegate: ItemDelegate {
                id: node
                required property var model
                required property int row
                required property int depth
                required property bool current
                required property bool expanded
                required property bool hasChildren
                implicitWidth: treeView.width; implicitHeight: 28
                leftPadding: 11 + depth * 24; rightPadding: 6 + treeScrollBar.width
                topPadding: 0; bottomPadding: 0
                focusPolicy: Qt.NoFocus
                highlighted: current

                onClicked: {
                    treeView.forceActiveFocus()
                    if (hasChildren) treeView.toggleExpanded(row)
                    else treeView.selectionModel.setCurrentIndex(treeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
                }

                contentItem: RowLayout {
                    spacing: 0

                    Item {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24

                        IconImage {
                            anchors.centerIn: parent
                            width: 16; height: 16
                            visible: node.hasChildren
                            source: node.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                            color: global.theme.general.fore
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: node.model.display
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                    }
                }
            }
        }

        StackLayout {
            id: pages
            SplitView.fillWidth: true; SplitView.minimumWidth: 320
            currentIndex: root.settingModule?.page ?? SettingModule.None

            FontPage {
                settingModule: root.settingModule
            }

            IndentPage {
                settingModule: root.settingModule
            }

            ShortcutPage {
                id: shortcutPage
                settingModule: root.settingModule
            }
        }
    }
}
