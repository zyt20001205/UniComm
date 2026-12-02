import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Dialogs as Dialogs
import QtQuick.Effects
import QtQuick.Layouts
import QtQml.Models

import UniComm

Item {
    id: root
    required property AgentModule agentModule
    required property var conversationModel
    anchors.fill: parent

    function requestSubmit(): void {
        const text = textArea.text.trim()
        if (root.agentModule.state === AgentState.Ready && text === "/goal") {
            goalCard.opened = true
            textArea.clear()
            return
        }
        if (text.length > 0) {
            root.agentModule.state === AgentState.Ready ? root.agentModule.pre(textArea.text) : root.agentModule.steer(textArea.text)
        } else {
            root.agentModule.abort()
        }
    }

    ListModel {
        id: attachmentModel
    }

    Dialogs.FileDialog {
        id: attachmentDialog
        fileMode: Dialogs.FileDialog.OpenFiles
        nameFilters: [qsTr("All files (*)")]

        onAccepted: {
            for (let index = 0; index < selectedFiles.length; ++index) {
                root.agentModule.attachmentAdd(selectedFiles[index])
            }
        }
    }

    component FlipLabel: Flipable {
        id: flipLabel
        property string text
        property color color: global.theme.general.stroke
        property string frontText
        property string backText
        Layout.preferredWidth: Math.max(frontLabel.implicitWidth, backLabel.implicitWidth)
        Layout.preferredHeight: 28

        function updateText(value: string): void {
            if (flipAnimation.running) flipAnimation.complete()
            if (value.length === 0) {
                flipRotation.angle = 0
                frontText = ""
                backText = ""
            } else if (frontText.length === 0) {
                frontText = value
                backText = value
            } else if (frontText !== value) {
                backText = value
                flipAnimation.restart()
            }
        }

        onTextChanged: updateText(text)
        Component.onCompleted: updateText(text)

        front: Label {
            id: frontLabel
            anchors.fill: parent
            text: flipLabel.frontText
            color: flipLabel.color
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
        }

        back: Label {
            id: backLabel
            anchors.fill: parent
            text: flipLabel.backText
            color: flipLabel.color
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter

            transform: Rotation {
                origin.x: backLabel.width / 2
                origin.y: backLabel.height / 2
                axis.x: 1; axis.y: 0; axis.z: 0
                angle: 180
            }
        }

        transform: Rotation {
            id: flipRotation
            origin.x: flipLabel.width / 2
            origin.y: flipLabel.height / 2
            axis.x: 1; axis.y: 0; axis.z: 0
            angle: 0
        }

        NumberAnimation {
            id: flipAnimation
            target: flipRotation
            property: "angle"
            from: 0
            to: -180
            duration: 300
            easing.type: Easing.InOutCubic

            onFinished: {
                flipLabel.frontText = flipLabel.backText
                flipRotation.angle = 0
            }
        }
    }

    ListModel {
        id: permissionModel
    }

    ListModel {
        id: userInputModel
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ToolTip {
        id: turnToolTip
        parent: mainOverlay
        closePolicy: Popup.NoAutoClose
        visible: prompt.length > 0
        width: Math.min(implicitWidth, 320)
        height: implicitHeight
        property string prompt
        property string response

        FontMetrics {
            id: turnToolTipFontMetrics
            font: turnToolTip.font
        }

        contentItem: ColumnLayout {
            Label {
                text: turnToolTip.prompt
                elide: Text.ElideRight
                maximumLineCount: 1
                wrapMode: Text.NoWrap
                color: global.theme.general.fore
                font.bold: true
                Layout.fillWidth: true
            }

            TextArea {
                visible: text.length > 0
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                readOnly: true
                text: turnToolTip.response
                textFormat: TextEdit.MarkdownText
                wrapMode: TextEdit.Wrap
                verticalAlignment: TextEdit.AlignTop
                clip: true
                color: global.theme.general.stroke
                background: null
                ContextMenu.menu: null
                Layout.fillWidth: true
                Layout.maximumHeight: turnToolTipFontMetrics.lineSpacing * 4
            }
        }

        Behavior on width {
            enabled: turnToolTip.visible
            NumberAnimation {
                duration: 80
                easing.type: Easing.OutCubic
            }
        }

        Behavior on height {
            enabled: turnToolTip.visible
            NumberAnimation {
                duration: 80
                easing.type: Easing.OutCubic
            }
        }

        Behavior on x {
            enabled: turnToolTip.visible
            NumberAnimation {
                duration: 80
                easing.type: Easing.OutCubic
            }
        }

        Behavior on y {
            enabled: turnToolTip.visible
            NumberAnimation {
                duration: 80
                easing.type: Easing.OutCubic
            }
        }
    }

    ColumnLayout {
        id: mainLayout
        anchors.fill: parent
        anchors.margins: 6

        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 30

            ComboBox {
                id: conversationComboBox
                enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                model: root.agentModule.conversations
                currentValue: root.agentModule.conversationId
                textRole: "title"
                valueRole: "id"
                Layout.fillWidth: true; Layout.preferredHeight: 30

                onActivated: root.agentModule.conversationGet(conversationComboBox.currentValue)
            }

            Button {
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                flat: true
                icon.source: "qrc:/icon/rename.svg"
                icon.width: 16; icon.height: 16
                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                onClicked: renameDialog.open()
            }

            Button {
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                flat: true
                icon.source: "qrc:/icon/add.svg"
                icon.width: 16; icon.height: 16
                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                onClicked: root.agentModule.conversationInsert()
            }

            Button {
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                checkable: true
                enabled: conversationComboBox.currentIndex >= 0 && root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                flat: true
                icon.source: checked ? "qrc:/icon/checkmark.svg" : "qrc:/icon/delete.svg"
                icon.width: 16; icon.height: 16
                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                onToggled: {
                    if (!checked) {
                        root.agentModule.conversationDelete()
                    }
                }

                Timer {
                    interval: 1000
                    running: parent.checked
                    onTriggered: parent.checked = false
                }
            }

            Button {
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                flat: true
                icon.source: "qrc:/icon/settings.svg"
                icon.width: 16; icon.height: 16
                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                onClicked: root.agentModule.agentManage()
            }

            Button {
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: conversationComboBox.currentIndex >= 0
                flat: true
                icon.source: "qrc:/icon/dataPie.svg"
                icon.width: 16; icon.height: 16
                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                onClicked: root.agentModule.evalOpen()
            }
        }

        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            spacing: 4

            ListView {
                id: turnListView
                visible: count > 0
                model: root.conversationModel
                property int hoveredIndex: -1
                topMargin: Math.max(0, (height - count * 12) / 2)
                bottomMargin: topMargin
                boundsBehavior: Flickable.StopAtBounds
                snapMode: ListView.SnapToItem
                clip: true
                Layout.preferredWidth: 24; Layout.fillHeight: true

                onCountChanged: {
                    if (count === 0) return
                    currentIndex = count - 1
                    positionViewAtIndex(currentIndex, ListView.Visible)
                }

                delegate: Item {
                    id: turnDelegate
                    required property int index
                    required property var turn
                    width: turnListView.width
                    height: 12
                    readonly property int hoverDistance: turnListView.hoveredIndex < 0 ? 4 : Math.min(4, Math.abs(index - turnListView.hoveredIndex))

                    Rectangle {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        width: 24 - turnDelegate.hoverDistance * 4
                        height: 2
                        radius: 1
                        color: turnListView.hoveredIndex < 0
                            ? turnListView.currentIndex === turnDelegate.index ? global.theme.general.fore : global.theme.general.stroke
                            : hoverHandler.hovered ? global.theme.general.fore : global.theme.general.stroke
                        opacity: turnListView.hoveredIndex < 0 ? 1 : 1 - turnDelegate.hoverDistance * 0.15

                        Behavior on width {
                            NumberAnimation {
                                duration: 150
                            }
                        }
                    }

                    HoverHandler {
                        id: hoverHandler
                        onHoveredChanged: {
                            if (hovered) {
                                turnListView.hoveredIndex = turnDelegate.index
                                const position = mainOverlay.mapFromGlobal(parent.mapToGlobal(parent.width, parent.height / 2))
                                turnToolTip.prompt = turnDelegate.turn.prompt
                                turnToolTip.response = turnDelegate.turn.response
                                turnToolTip.x = position.x + 10
                                turnToolTip.y = position.y - turnToolTip.implicitHeight / 2
                            } else if (turnListView.hoveredIndex === turnDelegate.index) {
                                turnListView.hoveredIndex = -1
                                turnToolTip.prompt = ""
                                turnToolTip.response = ""
                            }
                        }
                    }

                    TapHandler {
                        onTapped: {
                            turnListView.currentIndex = turnDelegate.index
                            turnListView.positionViewAtIndex(turnDelegate.index, ListView.Visible)
                            root.navigateTo(turnDelegate.index)
                        }
                    }
                }
            }

            ListView {
                id: chatView
                readonly property real availableWidth: width - chatScrollBar.width
                readonly property real availableHeight: height
                property bool followTail: true
                model: root.conversationModel
                reuseItems: true
                cacheBuffer: height
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                Layout.fillWidth: true; Layout.fillHeight: true

                delegate: turnComponent

                ScrollBar.vertical: ScrollBar {
                    id: chatScrollBar
                    minimumSize: Math.min(1, 20 / Math.max(1, height))
                    palette {
                        mid: global.theme.general.stroke
                        dark: global.theme.general.strokePressed
                    }

                    onPositionChanged: {
                        if (followAnimation.running) return
                        const index = chatView.indexAt(1, chatView.contentY + chatView.height / 2)
                        if (index < 0) return
                        if (index === turnListView.currentIndex) return
                        turnListView.currentIndex = index
                        turnListView.positionViewAtIndex(index, ListView.Visible)
                    }

                    onPressedChanged: {
                        if (pressed) {
                            chatView.followTail = false
                            root.scrollStop()
                            return
                        }
                        chatView.followTail = chatView.atYEnd
                    }
                }
            }
        }

        Item {
            id: goalCard
            visible: opened || goalState !== idleState
            clip: true
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? goalLayout.implicitHeight + 24 : 0
            property bool opened: false
            property int goalState: root.agentModule.goalState
            property double remaining: 0
            readonly property int idleState: 0
            readonly property int runningState: 1
            readonly property int pausedState: 2

            function remainingText(): string {
                const seconds = Math.ceil(remaining / 1000)
                const hours = Math.floor(seconds / 3600)
                const minutes = Math.floor(seconds % 3600 / 60)
                const remainder = seconds % 60
                return hours.toString().padStart(2, "0") + ":"
                    + minutes.toString().padStart(2, "0") + ":"
                    + remainder.toString().padStart(2, "0")
            }

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            Item {
                id: goalRoad
                anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                anchors.leftMargin: 1; anchors.rightMargin: 1; anchors.topMargin: 1
                height: 4
                clip: true

                Rectangle {
                    id: goalRainbow
                    x: -goalRoad.width
                    width: goalRoad.width * 2
                    height: goalRoad.height
                    opacity: goalCard.goalState === goalCard.idleState ? 0.4 : 1
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.00; color: "#ff5f57" }
                        GradientStop { position: 0.08; color: "#ffbd2e" }
                        GradientStop { position: 0.16; color: "#28c840" }
                        GradientStop { position: 0.24; color: "#27c2ff" }
                        GradientStop { position: 0.32; color: "#2f80ed" }
                        GradientStop { position: 0.40; color: "#9b51e0" }
                        GradientStop { position: 0.50; color: "#ff5f57" }
                        GradientStop { position: 0.58; color: "#ffbd2e" }
                        GradientStop { position: 0.66; color: "#28c840" }
                        GradientStop { position: 0.74; color: "#27c2ff" }
                        GradientStop { position: 0.82; color: "#2f80ed" }
                        GradientStop { position: 0.90; color: "#9b51e0" }
                        GradientStop { position: 1.00; color: "#ff5f57" }
                    }

                    NumberAnimation on x {
                        running: goalCard.goalState === goalCard.runningState
                        from: -goalRoad.width
                        to: 0
                        duration: 5000
                        loops: Animation.Infinite
                    }
                }
            }

            ColumnLayout {
                id: goalLayout
                anchors.fill: parent
                anchors.leftMargin: 10; anchors.rightMargin: 10
                anchors.topMargin: 12; anchors.bottomMargin: 10
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true

                    TextField {
                        id: goalTextField
                        enabled: goalCard.goalState === goalCard.idleState
                        placeholderText: qsTr("What should the agent explore?")
                        selectByMouse: true
                        Layout.fillWidth: true
                        Layout.preferredHeight: 28
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    IconImage {
                        color: global.theme.general.stroke
                        source: "qrc:/icon/clock.svg"
                        sourceSize.width: 16; sourceSize.height: 16
                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    }

                    SpinBox {
                        id: goalHoursSpinBox
                        from: 0
                        to: 99
                        value: 8
                        editable: true
                        enabled: goalCard.goalState === goalCard.idleState
                        textFromValue: function(value) { return value.toString().padStart(2, "0") }
                        valueFromText: function(text) { return parseInt(text, 10) }
                        Layout.preferredWidth: 96; Layout.preferredHeight: 36
                    }

                    Label {
                        text: ":"
                        color: global.theme.general.stroke
                    }

                    SpinBox {
                        id: goalMinutesSpinBox
                        from: 0
                        to: 59
                        editable: true
                        enabled: goalCard.goalState === goalCard.idleState
                        textFromValue: function(value) { return value.toString().padStart(2, "0") }
                        valueFromText: function(text) { return parseInt(text, 10) }
                        Layout.preferredWidth: 96; Layout.preferredHeight: 36
                    }

                    Label {
                        visible: goalCard.goalState !== goalCard.idleState
                        text: goalCard.remainingText()
                        color: goalCard.goalState === goalCard.pausedState ? global.theme.general.warningFore3 : global.theme.general.stroke
                        Layout.leftMargin: 4
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        flat: true
                        icon.source: "qrc:/icon/play.svg"
                        icon.width: 16; icon.height: 16
                        enabled: goalCard.goalState === goalCard.idleState
                            && root.agentModule.state === AgentState.Ready
                            && goalTextField.text.trim().length > 0
                            && (goalHoursSpinBox.value > 0 || goalMinutesSpinBox.value > 0)
                        Layout.preferredWidth: 28; Layout.preferredHeight: 28

                        onClicked: root.agentModule.goalStart(
                            goalTextField.text.trim(),
                            goalHoursSpinBox.value,
                            goalMinutesSpinBox.value)
                    }

                    Button {
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        flat: true
                        icon.source: goalCard.goalState === goalCard.pausedState ? "qrc:/icon/play.svg" : "qrc:/icon/pause.svg"
                        icon.width: 16; icon.height: 16
                        enabled: goalCard.goalState !== goalCard.idleState
                        Layout.preferredWidth: 28; Layout.preferredHeight: 28

                        onClicked: goalCard.goalState === goalCard.pausedState
                            ? root.agentModule.goalResume()
                            : root.agentModule.goalPause()
                    }

                    Button {
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        flat: true
                        icon.source: "qrc:/icon/stop.svg"
                        icon.width: 16; icon.height: 16
                        enabled: goalCard.goalState !== goalCard.idleState
                        Layout.preferredWidth: 28; Layout.preferredHeight: 28

                        onClicked: root.agentModule.goalStop()
                    }
                }
            }

            Timer {
                interval: 1000
                repeat: true
                running: goalCard.goalState !== goalCard.idleState
                triggeredOnStart: true

                onTriggered: goalCard.remaining = root.agentModule.goalRemainingGet()
            }

            Connections {
                target: root.agentModule

                function onChangeGoal(): void {
                    goalCard.remaining = root.agentModule.goalRemainingGet()
                }
            }
        }

        Item {
            id: planCard
            visible: steps.length > 0 && !minimized
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? planLayout.implicitHeight + 20 : 0
            property string explanation
            property var steps: []
            property bool minimized: true
            readonly property int completedCount: {
                let count = 0
                for (let i = 0; i < steps.length; ++i) {
                    if (steps[i].status === "completed") ++count
                }
                return count
            }

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            ColumnLayout {
                id: planLayout
                anchors.fill: parent
                anchors.margins: 10
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    IconImage {
                        color: global.theme.general.fore
                        source: "qrc:/icon/taskList.svg"
                        sourceSize.width: 16; sourceSize.height: 16
                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    }

                    Label {
                        text: qsTr("Plan")
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Label {
                        text: planCard.completedCount + " / " + planCard.steps.length
                        color: global.theme.general.fore
                    }
                }

                RowLayout {
                    visible: planCard.explanation.length > 0
                    Layout.fillWidth: true
                    spacing: 8

                    Item {
                        Layout.preferredWidth: 16
                    }

                    Label {
                        text: planCard.explanation
                        color: global.theme.general.fore
                        opacity: 0.72
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: planCard.steps

                        delegate: RowLayout {
                            id: stepDelegate
                            required property var modelData
                            readonly property string stepStatus: modelData.status
                            Layout.fillWidth: true
                            spacing: 8

                            Item {
                                Layout.preferredWidth: 16
                            }

                            Item {
                                Layout.preferredWidth: 16; Layout.preferredHeight: 16

                                IconImage {
                                    anchors.fill: parent
                                    color: stepDelegate.stepStatus === "in_progress" ? global.theme.general.fore : global.theme.general.stroke
                                    source: stepDelegate.stepStatus === "completed" ? "qrc:/icon/taskCompleted.svg" :
                                            stepDelegate.stepStatus === "in_progress" ? "qrc:/icon/taskInProgress.svg" :
                                            "qrc:/icon/taskPending.svg"
                                    sourceSize.width: 16; sourceSize.height: 16
                                }
                            }

                            Label {
                                text: stepDelegate.modelData.step
                                color: stepDelegate.stepStatus === "in_progress" ? global.theme.general.fore : global.theme.general.stroke
                                font.bold: stepDelegate.stepStatus === "in_progress"
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }

        Item {
            id: permissionCards
            visible: permissionModel.count > 0
            Layout.fillWidth: true
            Layout.preferredHeight: visible && permissionSwipeView.currentItem
                ? permissionSwipeView.currentItem.cardImplicitHeight
                + (permissionSwipeView.count > 1 ? permissionIndicator.implicitHeight : 0)
                : 0

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            Rectangle {
                anchors.fill: parent
                color: "transparent"
                border.color: global.theme.general.fore
                border.width: 1
                radius: 6
                opacity: 0.2

                SequentialAnimation on opacity {
                    running: permissionCards.visible
                    loops: Animation.Infinite

                    NumberAnimation {
                        from: 0.2
                        to: 0.8
                        duration: 450
                        easing.type: Easing.InOutSine
                    }

                    NumberAnimation {
                        from: 0.8
                        to: 0.2
                        duration: 850
                        easing.type: Easing.InOutSine
                    }

                    PauseAnimation {
                        duration: 250
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                SwipeView {
                    id: permissionSwipeView
                    clip: true
                    interactive: true
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.preferredHeight: currentItem ? currentItem.cardImplicitHeight : 0

                    Repeater {
                        model: permissionModel

                        delegate: Item {
                            id: permissionPage
                            required property string runtimeId
                            required property string role
                            required property string message
                            readonly property real cardImplicitHeight: permissionLayout.implicitHeight + 20

                            ColumnLayout {
                                id: permissionLayout
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    IconImage {
                                        color: global.theme.general.fore
                                        source: "qrc:/icon/shield.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: qsTr("Allow this action?")
                                        font.bold: true
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Label {
                                        text: permissionPage.role === "hardware" ? qsTr("Hardware") :
                                                permissionPage.role === "software" ? qsTr("Software") :
                                                    permissionPage.role === "supervisor" ? qsTr("Supervisor") : qsTr("Agent")
                                        color: global.theme.general.stroke
                                    }

                                    Button {
                                        text: qsTr("Deny")
                                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                        Layout.preferredWidth: 80; Layout.preferredHeight: 28

                                        onClicked: {
                                            root.permissionResponse(permissionPage.runtimeId, false)
                                        }
                                    }

                                    Button {
                                        text: qsTr("Allow")
                                        highlighted: true
                                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                        Layout.preferredWidth: 80; Layout.preferredHeight: 28

                                        onClicked: {
                                            root.permissionResponse(permissionPage.runtimeId, true)
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Item {
                                        Layout.preferredWidth: 16
                                    }

                                    Label {
                                        text: permissionPage.message
                                        color: global.theme.general.fore
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }
                            }
                        }
                    }
                }

                PageIndicator {
                    id: permissionIndicator
                    visible: permissionSwipeView.count > 1
                    count: permissionSwipeView.count
                    currentIndex: permissionSwipeView.currentIndex
                    Layout.fillWidth: false
                    Layout.preferredHeight: visible ? implicitHeight : 0
                    Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter

                    background: Rectangle {
                        color: "transparent"
                    }
                }
            }
        }

        Item {
            id: userInputCards
            visible: userInputModel.count > 0
            Layout.fillWidth: true
            Layout.preferredHeight: visible && userInputSwipeView.currentItem
                ? userInputSwipeView.currentItem.cardImplicitHeight
                + (userInputSwipeView.count > 1 ? userInputIndicator.implicitHeight : 0)
                : 0

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            Rectangle {
                anchors.fill: parent
                color: "transparent"
                border.color: global.theme.general.fore
                border.width: 1
                radius: 6
                opacity: 0.2

                SequentialAnimation on opacity {
                    running: userInputCards.visible
                    loops: Animation.Infinite

                    NumberAnimation {
                        from: 0.2
                        to: 0.8
                        duration: 450
                        easing.type: Easing.InOutSine
                    }

                    NumberAnimation {
                        from: 0.8
                        to: 0.2
                        duration: 850
                        easing.type: Easing.InOutSine
                    }

                    PauseAnimation {
                        duration: 250
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                SwipeView {
                    id: userInputSwipeView
                    clip: true
                    interactive: true
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.preferredHeight: currentItem ? currentItem.cardImplicitHeight : 0

                    Repeater {
                        model: userInputModel

                        delegate: Item {
                            id: userInputPage
                            required property string runtimeId
                            required property string role
                            required property string question
                            required property var options
                            readonly property real cardImplicitHeight: userInputLayout.implicitHeight + 20

                            function submit(): void {
                                const answer = answerTextField.text.trim()
                                if (answer.length === 0) return
                                root.userInputResponse(userInputPage.runtimeId, answer)
                            }

                            ColumnLayout {
                                id: userInputLayout
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 8

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    IconImage {
                                        color: global.theme.general.fore
                                        source: "qrc:/icon/chat.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: qsTr("Input required")
                                        font.bold: true
                                        Layout.fillWidth: true
                                    }

                                    Label {
                                        text: userInputPage.role === "hardware" ? qsTr("Hardware") :
                                                userInputPage.role === "software" ? qsTr("Software") :
                                                    userInputPage.role === "supervisor" ? qsTr("Supervisor") : qsTr("Agent")
                                        color: global.theme.general.stroke
                                    }
                                }

                                Label {
                                    text: userInputPage.question
                                    color: global.theme.general.fore
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 24
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 24
                                    spacing: 8

                                    Repeater {
                                        model: userInputPage.options

                                        delegate: Button {
                                            id: optionButton
                                            required property var modelData
                                            text: modelData.description
                                                ? modelData.label + " — " + modelData.description
                                                : modelData.label
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 28

                                            contentItem: Label {
                                                text: optionButton.text
                                                color: optionButton.palette.buttonText
                                                font: optionButton.font
                                                elide: Text.ElideRight
                                                horizontalAlignment: Text.AlignLeft
                                                verticalAlignment: Text.AlignVCenter
                                            }

                                            onClicked: {
                                                answerTextField.text = modelData.label
                                                answerTextField.forceActiveFocus()
                                                answerTextField.selectAll()
                                            }
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 24
                                    spacing: 8

                                    TextField {
                                        id: answerTextField
                                        placeholderText: qsTr("Enter your answer")
                                        selectByMouse: true
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 28

                                        onAccepted: userInputPage.submit()
                                    }

                                    Button {
                                        text: qsTr("Don't ask")
                                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                        Layout.preferredWidth: 80; Layout.preferredHeight: 28

                                        onClicked: {
                                            root.userInputResponse(userInputPage.runtimeId, "")
                                        }
                                    }

                                    Button {
                                        text: qsTr("Submit")
                                        highlighted: true
                                        enabled: answerTextField.text.trim().length > 0
                                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                        Layout.preferredWidth: 80; Layout.preferredHeight: 28

                                        onClicked: userInputPage.submit()
                                    }
                                }
                            }
                        }
                    }
                }

                PageIndicator {
                    id: userInputIndicator
                    visible: userInputSwipeView.count > 1
                    count: userInputSwipeView.count
                    currentIndex: userInputSwipeView.currentIndex
                    Layout.fillWidth: false
                    Layout.preferredHeight: visible ? implicitHeight : 0
                    Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter

                    background: Rectangle {
                        color: "transparent"
                    }
                }
            }
        }

        Item {
            id: changeCard
            visible: hasChanges && !minimized
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? changeLayout.implicitHeight + 20 : 0
            property var changes: ({})
            property bool minimized: true
            readonly property var steps: changes.steps ? changes.steps : []
            readonly property var fileDiffs: changes.fileDiffs ? changes.fileDiffs : ({})
            readonly property int additions: changes.additions ? changes.additions : 0
            readonly property int deletions: changes.deletions ? changes.deletions : 0
            readonly property bool committed: changes.committed === true
            readonly property bool applied: changes.applied === true
            readonly property string error: changes.error ? changes.error : ""
            readonly property var urls: Object.keys(fileDiffs)
            readonly property int fileCount: urls.length
            readonly property int changeCount: Math.max(steps.length, fileCount > 0 ? 1 : 0)
            readonly property bool hasChanges: changeCount > 0

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            ColumnLayout {
                id: changeLayout
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    IconImage {
                        color: global.theme.general.fore
                        source: "qrc:/icon/edit.svg"
                        sourceSize.width: 16; sourceSize.height: 16
                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    }

                    Label {
                        text: qsTr("Changes")
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Button {
                        id: changeUndoButton
                        checkable: true
                        enabled: root.agentModule.state === AgentState.Ready && changeCard.committed && changeCard.applied && changeCard.error.length === 0
                        leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                        flat: true
                        text: {
                            if (changeCard.error.length > 0) return qsTr("Unavailable")
                            if (changeCard.committed && !changeCard.applied) return qsTr("Undone")
                            return checked ? qsTr("Confirm") : qsTr("Undo")
                        }
                        icon.source: checked || changeCard.committed && !changeCard.applied ? "qrc:/icon/checkmark.svg" : "qrc:/icon/undo.svg"
                        icon.width: 16; icon.height: 16
                        implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                        Layout.preferredHeight: 24

                        onToggled: {
                            if (!checked) root.agentModule.changeRevert()
                        }

                        onEnabledChanged: {
                            if (!enabled) checked = false
                        }

                        Timer {
                            interval: 1000
                            running: parent.checked
                            onTriggered: parent.checked = false
                        }
                    }
                }

                ScrollView {
                    id: changeScrollView
                    clip: true
                    contentWidth: availableWidth
                    rightPadding: ScrollBar.vertical.width
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(changeContent.implicitHeight, 240)
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                    ScrollBar.vertical.minimumSize: Math.min(1, 20 / Math.max(1, ScrollBar.vertical.height))
                    ScrollBar.vertical.palette.mid: global.theme.general.stroke
                    ScrollBar.vertical.palette.dark: global.theme.general.strokePressed

                    ColumnLayout {
                        id: changeContent
                        width: changeScrollView.availableWidth
                        spacing: 6

                        Label {
                            visible: changeCard.error.length > 0
                            text: changeCard.error
                            color: global.theme.general.dangerFore3
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }

                        Label {
                            visible: changeCard.fileCount > 0
                            text: qsTr("Files")
                            color: global.theme.general.fore
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        Repeater {
                            model: changeCard.urls

                            delegate: RowLayout {
                                required property var modelData
                                readonly property var fileDiff: changeCard.fileDiffs[modelData]
                                Layout.fillWidth: true
                                spacing: 8

                                Item {
                                    Layout.preferredWidth: 16
                                }

                                Label {
                                    text: fileDiff.path
                                    color: global.theme.general.fore
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: "+" + fileDiff.additions
                                    color: global.theme.general.successFore3
                                }

                                Label {
                                    text: "-" + fileDiff.deletions
                                    color: global.theme.general.dangerFore3
                                }
                            }
                        }

                        Label {
                            visible: changeCard.steps.length > 0
                            text: qsTr("Operations")
                            color: global.theme.general.fore
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        Repeater {
                            model: changeCard.steps

                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 8

                                Item {
                                    Layout.preferredWidth: 16
                                }

                                Label {
                                    text: modelData
                                    color: global.theme.general.fore
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
            }
        }

        Item {
            id: overviewCard
            visible: planCard.steps.length > 0 || changeCard.hasChanges
            Layout.preferredWidth: visible ? overviewLayout.implicitWidth + 12 : 0
            Layout.preferredHeight: visible ? overviewLayout.implicitHeight + 12 : 0
            Layout.alignment: Qt.AlignHCenter

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            RowLayout {
                id: overviewLayout
                anchors.fill: parent
                anchors.margins: 6

                Button {
                    id: planButton
                    visible: planCard.steps.length > 0
                    leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                    flat: true
                    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                    Layout.preferredHeight: 24

                    contentItem: RowLayout {
                        spacing: 8

                        IconImage {
                            color: global.theme.general.fore
                            source: "qrc:/icon/taskList.svg"
                            sourceSize.width: 16; sourceSize.height: 16
                            Layout.preferredWidth: 16; Layout.preferredHeight: 16
                        }

                        Label {
                            text: planCard.completedCount + " / " + planCard.steps.length
                            Layout.preferredWidth: implicitWidth
                        }
                    }

                    onClicked: planCard.minimized = !planCard.minimized
                }

                Button {
                    id: changeButton
                    visible: changeCard.hasChanges
                    leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                    flat: true
                    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                    Layout.preferredHeight: 24

                    contentItem: RowLayout {
                        spacing: 8

                        IconImage {
                            color: global.theme.general.fore
                            source: "qrc:/icon/edit.svg"
                            sourceSize.width: 16; sourceSize.height: 16
                            Layout.preferredWidth: 16; Layout.preferredHeight: 16
                        }

                        FlipLabel {
                            text: changeCard.changeCount.toString()
                            color: global.theme.general.fore
                            Layout.preferredHeight: 24
                        }

                        Label {
                            text: qsTr("changes")
                            color: global.theme.general.fore
                            Layout.preferredWidth: implicitWidth
                        }

                        FlipLabel {
                            visible: changeCard.fileCount > 0
                            text: "+" + changeCard.additions
                            color: global.theme.general.successFore3
                            Layout.preferredHeight: 24
                        }

                        FlipLabel {
                            visible: changeCard.fileCount > 0
                            text: "-" + changeCard.deletions
                            color: global.theme.general.dangerFore3
                            Layout.preferredHeight: 24
                        }
                    }

                    onClicked: changeCard.minimized = !changeCard.minimized
                }
            }
        }

        Item {
            id: inputArea
            clip: true
            Layout.fillWidth: true
            Layout.minimumHeight: 84
            Layout.maximumHeight: 220
            Layout.preferredHeight: Math.max(Layout.minimumHeight, Math.min(Layout.maximumHeight,
                textArea.contentHeight + textArea.topPadding + textArea.bottomPadding + 42
                + attachmentFlow.height + (attachmentFlow.visible ? 12 : 0)))

            Behavior on Layout.preferredHeight {
                NumberAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }

            Rectangle {
                anchors.fill: parent
                color: global.theme.general.backSelected
                border.color: global.theme.general.stroke
                border.width: 1
                radius: 6
            }

            Flow {
                id: attachmentFlow
                visible: attachmentModel.count > 0
                anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                anchors.leftMargin: 10; anchors.rightMargin: 10; anchors.topMargin: visible ? 8 : 0
                spacing: 4
                height: visible ? implicitHeight : 0

                add: Transition {
                    ParallelAnimation {
                        NumberAnimation {
                            property: "opacity"
                            from: 0;
                            to: 1
                            duration: 160
                            easing.type: Easing.OutCubic
                        }
                        NumberAnimation {
                            property: "scale"
                            from: 0.92;
                            to: 1
                            duration: 160
                            easing.type: Easing.OutCubic
                        }
                    }
                }

                move: Transition {
                    NumberAnimation {
                        properties: "x,y"
                        duration: 180
                        easing.type: Easing.OutCubic
                    }
                }

                Repeater {
                    model: attachmentModel

                    delegate: Rectangle {
                        id: attachmentChip
                        required property int index
                        required property url attachmentUrl
                        required property string fileName
                        required property var iconSource
                        implicitWidth: Math.min(attachmentContent.implicitWidth, 220)
                        implicitHeight: 24
                        color: global.theme.general.backSelected
                        border.color: global.theme.general.stroke
                        border.width: 1
                        radius: 4

                        RowLayout {
                            id: attachmentContent
                            anchors.fill: parent
                            spacing: 0

                            Button {
                                id: attachmentButton
                                leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                                implicitWidth: attachmentButtonContent.implicitWidth + leftPadding + rightPadding
                                implicitHeight: attachmentButtonContent.implicitHeight
                                flat: true
                                Layout.fillWidth: true; Layout.fillHeight: true

                                contentItem: RowLayout {
                                    id: attachmentButtonContent
                                    spacing: 4

                                    Image {
                                        source: attachmentChip.iconSource
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: attachmentChip.fileName
                                        elide: Text.ElideRight
                                        Layout.maximumWidth: 160
                                    }
                                }

                                onClicked: global.documentModule.documentOpen(attachmentChip.attachmentUrl)
                            }

                            Button {
                                leftPadding: 0; rightPadding: 4; topPadding: 0; bottomPadding: 0
                                flat: true
                                icon.source: "qrc:/icon/dismiss.svg"
                                icon.width: 12; icon.height: 12
                                Layout.preferredWidth: 24; Layout.fillHeight: true

                                onClicked: root.agentModule.attachmentRemove(attachmentChip.attachmentUrl)
                            }
                        }
                    }
                }
            }

            ScrollView {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                anchors.top: attachmentFlow.bottom
                anchors.topMargin: attachmentFlow.visible ? 4 : 0
                bottomPadding: 42
                rightPadding: ScrollBar.vertical.width

                ScrollBar.vertical.minimumSize: Math.min(1, 20 / Math.max(1, ScrollBar.vertical.height))
                ScrollBar.vertical.palette.mid: global.theme.general.stroke
                ScrollBar.vertical.palette.dark: global.theme.general.strokePressed

                TextArea {
                    id: textArea
                    padding: 10
                    topPadding: 12
                    placeholderText: root.agentModule.state === AgentState.Ready ? qsTr("Ask a question or describe a task") : qsTr("Steer the current task")
                    textFormat: TextEdit.PlainText
                    verticalAlignment: TextEdit.AlignTop
                    wrapMode: TextEdit.Wrap
                    background: null
                    ContextMenu.menu: null

                    Keys.onPressed: (event) => {
                        if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !(event.modifiers & Qt.ShiftModifier)) {
                            root.requestSubmit()
                            event.accepted = true
                        }
                    }
                }
            }

            RowLayout {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                anchors.leftMargin: 7; anchors.rightMargin: 7; anchors.bottomMargin: 7
                spacing: 4

                Button {
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    flat: true
                    icon.source: "qrc:/icon/add.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28

                    onClicked: attachmentDialog.open()
                }

                Button {
                    id: strategyButton
                    readonly property int strategy: root.agentModule.strategy
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    checkable: true
                    checked: strategy === 1
                    enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                    flat: true
                    icon.source: checked ? "qrc:/icon/team.svg" : "qrc:/icon/solo.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28

                    onClicked: root.agentModule.strategy = checked ? 1 : 0

                    HoverHandler {
                        onHoveredChanged: {
                            if (!hovered) mainTooltip.text = ""
                        }
                        onPointChanged: {
                            mainTooltip.position = parent.mapToGlobal(point.position)
                            mainTooltip.text = strategyButton.strategy === 0
                                ? qsTr("Solo mode\nA general agent completes the task directly.\nClick to switch to Team mode.")
                                : qsTr("Team mode\nA supervisor coordinates specialized agents.\nClick to switch to Solo mode.")
                        }
                    }
                }

                Button {
                    id: modeButton
                    readonly property int mode: root.agentModule.mode
                    leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                    enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0 && mode >= AgentMode.Chat
                    flat: true
                    text: mode === AgentMode.Chat ? qsTr("Chat") :
                            mode === AgentMode.Read ? qsTr("Read") :
                                mode === AgentMode.Write ? qsTr("Write") :
                                    mode === AgentMode.FullAccess ? qsTr("Full access") : ""
                    icon.source: mode === AgentMode.Chat ? "qrc:/icon/chat.svg" :
                            mode === AgentMode.Read ? "qrc:/icon/eye.svg" :
                                mode === AgentMode.Write ? "qrc:/icon/edit.svg" :
                                    mode === AgentMode.FullAccess ? "qrc:/icon/lockOpen.svg" : ""
                    icon.color: !enabled ? global.theme.general.foreDisabled : mode === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.fore
                    icon.width: 16; icon.height: 16
                    palette.buttonText: !enabled ? global.theme.general.foreDisabled : mode === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.fore
                    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                    Layout.preferredHeight: 28

                    onClicked: {
                        const globalPos = modeButton.mapToGlobal(0, -modeMenu.implicitHeight - 4);
                        const localPos = modeMenu.parent.mapFromGlobal(globalPos.x, globalPos.y);
                        modeMenu.popup(localPos.x, localPos.y)
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    id: modelButton
                    leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                    enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0
                    flat: true
                    text: root.agentModule.modelName || qsTr("Select model")
                    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                    Layout.preferredHeight: 28

                    onClicked: {
                        const globalPos = modelButton.mapToGlobal(0, -modelMenu.implicitHeight - 4);
                        const localPos = modelMenu.parent.mapFromGlobal(globalPos.x, globalPos.y);
                        modelMenu.popup(localPos.x, localPos.y)
                    }
                }

                Flipable {
                    id: usageLayout
                    property double currentUsage: 0
                    readonly property double contextWindow: root.agentModule.contextWindow
                    property bool compactPending: false
                    visible: contextWindow > 0
                    Layout.leftMargin: 4; Layout.rightMargin: 4
                    Layout.preferredWidth: Math.max(usageContent.implicitWidth, compactButton.implicitWidth)
                    Layout.preferredHeight: 28

                    function formatTokens(tokens: double): string {
                        if (tokens >= 1000000) return (tokens / 1000000).toFixed(tokens % 1000000 === 0 ? 0 : 1) + "M"
                        if (tokens >= 1000) return (tokens / 1000).toFixed(tokens % 1000 === 0 ? 0 : 1) + "k"
                        return tokens.toString()
                    }

                    function exactTokens(tokens: double): string {
                        return tokens > 0 ? Number(tokens).toLocaleString(Qt.locale(), "f", 0) : "-"
                    }

                    front: Item {
                        anchors.fill: parent

                        RowLayout {
                            id: usageContent
                            anchors.centerIn: parent
                            spacing: 4

                            FlipLabel {
                                id: contextLabel
                                text: usageLayout.currentUsage > 0
                                    ? usageLayout.formatTokens(usageLayout.currentUsage)
                                    : "-"
                            }

                            Label {
                                text: "/"
                                color: global.theme.general.stroke
                                verticalAlignment: Text.AlignVCenter
                                Layout.preferredHeight: 28
                            }

                            Label {
                                text: usageLayout.formatTokens(usageLayout.contextWindow)
                                color: global.theme.general.stroke
                                verticalAlignment: Text.AlignVCenter
                                Layout.preferredHeight: 28
                            }
                        }
                    }

                    back: RowLayout {
                        id: compactButton
                        anchors.centerIn: parent
                        spacing: 5

                        IconImage {
                            color: global.theme.general.warningFore3
                            source: "qrc:/icon/arrowMinimize.svg"
                            sourceSize.width: 16; sourceSize.height: 16
                            Layout.preferredWidth: 16; Layout.preferredHeight: 16
                        }

                        Label {
                            id: compactLabel
                            text: qsTr("Compact")
                            color: global.theme.general.warningFore3
                        }
                    }

                    transform: Rotation {
                        origin.x: usageLayout.width / 2
                        origin.y: usageLayout.height / 2
                        axis.x: 0; axis.y: 1; axis.z: 0
                        angle: usageLayout.compactPending ? -180 : 0

                        Behavior on angle {
                            NumberAnimation {
                                duration: 200
                                easing.type: Easing.InOutCubic
                            }
                        }
                    }

                    TapHandler {
                        enabled: root.agentModule.state === AgentState.Ready && usageLayout.currentUsage > 0

                        onTapped: {
                            if (!usageLayout.compactPending) {
                                usageLayout.compactPending = true
                                compactTimer.restart()
                            } else {
                                compactTimer.stop()
                                usageLayout.compactPending = false
                                root.agentModule.compact()
                            }
                        }
                    }

                    Timer {
                        id: compactTimer
                        interval: 1500

                        onTriggered: usageLayout.compactPending = false
                    }

                    HoverHandler {
                        onHoveredChanged: {
                            if (!hovered) mainTooltip.text = ""
                        }
                        onPointChanged: {
                            mainTooltip.position = parent.mapToGlobal(point.position)
                            const action = usageLayout.currentUsage > 0 ? qsTr("Click to compact context") : qsTr("Context will update after the next response")
                            mainTooltip.text = qsTr("Context: %1 / %2\n%3")
                                .arg(usageLayout.exactTokens(usageLayout.currentUsage))
                                .arg(usageLayout.exactTokens(usageLayout.contextWindow))
                                .arg(action)
                        }
                    }
                }

                Button {
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    enabled: root.agentModule.state === AgentState.Ready && root.agentModule.goalState === 0 && turnListView.count > 0
                    flat: true
                    icon.source: "qrc:/icon/undo.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28

                    onClicked: root.agentModule.conversationRollback()
                }

                Button {
                    id: micButton
                    visible: false
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    checkable: true
                    flat: true
                    icon.source: "qrc:/icon/mic.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28
                }

                Button {
                    id: sendButton
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    enabled: root.agentModule.state !== AgentState.Ready || textArea.text.trim().length > 0
                    icon.source: root.agentModule.state === AgentState.Ready || textArea.text.trim().length > 0 ? "qrc:/icon/send.svg" : "qrc:/icon/stop.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28

                    onClicked: root.requestSubmit()
                }
            }
        }
    }

    Button {
        id: followTailButton
        visible: !chatView.followTail
        z: 1
        x: mainLayout.x + chatView.parent.x + chatView.x + (chatView.width - width) / 2
        y: mainLayout.y + inputArea.y - height - 8
        width: 32; height: 32
        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
        hoverEnabled: true

        contentItem: Item {
            IconImage {
                anchors.centerIn: parent
                width: 16; height: 16
                visible: root.agentModule.state === AgentState.Ready
                color: global.theme.general.fore
                source: "qrc:/icon/arrowDown.svg"
                sourceSize.width: 16; sourceSize.height: 16
            }

            Item {
                id: dotsIndicator
                anchors.centerIn: parent
                width: 16; height: 16
                visible: root.agentModule.state !== AgentState.Ready

                Repeater {
                    model: 3

                    Rectangle {
                        required property int index
                        x: index * 6
                        y: 6
                        width: 4; height: 4
                        radius: 2
                        color: global.theme.general.fore

                        SequentialAnimation on y {
                            running: dotsIndicator.visible && followTailButton.visible
                            loops: Animation.Infinite
                            PauseAnimation { duration: index * 120 }
                            NumberAnimation { from: 6; to: 1; duration: 200; easing.type: Easing.OutQuad }
                            NumberAnimation { from: 1; to: 6; duration: 200; easing.type: Easing.InQuad }
                            PauseAnimation { duration: (2 - index) * 120 + 360 }
                        }
                    }
                }
            }
        }

        background: Rectangle {
            color: followTailButton.hovered ? global.theme.general.backHover : global.theme.general.backSelected
            border.color: global.theme.general.stroke
            border.width: 1
            radius: width / 2
        }

        onClicked: {
            chatView.followTail = true
            root.followToTail()
        }
    }

    Component {
        id: turnComponent

        ColumnLayout {
            id: turnItem
            required property int index
            required property var turn
            width: chatView.availableWidth
            height: implicitHeight
            spacing: 6
            property int elapsedSeconds: 0
            readonly property bool running: turn.finishedAt === 0

            function elapsedUpdate(): void {
                const end = turn.finishedAt === 0 ? Date.now() : turn.finishedAt
                elapsedSeconds = Math.max(0, Math.floor((end - turn.startedAt) / 1000))
            }

            function durationText(): string {
                if (elapsedSeconds < 60) return elapsedSeconds + "s"
                return Math.floor(elapsedSeconds / 60) + "m " + elapsedSeconds % 60 + "s"
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    verticalAlignment: Text.AlignVCenter
                    text: (turnItem.running ? "Working for " : "Worked for ") + turnItem.durationText()
                    Layout.preferredHeight: 24
                }

                Button {
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    flat: true
                    icon.source: turnItem.turn.collapsed ? "qrc:/icon/arrowCollapse.svg" : "qrc:/icon/arrowExpand.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                    onClicked: turnItem.turn.collapsed = !turnItem.turn.collapsed
                }

                Item {
                    Layout.fillWidth: true
                }
            }

            Rectangle {
                color: global.theme.general.stroke
                Layout.fillWidth: true; Layout.preferredHeight: 1
            }

            ColumnLayout {
                id: turnContent
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: turnItem.turn.blocks

                    delegate: DelegateChooser {
                        role: "type"

                        DelegateChoice {
                            roleValue: "subagent"
                            delegate: ColumnLayout {
                                id: subagentGroup
                                required property var modelData
                                property var subagent: modelData
                                visible: !turnItem.turn.collapsed
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    Layout.fillWidth: true; Layout.preferredHeight: 24
                                    spacing: 4

                                    IconImage {
                                        color: global.theme.general.stroke
                                        source: "qrc:/icon/team.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: subagentGroup.subagent.count === 1
                                              ? qsTr("1 action") : qsTr("%1 actions").arg(subagentGroup.subagent.count)
                                        color: global.theme.general.stroke
                                    }

                                    IconImage {
                                        color: global.theme.general.stroke
                                        source: subagentGroup.subagent.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16

                                        TapHandler {
                                            onTapped: subagentGroup.subagent.expanded = !subagentGroup.subagent.expanded
                                        }
                                    }

                                    Item {
                                        Layout.fillWidth: true
                                    }
                                }

                                ColumnLayout {
                                    visible: subagentGroup.subagent.expanded
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Repeater {
                                        model: subagentGroup.subagent.actions

                                        delegate: Label {
                                            required property string modelData
                                            text: modelData
                                            textFormat: Text.PlainText
                                            color: global.theme.general.stroke
                                            elide: Text.ElideRight
                                            wrapMode: Text.NoWrap
                                            Layout.fillWidth: true; Layout.preferredHeight: 24
                                        }
                                    }
                                }
                            }
                        }

                        DelegateChoice {
                            roleValue: "tool"
                            delegate: ColumnLayout {
                                id: toolGroup
                                required property var modelData
                                property var group: modelData
                                visible: !turnItem.turn.collapsed
                                Layout.fillWidth: true
                                spacing: 2

                                RowLayout {
                                    Layout.fillWidth: true; Layout.preferredHeight: 24
                                    spacing: 4

                                    IconImage {
                                        color: global.theme.general.stroke
                                        source: "qrc:/icon/wrenchScrewdriver.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: toolGroup.group.count === 1 ? qsTr("Used 1 tool") : qsTr("Used %1 tools").arg(toolGroup.group.count)
                                        color: global.theme.general.stroke
                                    }

                                    IconImage {
                                        color: global.theme.general.stroke
                                        source: toolGroup.group.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                        sourceSize.width: 16; sourceSize.height: 16
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16

                                        TapHandler {
                                            onTapped: toolGroup.group.expanded = !toolGroup.group.expanded
                                        }
                                    }

                                    Item {
                                        Layout.fillWidth: true
                                    }
                                }

                                ColumnLayout {
                                    visible: toolGroup.group.expanded
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Repeater {
                                        model: toolGroup.group.messages

                                        delegate: ChatItem {
                                            turn: turnItem.turn
                                        }
                                    }
                                }
                            }
                        }

                        DelegateChoice {
                            delegate: ChatItem {
                                turn: turnItem.turn
                            }
                        }
                    }
                }

                RowLayout {
                    id: activityItem
                    visible: turnItem.turn.activity.length > 0 && !turnItem.turn.collapsed
                    Layout.fillWidth: true; Layout.preferredHeight: 24
                    spacing: 6

                    Item {
                        id: activityVisual
                        Layout.preferredWidth: activityContent.implicitWidth
                        Layout.preferredHeight: 24

                        RowLayout {
                            id: activityContent
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 6

                            IconImage {
                                color: global.theme.general.stroke
                                source: turnItem.turn.activityIcon
                                sourceSize.width: 16; sourceSize.height: 16
                                Layout.preferredWidth: 16; Layout.preferredHeight: 16
                            }

                            Label {
                                text: turnItem.turn.activity
                                color: global.theme.general.stroke
                            }
                        }

                        Item {
                            id: activityHighlightSource
                            anchors.fill: parent
                            visible: false
                            layer.enabled: true

                            RowLayout {
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 6

                                IconImage {
                                    color: global.theme.general.fore
                                    source: turnItem.turn.activityIcon
                                    sourceSize.width: 16; sourceSize.height: 16
                                    Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                }

                                Label {
                                    text: turnItem.turn.activity
                                    color: global.theme.general.fore
                                }
                            }
                        }

                        Item {
                            id: activityHighlightMask
                            anchors.fill: parent
                            visible: false
                            layer.enabled: true

                            Rectangle {
                                id: activitySweep
                                width: 32
                                height: parent.height
                                gradient: Gradient {
                                    orientation: Gradient.Horizontal
                                    GradientStop { position: 0; color: "transparent" }
                                    GradientStop { position: 0.5; color: "white" }
                                    GradientStop { position: 1; color: "transparent" }
                                }

                                SequentialAnimation on x {
                                    running: activityItem.visible
                                    loops: Animation.Infinite

                                    NumberAnimation {
                                        from: -activitySweep.width
                                        to: activityVisual.width
                                        duration: 1600
                                        easing.type: Easing.InOutCubic
                                    }

                                    PauseAnimation {
                                        duration: 500
                                    }
                                }
                            }
                        }

                        MultiEffect {
                            anchors.fill: parent
                            source: activityHighlightSource
                            maskEnabled: true
                            maskSource: activityHighlightMask
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }
            }

            Timer {
                interval: 1000
                repeat: true
                running: turnItem.running
                triggeredOnStart: true
                onTriggered: turnItem.elapsedUpdate()
            }

            Connections {
                target: turnItem.turn
                function onChangeFinishedAt(): void { turnItem.elapsedUpdate() }
            }

            Component.onCompleted: elapsedUpdate()
        }
    }

    component ChatItem: ColumnLayout {
            id: chatItem
            required property var modelData
            required property var turn
            property var chat: modelData
            readonly property string messageId: chat ? chat.id : ""
            readonly property string role: chat ? chat.role : ""
            readonly property string contentBuffer: chat ? chat.content : ""
            readonly property var attachments: chat ? chat.attachments : []
            spacing: 4
            visible: (contentBuffer.length > 0 || attachments.length > 0) && (!turn.collapsed || role === "user" || role === "assistant")
            Layout.preferredWidth: role === "assistant" || role === "comment" || role === "tool"
                                   ? chatView.availableWidth
                                   : Math.min(chatView.availableWidth * 0.8, implicitWidth)
            Layout.alignment: role === "user" || role === "steering" ? Qt.AlignRight : Qt.AlignLeft

            function flush(): void {
                markdownModel.flush()
            }

            function contentUpdate(): void {
                markdownModel.source = contentBuffer
                if (turn.finishedAt !== 0) flush()
            }

            MarkdownModel {
                id: markdownModel
            }

            onRoleChanged: {
                if (role === "assistant") flush()
            }

            onContentBufferChanged: contentUpdate()
            Component.onCompleted: {
                markdownModel.source = contentBuffer
                flush()
            }

            Control {
                id: messageBody
                visible: chatItem.contentBuffer.length > 0
                leftPadding: chatItem.role === "user" || chatItem.role === "steering" ? 12 : 0
                rightPadding: leftPadding
                topPadding: chatItem.role === "user" || chatItem.role === "steering" ? 8 : 0
                bottomPadding: topPadding
                Layout.fillWidth: chatItem.role === "assistant" || chatItem.role === "comment" || chatItem.role === "tool"
                Layout.maximumWidth: chatItem.role === "user" || chatItem.role === "steering"
                                     ? chatView.availableWidth * 0.8
                                     : chatView.availableWidth
                Layout.alignment: chatItem.role === "user" || chatItem.role === "steering" ? Qt.AlignRight : Qt.AlignLeft

                background: Rectangle {
                    color: chatItem.role === "user" || chatItem.role === "steering" ? global.theme.general.backSelected :
                            chatItem.role === "comment" || chatItem.role === "assistant" ? "transparent" :
                                chatItem.role === "tool" ? "transparent" : global.theme.general.dangerBack2
                    radius: 16
                }

                contentItem: ColumnLayout {
                    spacing: 8

                    Repeater {
                        model: markdownModel
                        delegate: DelegateChooser {
                            role: "type"

                            DelegateChoice {
                                roleValue: MarkdownModel.Markdown
                                delegate: TextArea {
                                    id: markdownText
                                    required property string content
                                    text: content
                                    readOnly: true
                                    textFormat: TextEdit.MarkdownText
                                    wrapMode: Text.Wrap
                                    ContextMenu.menu: null
                                    color: chatItem.role === "tool" ? global.theme.general.stroke : global.theme.general.fore
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    background: null
                                    Layout.fillWidth: true

                                    HoverHandler {
                                        cursorShape: markdownText.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
                                    }

                                    TapHandler {
                                        acceptedButtons: Qt.LeftButton

                                        onTapped: {
                                            if (markdownText.hoveredLink) global.documentModule.documentOpen(markdownText.hoveredLink)
                                        }
                                    }

                                    TapHandler {
                                        acceptedButtons: Qt.RightButton

                                        onTapped: {
                                            if (!markdownText.hoveredLink) return
                                            mainLinkMenu.url = markdownText.hoveredLink
                                            mainLinkMenu.popup()
                                        }
                                    }
                                }
                            }

                            DelegateChoice {
                                roleValue: MarkdownModel.Code
                                delegate: Control {
                                    id: codeBlock
                                    required property string content
                                    required property string language
                                    padding: 0
                                    topPadding: 8
                                    Layout.fillWidth: true

                                    background: Rectangle {
                                        color: global.theme.general.backSelected
                                        radius: 16
                                    }

                                    contentItem: ColumnLayout {
                                        spacing: 0

                                        RowLayout {
                                            Layout.fillWidth: true; Layout.preferredHeight: 24
                                            Layout.leftMargin: 12; Layout.rightMargin: 8
                                            spacing: 4

                                            IconImage {
                                                color: global.theme.general.fore
                                                source: "qrc:/icon/code.svg"
                                                sourceSize.width: 16; sourceSize.height: 16
                                                Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                                Layout.alignment: Qt.AlignVCenter
                                            }

                                            Label {
                                                text: codeBlock.language || qsTr("Code")
                                                verticalAlignment: Text.AlignVCenter
                                                Layout.fillWidth: true; Layout.fillHeight: true
                                            }

                                            Button {
                                                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                                flat: true
                                                icon.source: "qrc:/icon/copy.svg"
                                                icon.width: 16; icon.height: 16
                                                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                                onClicked: global.fileModule.copyToClipboard(codeBlock.content)
                                            }
                                        }

                                        Flickable {
                                            id: codeFlickable
                                            clip: true
                                            interactive: false
                                            boundsBehavior: Flickable.StopAtBounds
                                            contentWidth: Math.max(width, codeText.contentWidth + codeText.leftPadding + codeText.rightPadding)
                                            contentHeight: codeText.implicitHeight
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: codeText.implicitHeight + (codeScrollBar.visible ? codeScrollBar.implicitHeight : 0)

                                            ScrollBar.horizontal: ScrollBar {
                                                minimumSize: Math.min(1, 20 / Math.max(1, width))
                                                id: codeScrollBar
                                                policy: ScrollBar.AsNeeded
                                                palette {
                                                    mid: global.theme.general.stroke
                                                    dark: global.theme.general.strokePressed
                                                }
                                            }

                                            TextArea {
                                                id: codeText
                                                width: codeFlickable.contentWidth
                                                text: codeBlock.content
                                                font.family: "Consolas"
                                                readOnly: true
                                                textFormat: TextEdit.PlainText
                                                wrapMode: TextEdit.NoWrap
                                                ContextMenu.menu: null
                                                color: global.theme.general.fore
                                                leftPadding: 12; rightPadding: 12; topPadding: 8; bottomPadding: 8
                                                background: null
                                            }
                                        }
                                    }
                                }
                            }

                            DelegateChoice {
                                roleValue: MarkdownModel.Table
                                delegate: Control {
                                    id: tableBlock
                                    required property string content
                                    required property var tableModel
                                    padding: 0
                                    topPadding: 8
                                    clip: true
                                    Layout.fillWidth: true

                                    background: Rectangle {
                                        color: global.theme.general.backSelected
                                        radius: 16
                                    }

                                    contentItem: ColumnLayout {
                                        spacing: 0

                                        RowLayout {
                                            Layout.fillWidth: true; Layout.preferredHeight: 24
                                            Layout.leftMargin: 12; Layout.rightMargin: 8
                                            spacing: 4

                                            IconImage {
                                                color: global.theme.general.fore
                                                source: "qrc:/icon/table.svg"
                                                sourceSize.width: 16; sourceSize.height: 16
                                                Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                                Layout.alignment: Qt.AlignVCenter
                                            }

                                            Label {
                                                text: qsTr("Table")
                                                verticalAlignment: Text.AlignVCenter
                                                Layout.fillWidth: true; Layout.fillHeight: true
                                            }

                                            Button {
                                                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                                flat: true
                                                icon.source: "qrc:/icon/copy.svg"
                                                icon.width: 16; icon.height: 16
                                                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                                onClicked: global.fileModule.copyToClipboard(tableBlock.content)
                                            }
                                        }

                                        Rectangle {
                                            color: global.theme.general.backSelected
                                            Layout.fillWidth: true
                                            Layout.leftMargin: 12; Layout.rightMargin: 12
                                            Layout.topMargin: 8; Layout.bottomMargin: 8
                                            Layout.preferredHeight: 32 + tableBlock.tableModel.rows * 32 + (tableScrollBar.visible ? tableScrollBar.implicitHeight : 0)

                                            ColumnLayout {
                                                anchors.fill: parent
                                                spacing: 0

                                                HorizontalHeaderView {
                                                    id: tableHeader
                                                    syncView: tableView
                                                    interactive: false
                                                    columnSpacing: 0
                                                    clip: true
                                                    Layout.fillWidth: true; Layout.preferredHeight: 32

                                                    delegate: HorizontalHeaderViewDelegate {
                                                        id: tableHeaderDelegate
                                                        implicitWidth: 160; implicitHeight: 32
                                                        padding: 0

                                                        background: Rectangle {
                                                            color: global.theme.general.backHover

                                                            Rectangle {
                                                                anchors.right: parent.right
                                                                width: 1; height: parent.height
                                                                color: global.theme.general.stroke
                                                                visible: tableHeaderDelegate.column < tableBlock.tableModel.columns - 1
                                                            }
                                                        }

                                                        contentItem: Label {
                                                            id: tableHeaderText
                                                            text: tableHeaderDelegate.model.display
                                                            textFormat: Text.MarkdownText
                                                            color: global.theme.general.fore
                                                            font.bold: true
                                                            leftPadding: 8; rightPadding: 8
                                                            horizontalAlignment: tableHeaderDelegate.model.alignment
                                                            verticalAlignment: Text.AlignVCenter
                                                            elide: Text.ElideRight

                                                            HoverHandler {
                                                                cursorShape: tableHeaderText.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
                                                            }

                                                            TapHandler {
                                                                acceptedButtons: Qt.LeftButton

                                                                onTapped: {
                                                                    if (tableHeaderText.hoveredLink) global.documentModule.documentOpen(tableHeaderText.hoveredLink)
                                                                }
                                                            }

                                                            TapHandler {
                                                                acceptedButtons: Qt.RightButton

                                                                onTapped: {
                                                                    if (!tableHeaderText.hoveredLink) return
                                                                    mainLinkMenu.url = tableHeaderText.hoveredLink
                                                                    mainLinkMenu.popup()
                                                                }
                                                            }
                                                        }
                                                    }
                                                }

                                                TableView {
                                                    id: tableView
                                                    model: tableBlock.tableModel
                                                    alternatingRows: false
                                                    interactive: false
                                                    resizableColumns: true
                                                    rowSpacing: 0; columnSpacing: 0
                                                    boundsBehavior: Flickable.StopAtBounds
                                                    clip: true
                                                    Layout.fillWidth: true
                                                    Layout.preferredHeight: tableBlock.tableModel.rows * 32 + (tableScrollBar.visible ? tableScrollBar.implicitHeight : 0)

                                                    columnWidthProvider: function(column: int): real {
                                                        const explicitWidth = explicitColumnWidth(column)
                                                        if (explicitWidth >= 0) return explicitWidth
                                                        return Math.max(160, width / tableBlock.tableModel.columns)
                                                    }

                                                    ScrollBar.horizontal: ScrollBar {
                                                        minimumSize: Math.min(1, 20 / Math.max(1, width))
                                                        id: tableScrollBar
                                                        policy: ScrollBar.AsNeeded
                                                        palette {
                                                            mid: global.theme.general.stroke
                                                            dark: global.theme.general.strokePressed
                                                        }
                                                    }

                                                    delegate: TableViewDelegate {
                                                        id: tableCell
                                                        implicitWidth: 160; implicitHeight: 32
                                                        padding: 0

                                                        background: Rectangle {
                                                            color: tableCell.row % 2 === 0 ? global.theme.general.backSelected : global.theme.general.backHover

                                                            Rectangle {
                                                                anchors.right: parent.right
                                                                width: 1; height: parent.height
                                                                color: global.theme.general.stroke
                                                                visible: tableCell.column < tableBlock.tableModel.columns - 1
                                                            }
                                                        }

                                                        contentItem: Label {
                                                            id: tableCellText
                                                            text: tableCell.model.display
                                                            textFormat: Text.MarkdownText
                                                            color: global.theme.general.fore
                                                            leftPadding: 8; rightPadding: 8
                                                            horizontalAlignment: tableCell.model.alignment
                                                            verticalAlignment: Text.AlignVCenter
                                                            elide: Text.ElideRight

                                                            HoverHandler {
                                                                cursorShape: tableCellText.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
                                                            }

                                                            TapHandler {
                                                                acceptedButtons: Qt.LeftButton

                                                                onTapped: {
                                                                    if (tableCellText.hoveredLink) global.documentModule.documentOpen(tableCellText.hoveredLink)
                                                                }
                                                            }

                                                            TapHandler {
                                                                acceptedButtons: Qt.RightButton

                                                                onTapped: {
                                                                    if (!tableCellText.hoveredLink) return
                                                                    mainLinkMenu.url = tableCellText.hoveredLink
                                                                    mainLinkMenu.popup()
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Flow {
                id: messageAttachmentFlow
                layoutDirection: Qt.RightToLeft
                spacing: 4
                visible: chatItem.attachments.length > 0
                Layout.preferredWidth: Math.min(implicitWidth, chatView.availableWidth * 0.8)
                Layout.preferredHeight: visible ? implicitHeight : 0
                Layout.alignment: Qt.AlignRight

                Repeater {
                    model: chatItem.attachments

                    delegate: Rectangle {
                        id: messageAttachmentChip
                        required property var modelData
                        implicitWidth: Math.min(messageAttachmentButton.implicitWidth, 220)
                        implicitHeight: 24
                        color: global.theme.general.backSelected
                        border.color: global.theme.general.stroke
                        border.width: 1
                        radius: 4

                        Button {
                            id: messageAttachmentButton
                            anchors.fill: parent
                            leftPadding: 4; rightPadding: 4; topPadding: 0; bottomPadding: 0
                            flat: true

                            contentItem: RowLayout {
                                spacing: 4

                                Image {
                                    source: messageAttachmentChip.modelData.iconSource
                                    sourceSize.width: 16; sourceSize.height: 16
                                    Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                }

                                Label {
                                    text: messageAttachmentChip.modelData.fileName
                                    elide: Text.ElideRight
                                    Layout.maximumWidth: 160
                                }
                            }

                            onClicked: global.documentModule.documentOpen(messageAttachmentChip.modelData.attachmentUrl)
                        }
                    }
                }
            }

            RowLayout {
                id: messageInfoRow
                visible: chatItem.role === "user" || chatItem.role === "assistant"
                opacity: chatHover.hovered ? 1 : 0
                enabled: opacity > 0
                spacing: 2
                Layout.preferredHeight: visible ? 24 : 0
                Layout.alignment: chatItem.role === "user" ? Qt.AlignRight : Qt.AlignLeft

                Label {
                    text: Qt.formatDateTime(new Date(chatItem.role === "user" ? chatItem.turn.startedAt : chatItem.turn.finishedAt), "HH:mm")
                    color: global.theme.general.stroke
                }

                Button {
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    flat: true
                    icon.source: "qrc:/icon/copy.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                    onClicked: global.fileModule.copyToClipboard(chatItem.contentBuffer)
                }

                Behavior on opacity {
                    NumberAnimation {
                        duration: 150
                    }
                }
            }

            HoverHandler {
                id: chatHover
                cursorShape: Qt.IBeamCursor
            }
    }

    SmoothedAnimation {
        id: followAnimation
        target: chatView
        property: "contentY"
        duration: 160
        velocity: -1
        maximumEasingTime: 60
    }

    Connections {
        target: chatView

        function onMovementStarted(): void {
            chatView.followTail = false
            root.scrollStop()
        }

        function onMovementEnded(): void {
            chatView.followTail = chatView.atYEnd
        }

        function onContentHeightChanged(): void {
            root.followToTail()
        }
    }

    function attachmentAdd(documentUrl: url, fileName: string, iconSource: url): void {
        attachmentModel.append({
            "attachmentUrl": documentUrl,
            "fileName": fileName,
            "iconSource": iconSource
        })
    }

    function attachmentRemove(index: int): void {
        attachmentModel.remove(index)
    }

    function attachmentsClear(): void {
        attachmentModel.clear()
    }

    function followToTail(): void {
        if (!chatView.followTail) return
        const target = Math.max(chatView.originY, chatView.originY + chatView.contentHeight - chatView.height)
        followAnimation.stop()
        followAnimation.from = chatView.contentY
        followAnimation.to = target
        followAnimation.start()
    }

    function navigateTo(index: int): void {
        scrollStop()
        chatView.positionViewAtIndex(index, ListView.Beginning)
        chatView.followTail = index === chatView.count - 1
    }

    function scrollStop(): void {
        followAnimation.stop()
    }

    function turnCreate(): void {
        planCard.explanation = ""
        planCard.steps = []
        planCard.minimized = false
        changeCard.changes = ({})
        changeCard.minimized = true
    }

    function turnFinish(): void {
        planCard.minimized = true
        changeCard.minimized = false
    }

    function turnClear(): void {
        scrollStop()
        chatView.followTail = true
        planCard.explanation = ""
        planCard.steps = []
        planCard.minimized = true
        changeCard.changes = ({})
        changeCard.minimized = true
        permissionModel.clear()
        userInputModel.clear()
        usageUpdate(0)
    }

    function permissionRequest(runtimeId: string, role: string, message: string): void {
        permissionModel.append({
            "runtimeId": runtimeId,
            "role": role,
            "message": message
        })
        permissionSwipeView.currentIndex = permissionModel.count - 1
    }

    function permissionResponse(runtimeId: string, status: bool): void {
        root.agentModule.permission(runtimeId, status)
        for (let index = 0; index < permissionModel.count; ++index) {
            if (permissionModel.get(index).runtimeId !== runtimeId) continue
            permissionModel.remove(index)
            permissionSwipeView.currentIndex = Math.min(permissionSwipeView.currentIndex, permissionModel.count - 1)
            return
        }
    }

    function userInputRequest(runtimeId: string, role: string, request): void {
        const question = request && request.question ? request.question : ""
        const options = request && request.options ? request.options : []
        userInputModel.append({
            "runtimeId": runtimeId,
            "role": role,
            "question": question,
            "options": options
        })
        userInputSwipeView.currentIndex = userInputModel.count - 1
    }

    function userInputResponse(runtimeId: string, answer: string): void {
        root.agentModule.userInput(runtimeId, answer)
        for (let index = 0; index < userInputModel.count; ++index) {
            if (userInputModel.get(index).runtimeId !== runtimeId) continue
            userInputModel.remove(index)
            userInputSwipeView.currentIndex = Math.min(userInputSwipeView.currentIndex, userInputModel.count - 1)
            return
        }
    }

    function planUpdate(plan): void {
        planCard.explanation = plan.explanation ? plan.explanation : ""
        planCard.steps = plan.plan ? plan.plan : []
    }

    function changeUpdate(changes): void {
        changeCard.changes = changes ? changes : ({})
    }

    function usageUpdate(totalTokens: double): void {
        usageLayout.currentUsage = totalTokens || 0
    }

    Connections {
        target: root.agentModule
        function onSetInputText(text) { textArea.text = text }
    }

    Dialog {
        id: renameDialog
        parent: mainScreen
        popupType: Popup.Item
        anchors.centerIn: parent
        width: 600
        modal: true
        title: qsTr("Rename Conversation")
        standardButtons: Dialog.Ok

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            renameTextField.text = conversationComboBox.currentText
            renameTextField.forceActiveFocus()
            renameTextField.selectAll()
        }
        onAccepted: root.agentModule.conversationRename(renameTextField.text)

        TextField {
            id: renameTextField
            width: parent.width
            placeholderText: qsTr("Enter new name:")

            onAccepted: renameDialog.accept()
            Keys.onEscapePressed: renameDialog.reject()
        }
    }

    Menu {
        id: modeMenu
        parent: mainOverlay
        popupType: Popup.Item
        implicitWidth: 400
        readonly property var modes: [
            {
                "value": AgentMode.Chat,
                "title": qsTr("Chat"),
                "description": qsTr("Answer questions without tool access."),
                "icon": "qrc:/icon/chat.svg"
            },
            {
                "value": AgentMode.Read,
                "title": qsTr("Read"),
                "description": qsTr("Inspect the workspace without making changes."),
                "icon": "qrc:/icon/eye.svg"
            },
            {
                "value": AgentMode.Write,
                "title": qsTr("Write"),
                "description": qsTr("Inspect and modify workspace data."),
                "icon": "qrc:/icon/edit.svg"
            },
            {
                "value": AgentMode.FullAccess,
                "title": qsTr("Full access"),
                "description": qsTr("Run programs and use every available tool."),
                "icon": "qrc:/icon/lockOpen.svg"
            }
        ]

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Instantiator {
            model: modeMenu.modes

            delegate: MenuItem {
                id: modeItem
                required property var modelData
                leftPadding: 10
                topPadding: 0; bottomPadding: 0
                implicitWidth: modeMenu.availableWidth
                implicitHeight: 58

                contentItem: RowLayout {
                    spacing: 10

                    IconImage {
                        color: modeItem.modelData.value === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.fore
                        source: modeItem.modelData.icon
                        sourceSize.width: 18; sourceSize.height: 18
                        Layout.preferredWidth: 20; Layout.preferredHeight: 20
                    }

                    ColumnLayout {
                        spacing: 2
                        Layout.fillWidth: true

                        Label {
                            text: modeItem.modelData.title
                            color: modeItem.modelData.value === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.fore
                            font.bold: true
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Label {
                            text: modeItem.modelData.description
                            color: modeItem.modelData.value === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.stroke
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    IconImage {
                        visible: modeButton.mode === modeItem.modelData.value
                        color: modeItem.modelData.value === AgentMode.FullAccess ? global.theme.general.warningFore3 : global.theme.general.fore
                        source: "qrc:/icon/checkmark.svg"
                        sourceSize.width: 16; sourceSize.height: 16
                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    }
                }

                onTriggered: root.agentModule.mode = modelData.value
            }

            onObjectAdded: (index, object) => modeMenu.addItem(object)
            onObjectRemoved: (index, object) => modeMenu.removeItem(object)
        }
    }

    Menu {
        id: modelMenu
        parent: mainOverlay
        popupType: Popup.Item

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Instantiator {
            model: root.agentModule.providers
            delegate: Menu {
                id: providerMenu
                required property var modelData
                title: modelData.name

                Instantiator {
                    model: providerMenu.modelData.models
                    delegate: MenuItem {
                        required property var modelData
                        text: modelData.name
                        onTriggered: root.agentModule.conversationModelSet(providerMenu.modelData.id, modelData.id)
                    }

                    onObjectAdded: (index, object) => providerMenu.addItem(object)
                    onObjectRemoved: (index, object) => providerMenu.removeItem(object)
                }
            }

            onObjectAdded: (index, object) => modelMenu.insertMenu(index, object)
            onObjectRemoved: (index, object) => modelMenu.removeMenu(object)
        }
    }
}
