pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SettingModule settingModule

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24

        Label {
            text: qsTr("Indentation")
            font: FontStyle.subtitle
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Configure how the editor handles tabs and spaces.")
            font: FontStyle.body
            color: global.theme.general.stroke
            wrapMode: Text.Wrap
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        Label {
            text: qsTr("Indent style")
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            uniformCellWidths: true

            RadioButton {
                text: qsTr("Spaces")
                checked: !root.settingModule.editorIndentDraft.useTabs
                onClicked: root.settingModule.editorIndentDraft.useTabs = false
            }

            RadioButton {
                text: qsTr("Tabs")
                checked: root.settingModule.editorIndentDraft.useTabs
                onClicked: root.settingModule.editorIndentDraft.useTabs = true
            }

            Label {
                id: indentSizeLabel
                text: qsTr("Indent size")
            }

            Label {
                id: tabWidthLabel
                text: qsTr("Tab width")
            }

            SpinBox {
                Layout.fillWidth: true
                Accessible.name: indentSizeLabel.text
                value: root.settingModule.editorIndentDraft.indentWidth
                from: 1
                editable: true
                onValueModified: root.settingModule.editorIndentDraft.indentWidth = value
            }

            SpinBox {
                Layout.fillWidth: true
                Accessible.name: tabWidthLabel.text
                value: root.settingModule.editorIndentDraft.tabWidth
                from: 1
                editable: true
                onValueModified: root.settingModule.editorIndentDraft.tabWidth = value
            }
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
