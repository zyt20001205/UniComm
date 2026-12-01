pragma ComponentBehavior: Bound

import QtGraphs
// GraphsView loads this module internally. Declare it for windeployqt.
import QtGraphs2D.impl as Graphs2DImpl
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property AgentModule agentModule
    readonly property EvalModel evalModel: agentModule.eval
    anchors.fill: parent

    readonly property var summary: evalModel.summary
    readonly property real selectedDuration: !turnHistory.currentNode.valid ? summary.durationTotal : (evalModel.data(turnHistory.currentNode, EvalModel.DurationValueRole) ?? 0)
    readonly property real selectedToolDuration: !turnHistory.currentNode.valid ? summary.toolDuration : (evalModel.data(turnHistory.currentNode, EvalModel.ToolDurationValueRole) ?? 0)

    function statusColor(status: int): color {
        switch (status) {
            case 2:
                return global.theme.general.successBack3
            case 3:
                return global.theme.general.warningBack3
            case 4:
                return global.theme.general.dangerBack3
            default:
                return global.theme.general.brandBack
        }
    }

    function ttftUpdate(): void {
        ttftSeries.clear()
        for (let index = 0; index < summary.ttftValues.length; ++index) {
            ttftSeries.append(index + 1, summary.ttftValues[index])
        }
    }

    Component.onCompleted: ttftUpdate()

    GraphsTheme {
        id: graphsTheme
        theme: GraphsTheme.Theme.QtGreen
        backgroundVisible: false
        plotAreaBackgroundVisible: false
        gridVisible: false
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ScrollView {
        id: scrollView
        anchors.fill: parent
        contentWidth: availableWidth
        rightPadding: effectiveScrollBarWidth
        bottomPadding: effectiveScrollBarHeight

        ScrollBar.vertical: ScrollBar {
            minimumSize: Math.min(1, 20 / Math.max(1, height))
            x: scrollView.mirrored ? 0 : scrollView.width - width
            y: scrollView.topPadding
            height: scrollView.availableHeight
            active: scrollView.ScrollBar.horizontal.active
            policy: ScrollBar.AsNeeded
            palette {
                mid: global.theme.general.stroke
                dark: global.theme.general.strokePressed
            }
        }

        ScrollBar.horizontal: ScrollBar {
            minimumSize: Math.min(1, 20 / Math.max(1, width))
            x: scrollView.leftPadding
            y: scrollView.height - height
            width: scrollView.availableWidth
            active: scrollView.ScrollBar.vertical.active
            policy: ScrollBar.AsNeeded
            palette {
                mid: global.theme.general.stroke
                dark: global.theme.general.strokePressed
            }
        }

        ColumnLayout {
            width: scrollView.availableWidth
            spacing: 16

            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.topMargin: 18; Layout.rightMargin: 20

                Label {
                    text: qsTr("Evaluation")
                    font.pixelSize: 22
                    font.weight: Font.DemiBold
                }

                Label {
                    text: summary.runCount === 0
                        ? qsTr("Current conversation · No completed turns")
                        : qsTr("Current conversation · %1 / %2 · %3 turns")
                            .arg(summary.provider)
                            .arg(summary.model)
                            .arg(summary.runCount)
                    color: global.theme.general.foreDisabled
                }
            }

            GridLayout {
                columns: 4
                columnSpacing: 10; rowSpacing: 10
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20

                StatCard {
                    title: qsTr("Runs")
                    value: summary.runCount.toString()
                    detail: qsTr("%1 completed · %2 aborted · %3 errors")
                        .arg(summary.completedCount)
                        .arg(summary.abortedCount)
                        .arg(summary.errorCount)
                    Layout.fillWidth: true
                }

                StatCard {
                    title: qsTr("Latency")
                    value: summary.durationAverage
                    detail: qsTr("TTFT %1 · Max %2")
                        .arg(summary.ttftAverage)
                        .arg(summary.durationMaximum)
                    Layout.fillWidth: true
                }

                StatCard {
                    title: qsTr("Tokens")
                    value: summary.totalTokens
                    detail: qsTr("%1 prompt · %2 output")
                        .arg(summary.promptTokens)
                        .arg(summary.completionTokens)
                    Layout.fillWidth: true
                }

                StatCard {
                    title: qsTr("Activity")
                    value: qsTr("%1 tools").arg(summary.toolCalls)
                    detail: qsTr("%1 model calls · %2 tool time")
                        .arg(summary.modelCalls)
                        .arg(summary.toolDurationText)
                    Layout.fillWidth: true
                }
            }

            GridLayout {
                columns: 2
                columnSpacing: 10; rowSpacing: 10
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20

                Panel {
                    title: qsTr("Time breakdown")
                    detail: !turnHistory.currentNode.valid ? qsTr("All turns") : evalModel.data(turnHistory.currentNode, Qt.DisplayRole)
                    Layout.preferredWidth: 300; Layout.preferredHeight: 280

                    Item {
                        anchors.fill: parent

                        GraphsView {
                            id: timeGraph
                            anchors.fill: parent
                            marginLeft: 0; marginTop: 0; marginRight: 0; marginBottom: 32
                            theme: graphsTheme

                            PieSeries {
                                pieSize: 0.9
                                holeSize: 0.72

                                PieSlice {
                                    id: toolSlice
                                    value: root.selectedToolDuration
                                    color: graphsTheme.seriesColors[0]
                                }

                                PieSlice {
                                    id: nonToolSlice
                                    value: Math.max(0, root.selectedDuration - root.selectedToolDuration)
                                    color: graphsTheme.seriesColors[1]
                                }
                            }
                        }

                        Label {
                            x: timeGraph.plotArea.x + (timeGraph.plotArea.width - width) / 2
                            y: timeGraph.plotArea.y + (timeGraph.plotArea.height - height) / 2
                            text: !turnHistory.currentNode.valid ? summary.durationTotalText : evalModel.data(evalModel.sibling(turnHistory.currentNode.row, 1, turnHistory.currentNode), Qt.DisplayRole)
                            font.pixelSize: 20
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            spacing: 16

                            LegendItem {
                                markerColor: graphsTheme.seriesColors[0]
                                text: qsTr("Tool %1%").arg((toolSlice.percentage * 100).toFixed(0))
                            }

                            LegendItem {
                                markerColor: graphsTheme.seriesColors[1]
                                text: qsTr("Non-tool %1%").arg((nonToolSlice.percentage * 100).toFixed(0))
                            }
                        }
                    }
                }

                Panel {
                    title: qsTr("Latency trend")
                    detail: qsTr("TTFT")
                    Layout.fillWidth: true; Layout.preferredHeight: 280

                    Item {
                        anchors.fill: parent

                        GraphsView {
                            anchors.fill: parent
                            axisX: ValueAxis {
                                min: summary.runCount === 1 ? 0 : 1
                                max: Math.max(2, summary.runCount)
                                tickInterval: 1
                                labelDecimals: 0
                            }
                            axisY: ValueAxis {
                                min: 0
                                max: Math.max(1, summary.ttftMaximumValue)
                            }
                            marginLeft: 0; marginTop: 0; marginRight: 0; marginBottom: 32
                            theme: graphsTheme

                            LineSeries {
                                id: ttftSeries
                                color: graphsTheme.seriesColors[0]
                                width: 2
                            }
                        }

                        RowLayout {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            spacing: 14

                            LegendItem {
                                markerColor: graphsTheme.seriesColors[0]
                                text: qsTr("TTFT")
                            }
                        }
                    }
                }
            }

            Panel {
                title: qsTr("Token trend")
                detail: qsTr("Prompt miss · Completion · Cache hit")
                Layout.fillWidth: true; Layout.preferredHeight: 250
                Layout.leftMargin: 20; Layout.rightMargin: 20

                Item {
                    anchors.fill: parent

                    GraphsView {
                        anchors.fill: parent
                        axisX: BarCategoryAxis {
                            categories: summary.turnCategories
                        }
                        axisY: ValueAxis {
                            min: 0
                            max: Math.max(1, summary.tokenMaximum)
                        }
                        marginLeft: 0; marginTop: 0; marginRight: 0; marginBottom: 32
                        theme: graphsTheme

                        BarSeries {
                            barsType: BarSeries.BarsType.Stacked

                            BarSet {
                                label: qsTr("Prompt miss")
                                values: summary.promptMissValues
                            }

                            BarSet {
                                label: qsTr("Completion")
                                values: summary.completionValues
                            }

                            BarSet {
                                label: qsTr("Cache hit")
                                values: summary.cacheValues
                            }
                        }
                    }

                    RowLayout {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        spacing: 14

                        LegendItem {
                            markerColor: graphsTheme.seriesColors[0]
                            text: qsTr("Prompt miss")
                        }

                        LegendItem {
                            markerColor: graphsTheme.seriesColors[1]
                            text: qsTr("Completion")
                        }

                        LegendItem {
                            markerColor: graphsTheme.seriesColors[2]
                            text: qsTr("Cache hit")
                        }
                    }
                }
            }

            Panel {
                title: qsTr("Execution trace")
                detail: qsTr("Turns and messages")
                Layout.fillWidth: true
                Layout.preferredHeight: 300
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.bottomMargin: 20

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    Rectangle {
                        color: global.theme.general.back
                        Layout.fillWidth: true; Layout.preferredHeight: 24

                        RowLayout {
                            anchors.fill: parent
                            spacing: 0

                            HeaderLabel {
                                text: qsTr("Trace")
                                Layout.preferredWidth: turnHistory.width * 0.4
                            }

                            HeaderLabel {
                                text: qsTr("Duration")
                                Layout.preferredWidth: turnHistory.width * 0.2
                            }

                            HeaderLabel {
                                text: qsTr("TTFT")
                                Layout.preferredWidth: turnHistory.width * 0.2
                            }

                            HeaderLabel {
                                text: qsTr("Tokens")
                                Layout.preferredWidth: turnHistory.width * 0.2
                            }
                        }
                    }

                    TreeView {
                        id: turnHistory
                        clip: true
                        model: evalModel
                        Layout.fillWidth: true; Layout.fillHeight: true
                        acceptedButtons: Qt.NoButton
                        selectionBehavior: TableView.SelectRows
                        selectionMode: TableView.SingleSelection
                        selectionModel: ItemSelectionModel {
                            model: root.evalModel
                        }
                        Keys.onEscapePressed: selectionModel.clear()
                        readonly property var currentNode: selectionModel.currentIndex.column > 0
                            ? model.sibling(selectionModel.currentIndex.row, 0, selectionModel.currentIndex) : selectionModel.currentIndex
                        property int hoveredRow: -1

                        columnWidthProvider: column => width * (column === 0 ? 0.4 : 0.2)
                        ScrollBar.vertical: ScrollBar {
                            id: traceBar
                            minimumSize: Math.min(1, 20 / Math.max(1, height))
                            palette.mid: global.theme.general.stroke
                            palette.dark: global.theme.general.strokePressed
                        }

                        delegate: ItemDelegate {
                            id: cell
                            required property int row
                            required property int column
                            required property int depth
                            required property bool expanded
                            required property bool hasChildren
                            required property var model
                            implicitHeight: 24
                            implicitWidth: turnHistory.width * (column === 0 ? 0.4 : 0.2)
                            leftPadding: column === 0 ? 11 + depth * 24 : 6
                            rightPadding: column === 3 ? 6 + traceBar.width : 0
                            topPadding: 0; bottomPadding: 0
                            focusPolicy: Qt.NoFocus
                            hoverEnabled: true
                            onHoveredChanged: {
                                if (hovered) turnHistory.hoveredRow = row
                                else if (turnHistory.hoveredRow === row) turnHistory.hoveredRow = -1
                            }
                            onClicked: {
                                turnHistory.forceActiveFocus()
                                if (turnHistory.currentRow === row) turnHistory.selectionModel.clear()
                                else turnHistory.selectionModel.setCurrentIndex(turnHistory.index(row, 0), ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
                            }
                            background: Rectangle {
                                color: cell.row === turnHistory.currentRow ? global.theme.general.backSelected
                                    : cell.row === turnHistory.hoveredRow ? global.theme.general.backHover : "transparent"
                                Rectangle {
                                    visible: cell.column === 0 && cell.row === turnHistory.currentRow
                                    x: 4; width: 3; height: 14; radius: 1.5
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: global.theme.general.brandBack
                                }
                            }
                            contentItem: RowLayout {
                                spacing: 2
                                Rectangle {
                                    visible: cell.column === 0 && cell.model.messageRole === "turn"
                                    Layout.preferredWidth: 3; Layout.preferredHeight: 14
                                    radius: 1.5
                                    color: root.statusColor(cell.model.status ?? 0)
                                }
                                Item {
                                    visible: cell.column === 0
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                    IconImage {
                                        anchors.centerIn: parent
                                        width: 16; height: 16
                                        source: cell.hasChildren ? (cell.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg") : (cell.model.decoration ?? "")
                                        color: global.theme.general.fore
                                    }
                                    TapHandler {
                                        enabled: cell.hasChildren
                                        onTapped: {
                                            turnHistory.forceActiveFocus()
                                            turnHistory.selectionModel.setCurrentIndex(turnHistory.index(cell.row, 0), ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
                                            turnHistory.toggleExpanded(cell.row)
                                        }
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: cell.model.display ?? ""
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: root.evalModel
        property string nodeId
        property string conversationId

        function onModelAboutToBeReset() {
            nodeId = root.evalModel.data(turnHistory.currentNode, EvalModel.NodeIdRole) ?? ""
            conversationId = root.summary.conversationId ?? ""
        }

        function onChangeSummary() {
            root.ttftUpdate()
            if (nodeId && conversationId === root.summary.conversationId) {
                const matches = root.evalModel.match(root.evalModel.index(0, 0), EvalModel.NodeIdRole, nodeId, 1, Qt.MatchExactly | Qt.MatchRecursive)
                if (matches.length) turnHistory.selectionModel.setCurrentIndex(matches[0], ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
            }
            nodeId = ""
        }
    }

    component StatCard: Rectangle {
        id: statCard
        required property string title
        required property string value
        required property string detail
        implicitHeight: 92
        color: global.theme.general.back
        border.color: global.theme.general.stroke
        radius: 6

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 2

            Label {
                text: statCard.title
                color: global.theme.general.foreDisabled
            }

            Label {
                text: statCard.value
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            Label {
                text: statCard.detail
                color: global.theme.general.foreDisabled
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    component Panel: Rectangle {
        id: panel
        default property alias content: body.data
        required property string title
        required property string detail
        color: global.theme.general.back
        border.color: global.theme.general.stroke
        radius: 6

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: panel.title
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Label {
                    text: panel.detail
                    color: global.theme.general.foreDisabled
                }
            }

            Item {
                id: body
                Layout.fillWidth: true; Layout.fillHeight: true
            }
        }
    }

    component LegendItem: RowLayout {
        id: legendItem
        required property color markerColor
        required property string text
        spacing: 5

        Rectangle {
            radius: 2
            color: legendItem.markerColor
            Layout.preferredWidth: 8; Layout.preferredHeight: 8
        }

        Label {
            text: legendItem.text
            color: global.theme.general.foreDisabled
        }
    }

    component HeaderLabel: Label {
        color: global.theme.general.foreDisabled
        leftPadding: 6
        verticalAlignment: Text.AlignVCenter
        Layout.fillHeight: true
    }
}
