import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../util"

Rectangle {
    id: root
    required property url documentUrl
    color: global.theme.general.back

    RowLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 0

        Button {
            Layout.preferredWidth: 32; Layout.preferredHeight: 32
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/arrowLeft.svg"
            icon.width: 16; icon.height: 16
            Accessible.name: qsTr("Back")

            HoverHandler {
                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        Button {
            Layout.preferredWidth: 32; Layout.preferredHeight: 32
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/arrowRight.svg"
            icon.width: 16; icon.height: 16
            Accessible.name: qsTr("Forward")

            HoverHandler {
                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        Button {
            Layout.preferredWidth: 32; Layout.preferredHeight: 32
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/arrowClockwise.svg"
            icon.width: 16; icon.height: 16
            Accessible.name: qsTr("Refresh")

            HoverHandler {
                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        LineEdit {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            Layout.leftMargin: 4; Layout.rightMargin: 4
            text: root.documentUrl.toString()
            Accessible.name: qsTr("Address")
        }

        Button {
            Layout.preferredWidth: 32; Layout.preferredHeight: 32
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/qrCode.svg"
            icon.width: 16; icon.height: 16
            Accessible.name: qsTr("QR Code")

            HoverHandler {
                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }
    }
}
