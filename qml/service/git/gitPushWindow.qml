import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property GitPushWindow gitPushWindow
    property bool hasOutgoing: false

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        SplitView {
            id: splitView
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
                SplitView.preferredWidth: (splitView.width - 5) / 2
                clip: true
                model: root.gitPushWindow.log
                acceptedButtons: Qt.NoButton
                selectionBehavior: TableView.SelectRows
                selectionMode: TableView.SingleSelection
                selectionModel: ItemSelectionModel {
                    model: treeView.model
                    onCurrentChanged: (current, previous) => {
                        const revision = model.data(current, GitPushWindow.RevisionRole) ?? ""
                        root.gitPushWindow.showGet(revision, current.valid && !current.parent.valid)
                    }
                }
                readonly property string selectedRevision: model.data(selectionModel.currentIndex, GitPushWindow.RevisionRole) ?? ""
                Keys.onEscapePressed: selectionModel.clear()

                Connections {
                    target: root.gitPushWindow

                    function onLogUpdated() {
                        const repo = treeView.model.index(0, 0)
                        root.hasOutgoing = repo.valid && treeView.model.rowCount(repo) > 0
                        if (!repo.valid) return
                        Qt.callLater(() => {
                            treeView.expand(0)
                            treeView.selectionModel.setCurrentIndex(repo, ItemSelectionModel.ClearAndSelect)
                        })
                    }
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
                    implicitWidth: treeView.width; implicitHeight: 24
                    leftPadding: 11 + depth * 24; rightPadding: 6 + treeScrollBar.width
                    topPadding: 0; bottomPadding: 0
                    focusPolicy: Qt.NoFocus
                    highlighted: current

                    onClicked: {
                        treeView.forceActiveFocus()
                        treeView.selectionModel.setCurrentIndex(treeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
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

                            TapHandler {
                                enabled: node.hasChildren
                                gesturePolicy: TapHandler.DragWithinBounds
                                onTapped: {
                                    treeView.forceActiveFocus()
                                    treeView.selectionModel.setCurrentIndex(treeView.index(node.row, 0), ItemSelectionModel.ClearAndSelect)
                                    treeView.toggleExpanded(node.row)
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: node.model.display
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }

                        Label {
                            visible: node.depth === 0
                            Layout.leftMargin: 6
                            Layout.maximumWidth: treeView.width / 2
                            text: node.model.target ?? ""
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                    }
                }

                TapHandler {
                    acceptedButtons: Qt.LeftButton
                    onTapped: {
                        if (treeView.cellAtPosition(treeView.contentItem.mapFromItem(treeView, point.position)).y < 0)
                            treeView.selectionModel.clear()
                    }
                }
            }

            GitFileView {
                SplitView.fillWidth: true
                fileModel: root.gitPushWindow.show
                base: treeView.selectionModel.currentIndex.parent.valid ? "" : treeView.selectedRevision
                revision: base.length > 0 ? "HEAD" : treeView.selectedRevision
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight

            Button {
                text: qsTr("Push")
                highlighted: true
                enabled: root.hasOutgoing && global.gitModule.gitStatus === GitOperationState.Idle
                onClicked: global.gitModule.push()
            }

            Button {
                text: qsTr("Cancel")
                onClicked: root.gitPushWindow.close()
            }
        }
    }
}
