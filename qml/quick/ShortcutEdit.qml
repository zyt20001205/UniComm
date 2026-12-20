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

    signal edited(string sequence)

    function modifier(key: int): int {
        switch (key) {
        case Qt.Key_Control: return Qt.ControlModifier
        case Qt.Key_Shift: return Qt.ShiftModifier
        case Qt.Key_Alt: return Qt.AltModifier
        case Qt.Key_Meta: return Qt.MetaModifier
        case Qt.Key_AltGr: return Qt.GroupSwitchModifier
        default: return Qt.NoModifier
        }
    }

    readOnly: true
    selectByMouse: false
    focusPolicy: Qt.ClickFocus
    rightPadding: padding + actions.implicitWidth
    text: activeFocus ? KeySequence.toString(modifiers) : sequence
    placeholderText: activeFocus ? qsTr("Press shortcut…") : qsTr("Unassigned")

    onActiveFocusChanged: {
        if (!activeFocus) modifiers = Qt.NoModifier
    }

    Keys.onShortcutOverride: (event) => event.accepted = true
    Keys.onPressed: (event) => {
        event.accepted = true
        if (event.isAutoRepeat || event.key === Qt.Key_unknown || !event.key) return
        const flag = modifier(event.key)
        if (flag) {
            modifiers = event.modifiers | flag
            return
        }
        if (event.key === Qt.Key_Escape && event.modifiers === Qt.NoModifier) {
            focus = false
            return
        }

        const key = event.key === Qt.Key_Backtab ? Qt.Key_Tab : event.key
        const value = KeySequence.toString(key | event.modifiers)
        focus = false
        edited(value)
    }
    Keys.onReleased: (event) => {
        event.accepted = true
        if (!event.isAutoRepeat) modifiers = event.modifiers & ~modifier(event.key)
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
                control.edited(control.defaultSequence)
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
                control.edited("")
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
