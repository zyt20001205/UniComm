import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

TextField {
    id: control

    property string sequence
    property string defaultSequence
    property int buttonSize: 24
    property int iconSize: 16
    property int modifiers: Qt.NoModifier
    property int key: 0

    signal valueCommitted(string sequence)

    readOnly: true
    selectByMouse: false
    focusPolicy: Qt.ClickFocus
    rightPadding: padding + actions.implicitWidth
    text: activeFocus ? KeySequence.toString(modifiers | key) : sequence
    placeholderText: activeFocus ? qsTr("Press shortcut…") : qsTr("Unassigned")

    onActiveFocusChanged: {
        KeySequence.shortcutOverrideSet(control, activeFocus)
        if (!activeFocus) {
            modifiers = Qt.NoModifier
            key = 0
        }
    }

    Keys.onPressed: (event) => {
        event.accepted = true
        if (event.isAutoRepeat || key || event.key === Qt.Key_unknown || !event.key) return
        if (event.key === Qt.Key_Escape && event.modifiers === Qt.NoModifier) return
        const flag = KeySequence.modifier(event.key)
        modifiers = event.modifiers | flag
        if (!flag) key = event.key
    }
    Keys.onReleased: (event) => {
        event.accepted = true
        if (event.isAutoRepeat) return
        const flag = KeySequence.modifier(event.key)
        if (flag) {
            if (!key) modifiers = event.modifiers & ~flag
            return
        }
        if (key) valueCommitted(control.text)
        focus = false
    }

    RowLayout {
        id: actions
        anchors.right: parent.right
        anchors.rightMargin: control.padding
        anchors.verticalCenter: parent.verticalCenter
        spacing: 0

        Button {
            visible: control.sequence !== control.defaultSequence
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/undo.svg"
            icon.width: control.iconSize; icon.height: control.iconSize
            Layout.preferredWidth: control.buttonSize; Layout.preferredHeight: control.buttonSize
            Accessible.name: qsTr("Reset to default (%1)").arg(control.defaultSequence || qsTr("Unassigned"))

            onClicked: {
                control.forceActiveFocus()
                control.focus = false
                control.valueCommitted(control.defaultSequence)
            }

            HoverHandler {
                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                onPointChanged: {
                    mainTooltip.position = parent.mapToGlobal(point.position)
                    mainTooltip.text = parent.Accessible.name
                }
            }
        }

        Button {
            visible: control.sequence.length > 0
            flat: true
            focusPolicy: Qt.NoFocus
            leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
            icon.source: "qrc:/icon/dismiss.svg"
            icon.width: control.iconSize; icon.height: control.iconSize
            Layout.preferredWidth: control.buttonSize; Layout.preferredHeight: control.buttonSize
            Accessible.name: qsTr("Clear")

            onClicked: {
                control.forceActiveFocus()
                control.focus = false
                control.valueCommitted("")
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
