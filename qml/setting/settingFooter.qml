pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SettingModule settingModule
    readonly property bool hasConflict: Object.keys(root.settingModule?.conflict ?? {}).length > 0
    implicitHeight: layout.implicitHeight

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: 0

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
