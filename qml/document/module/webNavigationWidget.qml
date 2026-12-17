import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../quick"

import UniComm

Rectangle {
    id: root
    required property WebviewWidget webviewWidget
    readonly property string source: String(webviewWidget.source)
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
            enabled: root.webviewWidget.canGoBack

            onClicked: root.webviewWidget.goBack()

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
            enabled: root.webviewWidget.canGoForward

            onClicked: root.webviewWidget.goForward()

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

            onClicked: root.webviewWidget.reload()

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
            clearable: true
            text: root.source
            Accessible.name: qsTr("Address")

            onAccepted: {
                root.webviewWidget.navigate(text)
                focus = false
            }
            Keys.onEscapePressed: focus = false
        }

        Button {
            id: qrButton
            Layout.preferredWidth: 32; Layout.preferredHeight: 32
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/qrCode.svg"
            icon.width: 16; icon.height: 16
            Accessible.name: qsTr("QR Code")
            enabled: root.source.startsWith("http://") || root.source.startsWith("https://")

            onClicked: qrPopup.visible ? qrPopup.close() : qrPopup.open()

            Popup {
                id: qrPopup
                popupType: Popup.Window
                x: qrButton.width - width
                y: qrButton.height + 4
                leftPadding: 4; rightPadding: 4; topPadding: 4; bottomPadding: 4
                focus: true
                closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

                background: Rectangle {
                    color: global.theme.general.back
                    border.color: global.theme.general.stroke
                    radius: 4
                }

                contentItem: QrCode {
                    text: qrPopup.visible ? root.source : ""
                    foreground: global.theme.general.fore
                    background: global.theme.general.back
                }
            }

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
