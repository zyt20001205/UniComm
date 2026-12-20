pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SettingModule settingModule
    readonly property bool hasConflict: Object.keys(root.settingModule?.conflict ?? {}).length > 0

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        SplitView {
            Layout.fillWidth: true; Layout.fillHeight: true
            orientation: Qt.Horizontal

            handle: Item {
                implicitWidth: 5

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
                property int page: SettingModule.Shortcut
                property string group

                selectionModel: ItemSelectionModel {
                    model: treeView.model
                    onCurrentChanged: (current, previous) => {
                        if (!current.valid || model.hasChildren(current)) return
                        treeView.page = model.data(current, SettingModule.PageRole)
                        treeView.group = model.data(current, SettingModule.GroupRole)
                    }
                }

                Component.onCompleted: {
                    const shortcuts = model.index(0, 0)
                    expand(0)
                    selectionModel.setCurrentIndex(model.index(0, 0, shortcuts), ItemSelectionModel.ClearAndSelect)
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
                SplitView.fillWidth: true; SplitView.minimumWidth: 320
                currentIndex: treeView.page

                ShortcutPage {
                    settingModule: root.settingModule
                    group: treeView.group
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        RowLayout {
            Layout.fillWidth: true

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("OK")
                highlighted: true
                enabled: !root.hasConflict
                onClicked: {
                    root.settingModule.apply()
                    root.settingModule.accept()
                }
            }

            Button {
                text: qsTr("Cancel")
                flat: true
                onClicked: root.settingModule.reject()
            }

            Button {
                text: qsTr("Apply")
                flat: true
                enabled: !root.hasConflict && (root.settingModule?.modified ?? false)
                onClicked: root.settingModule.apply()
            }
        }
    }
}
