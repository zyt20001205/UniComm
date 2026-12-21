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
            text: qsTr("Font")
            font: FontStyle.subtitle
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Customize the editor font, size, and line height.")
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
            id: fontLabel
            text: qsTr("Font")
        }

        ComboBox {
            Layout.fillWidth: true
            Accessible.name: fontLabel.text
            model: Qt.fontFamilies()
            currentValue: root.settingModule.editorFontDraft.fontFamily
            displayText: currentValue
            onActivated: root.settingModule.editorFontDraft.fontFamily = currentValue
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            uniformCellWidths: true

            Label {
                id: sizeLabel
                text: qsTr("Size")
            }

            Label {
                id: lineHeightLabel
                text: qsTr("Line height")
            }

            DoubleSpinBox {
                Layout.fillWidth: true
                Accessible.name: sizeLabel.text
                value: root.settingModule.editorFontDraft.fontSize
                from: 1; to: 96; stepSize: 1
                decimals: 1
                editable: true
                onValueModified: root.settingModule.editorFontDraft.fontSize = value
            }

            DoubleSpinBox {
                Layout.fillWidth: true
                Accessible.name: lineHeightLabel.text
                value: root.settingModule.editorFontDraft.lineHeight
                from: 1; to: 3; stepSize: 0.1
                decimals: 1
                editable: true
                onValueModified: root.settingModule.editorFontDraft.lineHeight = value
            }
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
