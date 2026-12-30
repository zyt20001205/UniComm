pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import UniComm

ToolTip {
    id: root
    parent: mainOverlay
    popupType: Popup.Item
    closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnReleaseOutside
    padding: 6
    font: navigationWidget.font
    required property NavigationWidget navigationWidget

    function popupShow(position: point): void {
        if (!root.visible) {
            const localPosition = mainOverlay.mapFromGlobal(position)
            root.x = localPosition.x - root.leftPadding - 11
            root.y = localPosition.y
        }
        listView.currentIndex = 0
        root.open()
    }

    function prev(): void { listView.decrementCurrentIndex() }
    function next(): void { listView.incrementCurrentIndex() }
    function accept(): void { navigationWidget.accept(listView.currentIndex) }

    onVisibleChanged: {
        navigationWidget.visible = visible
        if (!visible && navigationWidget.model.length > 0) navigationWidget.hide()
    }

    onOpened: {
        global.mainWindow.overlayFlagSet(false, false)
        mainOverlay.widgetCount += 1
    }
    onClosed: {
        mainOverlay.widgetCount -= 1
        previewTimer.stop()
        previewTooltip.close()
    }
    onAboutToShow: previewTimer.restart()

    contentItem: ListView {
        id: listView
        model: root.navigationWidget.model
        implicitWidth: Math.max(200, root.navigationWidget.contentSize.width + 11 + 6 + verticalScrollBar.width)
        implicitHeight: Math.min(root.navigationWidget.contentSize.height, 150)
        clip: true
        focus: false
        keyNavigationEnabled: false
        keyNavigationWraps: false
        flickableDirection: Flickable.VerticalFlick
        property int hoveredIndex: -1
        readonly property int previewIndex: hoveredIndex !== -1 ? hoveredIndex : currentIndex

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
            height: root.navigationWidget.rowHeight
            font: root.font
            leftPadding: 11; rightPadding: 6 + verticalScrollBar.width
            topPadding: 0; bottomPadding: 0
            focusPolicy: Qt.NoFocus
            hoverEnabled: true
            highlighted: ListView.isCurrentItem

            contentItem: Label {
                font: row.font
                horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                text: row.modelData.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }

            onHoveredChanged: {
                if (hovered) {
                    listView.hoveredIndex = index
                } else if (listView.hoveredIndex === index) {
                    listView.hoveredIndex = -1
                }
            }
            onClicked: listView.currentIndex = index
            onDoubleClicked: {
                listView.currentIndex = index
                root.navigationWidget.accept(index)
            }
        }

        onModelChanged: {
            hoveredIndex = -1
            positionViewAtBeginning()
            if (root.visible) previewTimer.restart()
        }
        onHoveredIndexChanged: {
            if (root.visible) previewTimer.restart()
        }
        onCurrentIndexChanged: {
            if (root.visible) previewTimer.restart()
        }

        Timer {
            id: previewTimer
            interval: 150

            onTriggered: {
                if (!root.visible) return
                if (listView.previewIndex < 0 || listView.previewIndex >= listView.count) return
                root.navigationWidget.previewRequest(listView.previewIndex)
                if (root.navigationWidget.previewText.length > 0) previewTooltip.open()
                else previewTooltip.close()
            }
        }
    }

    ToolTip {
        id: previewTooltip
        parent: listView
        x: root.width - root.leftPadding
        y: -root.topPadding
        width: implicitWidth
        height: implicitHeight

        Behavior on width {
            enabled: previewTooltip.opened
            NumberAnimation { duration: AnimationStyle.follow; easing.type: Easing.OutCubic }
        }
        Behavior on height {
            enabled: previewTooltip.opened
            NumberAnimation { duration: AnimationStyle.follow; easing.type: Easing.OutCubic }
        }

        contentItem: Label {
            clip: true
            font: root.font
            text: root.navigationWidget.previewText
            textFormat: Text.RichText
        }
    }
}
