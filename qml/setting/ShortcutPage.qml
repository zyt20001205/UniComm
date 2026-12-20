pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm
import "../quick"

Item {
    id: root
    required property SettingModule settingModule
    required property string group
    readonly property var actions: ({
        workspace: [
            { key: "openFile", title: qsTr("Open File") },
            { key: "openWorkspace", title: qsTr("Open Workspace") },
            { key: "saveWorkspace", title: qsTr("Save Workspace") },
            { key: "saveWorkspaceAs", title: qsTr("Save Workspace As") }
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
            font.pixelSize: 22
            font.bold: true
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
                        Layout.fillWidth: true

                        Label {
                            Layout.fillWidth: true
                            text: row.modelData.title
                            elide: Text.ElideRight
                        }

                        ShortcutEdit {
                            Layout.preferredWidth: scrollView.availableWidth / 2
                            Accessible.name: row.modelData.title
                            defaultSequence: global.shortcutModule.default[root.group][row.modelData.key]
                            sequence: root.settingModule.draft[root.group]?.[row.modelData.key] ?? ""
                            onEdited: (value) => root.settingModule.draft[root.group][row.modelData.key] = value
                        }
                    }
                }
            }
        }
    }
}
