pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

ToolTip {
    id: root
    parent: mainOverlay
    popupType: Popup.Item
    closePolicy: Popup.NoAutoClose
    padding: 6
    font: completionWidget.font
    required property QtObject completionWidget

    Connections {
        target: root.completionWidget

        function onShowCompletion(position) {
            if (!root.visible) {
                const localPosition = mainOverlay.mapFromGlobal(position)
                root.x = localPosition.x - root.leftPadding - 11 - 24
                root.y = localPosition.y
            }
            listView.currentIndex = 0
            root.open()
            resolveTimer.restart()
        }

        function onHideCompletion() { root.close() }
        function onSelectPrevious() { listView.decrementCurrentIndex() }
        function onSelectNext() { listView.incrementCurrentIndex() }
        function onAcceptSelection() { root.completionWidget.textReplace(listView.currentIndex) }
    }

    onVisibleChanged: {
        completionWidget.visible = visible
        if (!visible && completionWidget.model.length > 0) completionWidget.completionHide()
    }

    onOpened: {
        global.mainWindow.overlayFlagSet(false, false)
        mainOverlay.widgetCount += 1
    }
    onClosed: {
        mainOverlay.widgetCount -= 1
        resolveTimer.stop()
    }

    contentItem: ListView {
        id: listView
        model: root.completionWidget.model
        implicitWidth: Math.max(200, root.completionWidget.contentSize.width + 24 + 11 + 6 + verticalScrollBar.width)
        implicitHeight: Math.min(root.completionWidget.contentSize.height, 150)
        clip: true
        focus: false
        keyNavigationEnabled: false
        keyNavigationWraps: false
        flickableDirection: Flickable.VerticalFlick

        ScrollBar.vertical: ScrollBar {
            id: verticalScrollBar
            minimumSize: Math.min(1, 20 / Math.max(1, height))
            palette {
                mid: global.theme.general.stroke
                dark: global.theme.general.strokePressed
            }
        }

        delegate: ItemDelegate {
            id: row
            required property int index
            required property var modelData
            width: listView.width
            height: root.completionWidget.rowHeight
            font: root.font
            leftPadding: 11; rightPadding: 6 + verticalScrollBar.width
            topPadding: 0; bottomPadding: 0
            focusPolicy: Qt.NoFocus
            hoverEnabled: true
            highlighted: ListView.isCurrentItem

            contentItem: RowLayout {
                spacing: 0

                Item {
                    Layout.preferredWidth: 24
                    Layout.fillHeight: true

                    IconImage {
                        anchors.centerIn: parent
                        width: 16; height: 16
                        source: CompletionKindStyle.icon(row.modelData.kind)
                        color: CompletionKindStyle.color(row.modelData.kind)
                    }
                }

                Label {
                    font: row.font
                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                    text: row.modelData.displayText
                    textFormat: Text.RichText
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }

            onClicked: listView.currentIndex = index
            onDoubleClicked: {
                listView.currentIndex = index
                root.completionWidget.textReplace(index)
            }
        }

        onModelChanged: positionViewAtBeginning()
        onCurrentIndexChanged: {
            if (root.visible && currentIndex >= 0) resolveTimer.restart()
        }

        Timer {
            id: resolveTimer
            interval: 150

            onRunningChanged: {
                if (running) root.completionWidget.previewHide()
            }

            onTriggered: {
                if (!root.visible) return
                const position = listView.mapToGlobal(root.width - root.leftPadding, -root.topPadding)
                root.completionWidget.completionResolveRequest(listView.currentIndex, position)
            }
        }
    }
}
