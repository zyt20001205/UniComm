pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24

        Label {
            text: qsTr("Font")
            font: FontStyle.subtitle
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Customize the editor font and size.")
            font: FontStyle.body
            color: global.theme.general.stroke
            wrapMode: Text.Wrap
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: global.theme.general.stroke
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
