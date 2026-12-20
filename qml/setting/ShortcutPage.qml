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
        workspace: [
            { key: "openFile", title: qsTr("Open File") },
            { key: "openWorkspace", title: qsTr("Open Workspace") },
            { key: "saveWorkspace", title: qsTr("Save Workspace") },
            { key: "saveWorkspaceAs", title: qsTr("Save Workspace As") },
            { key: "maximize", title: qsTr("Maximize") },
            { key: "debug", title: qsTr("Debug") }
        ],
        edit: [
            { key: "duplicate", title: qsTr("Duplicate") },
            { key: "search", title: qsTr("Search") },
            { key: "replace", title: qsTr("Replace") },
            { key: "searchWorkspace", title: qsTr("Find in Files") }
        ],
        navigate: [
            { key: "goto", title: qsTr("Go to Line") },
            { key: "prev", title: qsTr("Prev") },
            { key: "next", title: qsTr("Next") },
            { key: "definition", title: qsTr("Definition") },
            { key: "references", title: qsTr("References") },
            { key: "implementation", title: qsTr("Implementation") },
            { key: "typeDefinition", title: qsTr("Type Definition") }
        ],
        code: [
            { key: "completion", title: qsTr("Completion") },
            { key: "reformat", title: qsTr("Reformat") },
            { key: "comment", title: qsTr("Comment") },
            { key: "rename", title: qsTr("Rename") },
            { key: "expand", title: qsTr("Expand") },
            { key: "expandRecursively", title: qsTr("Expand Recursively") },
            { key: "expandAll", title: qsTr("Expand All") },
            { key: "collapse", title: qsTr("Collapse") },
            { key: "collapseRecursively", title: qsTr("Collapse Recursively") },
            { key: "collapseAll", title: qsTr("Collapse All") }
        ],
        exec: [
            { key: "run", title: qsTr("Run") },
            { key: "debug", title: qsTr("Debug") },
            { key: "terminate", title: qsTr("Terminate") },
            { key: "resume", title: qsTr("Resume") },
            { key: "pause", title: qsTr("Pause") },
            { key: "stepOver", title: qsTr("Step Over") },
            { key: "stepInto", title: qsTr("Step Into") },
            { key: "stepOut", title: qsTr("Step Out") },
            { key: "runToCursor", title: qsTr("Run to Cursor") },
            { key: "toggleBreakpoint", title: qsTr("Toggle Breakpoint") }
        ],
        reserved: [
            { key: "undo", title: qsTr("Undo") },
            { key: "redo", title: qsTr("Redo") },
            { key: "cut", title: qsTr("Cut") },
            { key: "copy", title: qsTr("Copy") },
            { key: "paste", title: qsTr("Paste") },
            { key: "selectAll", title: qsTr("Select All") }
        ]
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
                    model: root.actions[root.group] ?? []

                    delegate: RowLayout {
                        id: row
                        required property var modelData
                        readonly property var conflictTitles: (root.conflicts[row.modelData.key] ?? [])
                            .map(action => root.actions[action.group]?.find(item => item.key === action.key)?.title ?? action.key)
                        Layout.fillWidth: true

                        Label {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignTop
                            Layout.preferredHeight: editor.implicitHeight
                            verticalAlignment: Text.AlignVCenter
                            text: row.modelData.title
                            elide: Text.ElideRight
                        }

                        ColumnLayout {
                            Layout.fillWidth: false
                            Layout.preferredWidth: scrollView.availableWidth / 2

                            ShortcutEdit {
                                id: editor
                                Layout.fillWidth: true
                                Accessible.name: row.modelData.title
                                Accessible.description: conflictLabel.text
                                defaultSequence: global.shortcutModule.default[root.group][row.modelData.key]
                                sequence: root.settingModule?.shortcutDraft[root.group]?.[row.modelData.key] ?? ""
                                onValueCommitted: (value) => root.settingModule.shortcutDraft[root.group][row.modelData.key] = value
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
