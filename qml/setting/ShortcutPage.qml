pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm
import "../quick"

Item {
    id: root
    required property SettingModule settingModule
    required property string group
    readonly property var conflicts: root.settingModule?.conflict[root.group] ?? ({})
    readonly property var actions: ({
        workspace: {
            openFile: qsTr("Open File"),
            openWorkspace: qsTr("Open Workspace"),
            saveWorkspace: qsTr("Save Workspace"),
            saveWorkspaceAs: qsTr("Save Workspace As"),
            maximize: qsTr("Maximize"),
            debug: qsTr("Debug")
        }
    })

    MouseArea {
        anchors.fill: parent
        onPressed: root.forceActiveFocus()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24

        Label {
            text: qsTr("Shortcuts")
            font: FontStyle.subtitle
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Click a field, then press the new shortcut.")
            font: FontStyle.body
            color: global.theme.general.stroke
            wrapMode: Text.Wrap
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        ScrollView {
            id: scrollView
            Layout.fillWidth: true; Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth
            rightPadding: scrollBar.width

            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: ScrollBar {
                id: scrollBar
                policy: ScrollBar.AsNeeded
                minimumSize: Math.min(1, 20 / Math.max(1, height))
                palette.mid: global.theme.general.stroke
                palette.dark: global.theme.general.strokePressed
            }

            ColumnLayout {
                width: scrollView.availableWidth

                Repeater {
                    model: Object.keys(root.actions[root.group] ?? {})

                    delegate: RowLayout {
                        id: row
                        required property string modelData
                        readonly property var conflictTitles: (root.conflicts[row.modelData] ?? [])
                            .map(action => root.actions[action.group]?.[action.key] ?? action.key)
                        Layout.fillWidth: true

                        Label {
                            id: actionLabel
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignTop
                            Layout.preferredHeight: editor.implicitHeight
                            verticalAlignment: Text.AlignVCenter
                            text: root.actions[root.group][row.modelData]
                            elide: Text.ElideRight
                        }

                        ColumnLayout {
                            Layout.fillWidth: false
                            Layout.preferredWidth: scrollView.availableWidth / 2

                            ShortcutEdit {
                                id: editor
                                Layout.fillWidth: true
                                Accessible.name: actionLabel.text
                                Accessible.description: conflictLabel.text
                                defaultSequence: global.shortcutModule.default[root.group][row.modelData]
                                sequence: root.settingModule?.draft[root.group]?.[row.modelData] ?? ""
                                onValueCommitted: (value) => root.settingModule.draft[root.group][row.modelData] = value
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                visible: row.conflictTitles.length > 0

                                IconImage {
                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.preferredWidth: editor.iconSize; Layout.preferredHeight: editor.iconSize
                                    source: "qrc:/icon/error.svg"
                                    color: global.theme.general.dangerBack3
                                }

                                Label {
                                    id: conflictLabel
                                    Layout.fillWidth: true
                                    text: row.conflictTitles.length ? qsTr("Already used by %1").arg(row.conflictTitles.join(", ")) : ""
                                    font: FontStyle.caption
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                    color: global.theme.general.dangerFore3
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
