pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SettingModule settingModule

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
                model: ListModel {
                    ListElement { title: qsTr("Shortcuts") }
                }
                selectionModel: ItemSelectionModel {
                    model: treeView.model
                    Component.onCompleted: setCurrentIndex(model.index(0, 0), ItemSelectionModel.ClearAndSelect)
                }

                ScrollBar.vertical: ScrollBar {
                    id: treeScrollBar
                    minimumSize: Math.min(1, 20 / Math.max(1, height))
                    palette.mid: global.theme.general.stroke
                    palette.dark: global.theme.general.strokePressed
                }

                delegate: ItemDelegate {
                    required property string title
                    required property int row
                    required property int depth
                    required property bool current
                    implicitWidth: treeView.width; implicitHeight: 28
                    leftPadding: 11 + depth * 24; rightPadding: 6 + treeScrollBar.width
                    topPadding: 0; bottomPadding: 0
                    focusPolicy: Qt.NoFocus
                    highlighted: current
                    text: title

                    onClicked: {
                        treeView.forceActiveFocus()
                        treeView.selectionModel.setCurrentIndex(treeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
                    }
                }
            }

            StackLayout {
                SplitView.fillWidth: true; SplitView.minimumWidth: 320
                currentIndex: treeView.currentRow

                ShortcutPage {}
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: qsTr("Restore Defaults")
                flat: true
                enabled: false
            }

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("OK")
                highlighted: true
                onClicked: root.settingModule.accept()
            }

            Button {
                text: qsTr("Cancel")
                flat: true
                onClicked: root.settingModule.reject()
            }

            Button {
                text: qsTr("Apply")
                flat: true
                enabled: false
            }
        }
    }
}
