import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts
import QtQml.Models

import "../../util"

import UniComm

ColumnLayout {
    id: root
    required property GitFileModel fileModel
    required property string revision
    property string base: ""

    RowLayout {
        Layout.fillWidth: true
        spacing: 0

        Button {
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            flat: true
            icon.source: "qrc:/icon/arrowShuffle.svg"
            icon.width: 16; icon.height: 16
            Layout.preferredWidth: 24; Layout.preferredHeight: 24
            Accessible.name: qsTr("Show Diff")
            enabled: root.revision.length > 0 && showTreeView.fileStatus >= 0
            onClicked: global.gitModule.diffShow(showTreeView.fileStatus, showTreeView.documentUrl, showTreeView.originalUrl, root.revision, root.base)

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) mainTooltip.text = ""
                }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            flat: true
            checkable: true
            checked: root.fileModel.groupByDirectory
            onToggled: root.fileModel.groupByDirectory = checked
            icon.source: "qrc:/icon/groupList.svg"
            icon.width: 16; icon.height: 16
            Layout.preferredWidth: 24; Layout.preferredHeight: 24
            Accessible.name: qsTr("Group by Directory")

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) mainTooltip.text = ""
                }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        Button {
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            flat: true
            icon.source: "qrc:/icon/chevronDownUp.svg"
            icon.width: 16; icon.height: 16
            Layout.preferredWidth: 24; Layout.preferredHeight: 24

            enabled: root.fileModel.groupByDirectory
            onClicked: showTreeView.collapseRecursively()

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) {
                        mainTooltip.text = ""
                    }
                }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = qsTr("Collapse All")
                }
            }
        }

        Button {
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            flat: true
            icon.source: "qrc:/icon/chevronUpDown.svg"
            icon.width: 16; icon.height: 16
            Layout.preferredWidth: 24; Layout.preferredHeight: 24

            enabled: root.fileModel.groupByDirectory
            onClicked: showTreeView.expandRecursively()

            HoverHandler {
                onHoveredChanged: {
                    if (!hovered) {
                        mainTooltip.text = ""
                    }
                }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = qsTr("Expand All")
                }
            }
        }
    }

    TreeView {
        id: showTreeView
        width: parent.width
        clip: true
        acceptedButtons: Qt.NoButton
        selectionBehavior: TableView.SelectRows
        selectionMode: TableView.SingleSelection
        Keys.onEscapePressed: showTreeView.selectionModel.clear()
        model: root.fileModel
        Layout.fillWidth: true; Layout.fillHeight: true
        selectionModel: ItemSelectionModel { model: root.fileModel }
        readonly property int fileStatus: model.data(selectionModel.currentIndex, GitFileModel.StatusRole) ?? -1
        readonly property url documentUrl: model.data(selectionModel.currentIndex, GitFileModel.DocumentUrlRole) ?? ""
        readonly property url originalUrl: model.data(selectionModel.currentIndex, GitFileModel.OriginalUrlRole) ?? ""

        ScrollBar.vertical: ScrollBar {
            id: showScrollBar
            minimumSize: Math.min(1, 20 / Math.max(1, height))
            palette {
                mid: global.theme.general.stroke
                dark: global.theme.general.strokePressed
            }
        }

        component ShowRow: ItemDelegate {
            required property TreeView treeView
            required property var model
            required property bool current
            required property int depth
            required property int row

            implicitWidth: treeView.width; implicitHeight: 24
            rightPadding: 6 + showScrollBar.width
            topPadding: 0; bottomPadding: 0
            focusPolicy: Qt.NoFocus
            highlighted: current
            onClicked: {
                treeView.forceActiveFocus()
                treeView.selectionModel.setCurrentIndex(treeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
            }
        }

        delegate: DelegateChooser {
            role: "documentUrl"

            DelegateChoice {
                roleValue: ""
                delegate: ShowRow {
                    id: folderRow
                    required property bool expanded
                    leftPadding: 11 + depth * 24

                    contentItem: RowLayout {
                        spacing: 0

                        Item {
                            Layout.preferredWidth: 24; Layout.preferredHeight: 24

                            IconImage {
                                anchors.centerIn: parent
                                width: 16; height: 16
                                source: folderRow.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                color: global.theme.general.fore
                            }

                            TapHandler {
                                acceptedButtons: Qt.LeftButton
                                gesturePolicy: TapHandler.DragWithinBounds
                                onTapped: {
                                    showTreeView.forceActiveFocus()
                                    showTreeView.selectionModel.setCurrentIndex(showTreeView.index(folderRow.row, 0), ItemSelectionModel.ClearAndSelect)
                                    showTreeView.toggleExpanded(folderRow.row)
                                }
                            }
                        }

                        IconImage {
                            Layout.preferredWidth: 16; Layout.preferredHeight: 16
                            Layout.leftMargin: 4; Layout.rightMargin: 4
                            source: folderRow.expanded ? "qrc:/icon/fileTypeFolderOpen.svg" : folderRow.model.decoration
                        }

                        Label {
                            Layout.fillWidth: true
                            text: folderRow.model.display
                            textFormat: Text.PlainText
                            color: global.theme.general.fore
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            DelegateChoice {
                delegate: ShowRow {
                    id: fileRow
                    leftPadding: 11 + (root.fileModel.groupByDirectory ? (depth + 1) * 24 : 0)
                    onDoubleClicked: {
                        if (root.revision.length > 0)
                            global.gitModule.diffShow(model.status, model.documentUrl, model.originalUrl, root.revision, root.base)
                    }

                    contentItem: RowLayout {
                        spacing: 0

                        IconImage {
                            Layout.preferredWidth: 16; Layout.preferredHeight: 16
                            Layout.leftMargin: 4; Layout.rightMargin: 4
                            source: fileRow.model.decoration
                        }

                        Label {
                            Layout.fillWidth: root.fileModel.groupByDirectory
                            text: fileRow.model.display
                            textFormat: Text.PlainText
                            color: GitStyle.fileStatusColor(fileRow.model.status)
                            elide: Text.ElideRight
                        }

                        Label {
                            visible: !root.fileModel.groupByDirectory
                            Layout.fillWidth: true; Layout.leftMargin: 6
                            text: fileRow.model.directory ?? ""
                            textFormat: Text.PlainText
                            color: global.theme.general.foreDisabled
                            elide: Text.ElideLeft
                        }
                    }

                    HoverHandler {
                        onHoveredChanged: {
                            if (!hovered) mainTooltip.text = ""
                        }
                        onPointChanged: {
                            mainTooltip.position = fileRow.mapToGlobal(point.position)
                            mainTooltip.text = Qt.enumValueToString(GitFileStatus.Value, fileRow.model.status)
                        }
                    }
                }
            }
        }

        TapHandler {
            acceptedButtons: Qt.LeftButton
            onTapped: {
                if (showTreeView.cellAtPosition(showTreeView.contentItem.mapFromItem(showTreeView, point.position)).y < 0) {
                    showTreeView.forceActiveFocus()
                    showTreeView.selectionModel.clear()
                }
            }
        }
    }
}
