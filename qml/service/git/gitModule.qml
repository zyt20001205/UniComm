import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts
import QtQml.Models

import "../../util"

import UniComm

Item {
    id: root
    required property GitModule gitModule
    readonly property bool hasRepo: global.serviceModule.git.hasRepo
    property bool hasRefs: root.gitModule.refs.rowCount() > 0
    anchors.fill: parent

    function saveState() { return splitView.saveState() }
    function restoreState(state) { return splitView.restoreState(state) }

    SortFilterProxyModel {
        id: refFilter
        model: root.gitModule.refs
        recursiveFiltering: true
        filters: FunctionFilter {
            column: 0
            component RoleData: QtObject {
                property string ref
            }

            function filter(data: RoleData): bool {
                return !searchField.query.length || data.ref.toLowerCase().includes(searchField.query)
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    Item {
        anchors.fill: parent
        visible: global.serviceModule.git.status !== 1 && (!root.hasRepo || !root.hasRefs)

        RowLayout {
            anchors.centerIn: parent

            Button {
                flat: true
                enabled: global.serviceModule.git.status !== 2
                text: !global.serviceModule.git.available ? qsTr("Git is unavailable.")
                    : !enabled ? qsTr("Unable to open Git repository.")
                    : !root.hasRepo ? qsTr("Click to create git repository.") : qsTr("Click to create first commit.")
                font.pixelSize: 16
                Layout.alignment: Qt.AlignVCenter

                onClicked: !root.hasRepo ? root.gitModule._init() : global.gitCommitModule.commitShow()
            }

            IconImage {
                source: !root.hasRepo ? "qrc:/icon/fileTypeGit.svg" : "qrc:/icon/gitCommit.svg"
                color: global.theme.general.fore
                Layout.alignment: Qt.AlignVCenter
            }
        }
    }

    SplitView {
        id: splitView
        anchors.fill: parent
        orientation: Qt.Horizontal
        visible: root.hasRepo && root.hasRefs
        handle: Item {
            implicitWidth: 5

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: global.theme.general.stroke
            }
        }

        RowLayout {
            SplitView.preferredWidth: 400; SplitView.fillHeight: true

            ColumnLayout {
                Layout.minimumWidth: 24; Layout.maximumWidth: 24
                Layout.alignment: Qt.AlignTop

                Button {
                    flat: true
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    icon.source: "qrc:/icon/addSquare.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                    Accessible.name: qsTr("Create Branch")

                    onClicked: {
                        const index = branchTreeView.selectedIndex
                        const ref = index ? refFilter.data(index, GitModule.RefRole) : ""
                        branchCreateDialog.openFor(ref || "HEAD", ref ? refFilter.data(index, Qt.DisplayRole) : "")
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
                    flat: true
                    enabled: branchTreeView.selectedType === GitRefType.Local
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    icon.source: "qrc:/icon/arrowSwap.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                    Accessible.name: qsTr("Switch Branch")

                    onClicked: root.gitModule.branchSwitch(refFilter.data(branchTreeView.selectedIndex, Qt.DisplayRole))

                    HoverHandler {
                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                        onPointChanged: {
                            mainTooltip.position = parent.mapToGlobal(point.position)
                            mainTooltip.text = parent.Accessible.name
                        }
                    }
                }

                Button {
                    flat: true
                    enabled: branchTreeView.selectedType === GitRefType.Local || branchTreeView.selectedType === GitRefType.Current
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    icon.source: "qrc:/icon/rename.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                    Accessible.name: qsTr("Rename Branch")

                    onClicked: {
                        branchRenameDialog.oldName = refFilter.data(branchTreeView.selectedIndex, Qt.DisplayRole)
                        branchRenameDialog.open()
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
                    id: deleteButton
                    flat: true
                    checkable: true
                    enabled: branchTreeView.selectedType === GitRefType.Local
                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                    icon.source: checked ? "qrc:/icon/checkmark.svg" : "qrc:/icon/delete.svg"
                    icon.width: 16; icon.height: 16
                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                    Accessible.name: checked ? qsTr("Confirm deletion") : qsTr("Delete Branch")

                    onToggled: { if (!checked) root.gitModule.branchDelete(refFilter.data(branchTreeView.selectedIndex, Qt.DisplayRole)) }

                    Timer {
                        interval: 1000
                        running: deleteButton.checked
                        onTriggered: deleteButton.checked = false
                    }

                    HoverHandler {
                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                        onPointChanged: {
                            mainTooltip.position = deleteButton.mapToGlobal(point.position)
                            mainTooltip.text = deleteButton.Accessible.name
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true; Layout.fillHeight: true

                LineEdit {
                    id: searchField
                    Layout.fillWidth: true
                    placeholderText: qsTr("Branch or tag")
                    clearable: true
                    readonly property string query: text.trim().toLowerCase()

                    onQueryChanged: {
                        refFilter.invalidate()
                        branchTreeView.selectionModel.clear()
                        branchTreeView.contentY = 0
                        Qt.callLater(() => branchTreeView.expandRecursively())
                    }
                }

                TreeView {
                    id: branchTreeView
                    Layout.fillWidth: true; Layout.fillHeight: true
                    clip: true
                    acceptedButtons: Qt.NoButton
                    selectionBehavior: TableView.SelectRows
                    selectionMode: TableView.SingleSelection
                    Keys.onEscapePressed: branchTreeView.selectionModel.clear()
                    // TreeView queries rowCount as soon as its model is set.
                    Component.onCompleted: branchTreeView.model = refFilter
                    reuseItems: false
                    selectionModel: ItemSelectionModel {
                        model: branchTreeView.model ?? null
                        onCurrentChanged: deleteButton.checked = false
                    }
                    readonly property var selectedIndex: currentRow >= 0 ? selectionModel.currentIndex : null
                    readonly property int selectedType: selectedIndex ? refFilter.data(selectedIndex, GitModule.TypeRole) : -1

                    ScrollBar.vertical: ScrollBar {
                        id: treeScrollBar
                        minimumSize: Math.min(1, 20 / Math.max(1, height))
                        palette {
                            mid: global.theme.general.stroke
                            dark: global.theme.general.strokePressed
                        }
                    }

                    delegate: ItemDelegate {
                        implicitWidth: branchTreeView.width; implicitHeight: 24
                        required property bool current
                        required property var model
                        required property bool isTreeNode
                        required property bool expanded
                        required property bool hasChildren
                        required property int depth
                        required property int row

                        leftPadding: 11; rightPadding: 6 + treeScrollBar.width
                        topPadding: 0; bottomPadding: 0
                        focusPolicy: Qt.NoFocus
                        highlighted: current

                        contentItem: RowLayout {
                            spacing: 0

                            Item {
                                Layout.preferredWidth: depth * 24; Layout.preferredHeight: 24
                            }

                            Item {
                                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                IconImage {
                                    anchors.centerIn: parent
                                    width: 16; height: 16
                                    source: expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                    color: global.theme.general.fore
                                    visible: isTreeNode && hasChildren
                                }

                                TapHandler {
                                    enabled: isTreeNode && hasChildren
                                    acceptedButtons: Qt.LeftButton
                                    gesturePolicy: TapHandler.DragWithinBounds

                                    onTapped: {
                                        branchTreeView.forceActiveFocus()
                                        branchTreeView.selectionModel.setCurrentIndex(branchTreeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
                                        branchTreeView.toggleExpanded(row)
                                    }
                                }
                            }

                            Item {
                                Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                IconImage {
                                    anchors.centerIn: parent
                                    width: 16; height: 16
                                    source: GitStyle.refIcon(model.type)
                                    color: GitStyle.refColor(model.type)
                                }
                            }

                            Label {
                                horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                text: model.display
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                                Layout.preferredHeight: 24
                            }

                            IconImage {
                                id: upstreamArrow
                                visible: root.gitModule.upstream.length > 0 && model.ref === root.gitModule.upstream
                                Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                source: "qrc:/icon/arrowDownLeft.svg"
                                color: global.theme.general.blueFore2
                            }

                            Label {
                                visible: upstreamArrow.visible
                                text: root.gitModule.behind
                                color: upstreamArrow.color
                            }

                            IconImage {
                                id: targetArrow
                                visible: root.gitModule.target.length > 0 && model.ref === root.gitModule.target
                                Layout.leftMargin: upstreamArrow.visible ? 4 : 0
                                Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                source: "qrc:/icon/arrowUpRight.svg"
                                color: global.theme.general.greenFore2
                            }

                            Label {
                                visible: targetArrow.visible
                                text: root.gitModule.ahead
                                color: targetArrow.color
                            }
                        }

                        HoverHandler {
                            onHoveredChanged: {
                                if (!hovered) {
                                    mainTooltip.text = ""
                                }
                            }
                            onPointChanged: {
                                mainTooltip.position = parent.mapToGlobal(point.position)
                                let text = model.ref || ""
                                if (upstreamArrow.visible) text += "\n" + qsTr("Upstream of %1").arg(root.gitModule.current)
                                if (targetArrow.visible) text += "\n" + qsTr("Push target of %1").arg(root.gitModule.current)
                                mainTooltip.text = text
                            }
                        }

                        onClicked: {
                            branchTreeView.forceActiveFocus()
                            branchTreeView.selectionModel.setCurrentIndex(branchTreeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
                        }
                        onDoubleClicked: {
                            if (!hasChildren) root.gitModule.logGet(model.ref)
                        }

                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            gesturePolicy: TapHandler.DragWithinBounds

                            onTapped: {
                                branchTreeView.forceActiveFocus()
                                branchTreeView.selectionModel.setCurrentIndex(branchTreeView.index(row, 0), ItemSelectionModel.ClearAndSelect)
                                if (!hasChildren && model.type !== GitRefType.Tag) {
                                    branchMenu.ref = model.ref
                                    branchMenu.name = model.display
                                    branchMenu.type = model.type
                                    const position = mainOverlay.mapFromGlobal(parent.mapToGlobal(point.position))
                                    branchMenu.popup(position.x, position.y)
                                }
                            }
                        }
                    }

                    TapHandler {
                        acceptedButtons: Qt.LeftButton
                        onTapped: {
                            if (branchTreeView.cellAtPosition(branchTreeView.contentItem.mapFromItem(branchTreeView, point.position)).y < 0) {
                                branchTreeView.forceActiveFocus()
                                branchTreeView.selectionModel.clear()
                            }
                        }
                    }
                }
            }
        }

        ColumnLayout {
            SplitView.fillWidth: true; SplitView.fillHeight: true

            LineEdit {
                id: logSearchField
                Layout.fillWidth: true
                placeholderText: qsTr("Text or hash")
                clearable: true
                readonly property string query: text.trim().toLowerCase()

                onQueryChanged: {
                    tableView.selectionModel.clear()
                    root.gitModule.log.filterSet(query)
                    tableView.contentX = 0
                    tableView.contentY = 0
                }
            }

            TableView {
                id: tableView
                alternatingRows: false
                clip: true
                editTriggers: TableView.NoEditTriggers
                model: root.gitModule.log
                selectionModel: ItemSelectionModel { model: tableView.model }
                selectionBehavior: TableView.SelectRows
                selectionMode: TableView.SingleSelection
                pointerNavigationEnabled: false
                Keys.onEscapePressed: selectionModel.clear()
                contentWidth: Math.max(width, 24 * model.laneCount + textWidth)
                Layout.fillWidth: true; Layout.fillHeight: true
                property GitLogCell hoveredGraphCell: null
                readonly property int hoveredSegment: hoveredGraphCell ? hoveredGraphCell.pointerSegment : -1
                readonly property var graphHighlight: hoveredSegment >= 0 && hoveredGraphCell.elements
                                                      ? model.segmentHighlightGet(hoveredSegment) : ({})
                readonly property int authorWidth: Math.min(160, Math.floor(width * 0.20))
                readonly property int dateWidth: Math.min(140, Math.floor(width * 0.18))
                readonly property int textWidth: Math.min(160, Math.ceil(width / 2)) + authorWidth + dateWidth + logScrollBar.width
                readonly property string selectedHash: currentRow >= 0 ? model.data(model.index(currentRow, 0), GitLogModel.HashRole) : ""
                onContentWidthChanged: Qt.callLater(tableView.forceLayout)
                onSelectedHashChanged: root.gitModule.showGet(selectedHash)

                ScrollBar.vertical: ScrollBar {
                    id: logScrollBar
                    minimumSize: Math.min(1, 20 / Math.max(1, height))
                    palette {
                        mid: global.theme.general.stroke
                        dark: global.theme.general.strokePressed
                    }
                }

                ScrollBar.horizontal: ScrollBar {
                    id: logHorizontalBar
                    policy: tableView.contentWidth > tableView.width ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                    palette {
                        mid: global.theme.general.stroke
                        dark: global.theme.general.strokePressed
                    }
                }
                bottomMargin: logHorizontalBar.visible ? logHorizontalBar.height : 0
                columnWidthProvider: () => contentWidth

                delegate: Item {
                    id: cell
                    implicitHeight: 24
                    required property var model
                    required property int row

                    Rectangle {
                        anchors.fill: parent
                        color: global.theme.general.back
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        color: global.theme.general.backHover
                        opacity: rowHover.hovered ? 1 : 0
                        Behavior on opacity {
                            NumberAnimation {
                                duration: AnimationDuration.Fade
                            }
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: 6
                        color: tableView.currentRow === row ? global.theme.general.backSelected : "transparent"
                    }

                    GitLogCell {
                        id: graphCell
                        width: (elements?.lanes ?? 0) * height
                        height: parent.height
                        row: cell.row
                        elements: cell.model.elements
                        highlight: tableView.graphHighlight
                        defaultColor: global.theme.general.fore
                        dark: global.theme.mode === 1
                        onHoveredChanged: {
                            if (hovered) tableView.hoveredGraphCell = graphCell
                            else if (tableView.hoveredGraphCell === graphCell) tableView.hoveredGraphCell = null
                        }
                    }

                    RowLayout {
                        anchors.left: graphCell.right
                        height: parent.height
                        width: Math.max(tableView.width - graphCell.width, tableView.textWidth) - logScrollBar.width
                        spacing: 0

                        Label {
                            Layout.fillWidth: true; Layout.minimumWidth: 0; Layout.preferredWidth: 0
                            leftPadding: 6
                            text: cell.model.display
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.preferredWidth: tableView.authorWidth
                            leftPadding: 6
                            text: cell.model.author
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.preferredWidth: tableView.dateWidth
                            leftPadding: 6
                            text: cell.model.date
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                    }

                    HoverHandler { id: rowHover }

                    TapHandler {
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        gesturePolicy: TapHandler.DragWithinBounds

                        onTapped: (eventPoint, button) => {
                            tableView.forceActiveFocus()
                            if (button === Qt.LeftButton && eventPoint.position.x < graphCell.width) {
                                const hit = graphCell.elementAt(eventPoint.position)
                                if (hit && hit.targetRow !== undefined) {
                                    tableView.selectionModel.setCurrentIndex(tableView.index(hit.targetRow, 0), ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
                                    tableView.positionViewAtRow(hit.targetRow, TableView.AlignVCenter)
                                    return
                                }
                                const hash = tableView.selectedHash
                                if (hit && tableView.model.segmentToggle(hit.segment)) {
                                    if (!hash.length) return
                                    const matches = tableView.model.match(tableView.model.index(0, 0), GitLogModel.HashRole, hash, 1, Qt.MatchExactly)
                                    if (matches.length) tableView.selectionModel.setCurrentIndex(matches[0], ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
                                    else root.gitModule.showGet("")
                                    return
                                }
                            }
                            tableView.selectionModel.setCurrentIndex(tableView.index(row, 0), ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
                            if (button !== Qt.RightButton) return
                            logMenu.hash = model.hash
                            const position = mainOverlay.mapFromGlobal(parent.mapToGlobal(point.position))
                            logMenu.popup(position.x, position.y)
                        }
                    }
                }

                TapHandler {
                    acceptedButtons: Qt.LeftButton

                    onTapped: {
                        if (tableView.cellAtPosition(tableView.contentItem.mapFromItem(tableView, point.position)).y < 0)
                            tableView.selectionModel.clear()
                    }
                }
            }
        }

        ColumnLayout {
            SplitView.preferredWidth: 400

            GitFileView {
                Layout.fillWidth: true; Layout.fillHeight: true
                fileModel: root.gitModule.show
                revision: tableView.selectedHash
            }

            ColumnLayout {
                implicitHeight: subjectLabel.implicitHeight + dateLabel.implicitHeight + authorLabel.implicitHeight + spacing * 2

                Label {
                    id: subjectLabel
                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    font.bold: true
                    Layout.fillWidth: true
                }

                Label {
                    id: dateLabel
                    horizontalAlignment: Text.AlignRight; verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Label {
                    id: authorLabel
                    horizontalAlignment: Text.AlignRight; verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }
    }

    Connections {
        target: root.gitModule

        function onRefsChanged() {
            root.hasRefs = root.gitModule.refs.rowCount() > 0
            branchTreeView.selectionModel.clear()
            branchTreeView.expandRecursively()
            if (!root.gitModule.current.length) return
            const matches = refFilter.match(refFilter.index(0, 0), GitModule.RefRole, "refs/heads/" + root.gitModule.current,
                                            1, Qt.MatchExactly | Qt.MatchRecursive)
            if (matches.length) {
                const row = branchTreeView.rowAtIndex(matches[0])
                branchTreeView.selectionModel.setCurrentIndex(matches[0], ItemSelectionModel.ClearAndSelect)
                if (row >= 0) branchTreeView.positionViewAtRow(row, TableView.Contain)
            }
        }
        function onLogChanged() {
            tableView.contentX = 0
            tableView.contentY = 0
            tableView.forceLayout()
            tableView.selectionModel.setCurrentIndex(tableView.model.index(0, 0), ItemSelectionModel.ClearAndSelect | ItemSelectionModel.Rows)
        }
        function onSetCommitDetails(subject, date, author) {
            subjectLabel.text = subject
            dateLabel.text = date
            authorLabel.text = author
        }
        function onShowContinueDialog() { continueDialog.open() }
        function onShowErrorDialog(title, text) {
            errorDialog.title = title
            errorDialog.text = text
            errorDialog.open()
        }
    }

    Dialog {
        id: continueDialog
        parent: mainScreen
        popupType: Popup.Item
        anchors.centerIn: parent
        width: 600
        modal: true
        title: {
            switch (root.gitModule.gitStatus) {
                case GitOperationState.Merge: return qsTr("Finish Merge")
                case GitOperationState.Rebase: return qsTr("Finish Rebase")
                case GitOperationState.CherryPick: return qsTr("Finish Cherry-pick")
                case GitOperationState.Revert: return qsTr("Finish Revert")
                default: return ""
            }
        }
        standardButtons: Dialog.Ok

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            continueCheckBox.checked = root.gitModule.gitStatus !== GitOperationState.Merge
            continueCheckBox.enabled = root.gitModule.gitStatus === GitOperationState.Merge
            continueTextField.text = ""
            continueTextField.forceActiveFocus()
        }

        onAccepted: root.gitModule.operationContinue(continueCheckBox.checked ? "" : continueTextField.text)

        ColumnLayout {
            width: parent.width

            CheckBox {
                id: continueCheckBox
                text: qsTr("Used auto-generated message")
            }

            TextField {
                id: continueTextField
                visible: !continueCheckBox.checked
                placeholderText: qsTr("Enter commit message:")
                Layout.fillWidth: true

                onAccepted: continueDialog.accept()
                Keys.onEscapePressed: continueDialog.reject()
            }
        }
    }

    Dialog {
        id: errorDialog
        parent: mainScreen
        popupType: Popup.Item
        anchors.centerIn: parent
        width: 600
        modal: true
        standardButtons: Dialog.Ok
        property string text

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        Label {
            width: parent.width
            text: errorDialog.text
            wrapMode: Text.WrapAnywhere
        }
    }

    Dialog {
        id: branchCreateDialog
        parent: mainScreen
        popupType: Popup.Item
        anchors.centerIn: parent
        width: 600
        modal: true
        title: qsTr("Create branch from %1").arg(displayName || startPoint)
        standardButtons: Dialog.Ok | Dialog.Cancel
        property string startPoint
        property string displayName

        function openFor(ref, displayName) {
            startPoint = ref
            branchCreateDialog.displayName = displayName
            open()
        }

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            branchCreateTextField.text = branchCreateDialog.displayName
            branchCreateTextField.forceActiveFocus()
            branchCreateTextField.selectAll()
            branchSwitchCheckBox.checked = true
        }

        onAccepted: root.gitModule.branchCreate(startPoint, branchCreateTextField.text, branchSwitchCheckBox.checked)

        ColumnLayout {
            width: parent.width

            TextField {
                id: branchCreateTextField
                placeholderText: qsTr("Enter branch name:")
                Layout.fillWidth: true

                onAccepted: branchCreateDialog.accept()
                Keys.onEscapePressed: branchCreateDialog.reject()
            }

            RowLayout {
                Layout.preferredHeight: 32

                CheckBox {
                    id: branchSwitchCheckBox
                    text: qsTr("Switch")
                }
            }
        }
    }

    Dialog {
        id: branchRenameDialog
        parent: mainScreen
        popupType: Popup.Item
        anchors.centerIn: parent
        width: 600
        modal: true
        title: qsTr("Rename branch %1").arg(oldName)
        standardButtons: Dialog.Ok | Dialog.Cancel
        property string oldName

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1
        onAboutToShow: {
            branchRenameTextField.text = oldName
            branchRenameTextField.forceActiveFocus()
            branchRenameTextField.selectAll()
        }

        onAccepted: root.gitModule.branchRename(oldName, branchRenameTextField.text)

        TextField {
            id: branchRenameTextField
            placeholderText: qsTr("Enter branch name:")
            width: parent.width

            onAccepted: branchRenameDialog.accept()
            Keys.onEscapePressed: branchRenameDialog.reject()
        }
    }

    Menu {
        id: branchMenu
        parent: mainOverlay
        popupType: Popup.Item
        width: 400
        property string ref
        property string name
        property int type
        readonly property string current: root.gitModule.current || "HEAD"
        readonly property bool isUpstream: ref.length > 0 && ref === root.gitModule.upstream

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: branchMenu.isUpstream
                ? qsTr("Unset upstream of %1").arg(branchMenu.current)
                : qsTr("Set upstream of %1 to %2").arg(branchMenu.current).arg(branchMenu.name)
            enabled: root.gitModule.gitStatus === GitOperationState.Idle && (branchMenu.isUpstream || branchMenu.type === GitRefType.Remote)

            onTriggered: branchMenu.isUpstream ? root.gitModule.upstreamUnset() : root.gitModule.upstreamSet(branchMenu.ref)
        }

        MenuItem {
            text: qsTr("Merge %1 into %2").arg(branchMenu.name).arg(branchMenu.current)
            enabled: root.gitModule.gitStatus === GitOperationState.Idle

            onTriggered: root.gitModule.merge(branchMenu.ref)
        }

        MenuItem {
            text: qsTr("Rebase %1 onto %2").arg(branchMenu.current).arg(branchMenu.name)
            enabled: root.gitModule.gitStatus === GitOperationState.Idle

            onTriggered: root.gitModule.rebase(branchMenu.ref)
        }
    }

    Menu {
        id: logMenu
        parent: mainOverlay
        popupType: Popup.Item
        width: 300
        property string hash

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: qsTr("Cherry-pick")
            enabled: root.gitModule.gitStatus === GitOperationState.Idle

            onTriggered: root.gitModule.cherryPick(logMenu.hash)
        }

        MenuItem {
            text: qsTr("Revert Commit")
            enabled: root.gitModule.gitStatus === GitOperationState.Idle

            onTriggered: root.gitModule.revert(logMenu.hash)
        }

        MenuSeparator {
        }

        Menu {
            title: qsTr("Reset Current Branch to Here")

            MenuItem {
                text: qsTr("Mixed")

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Leave your working directory unchanged.")
                    }
                }

                onTriggered: root.gitModule.reset(logMenu.hash, GitResetMode.Mixed)
            }

            MenuItem {
                text: qsTr("Soft")

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Leave your working tree files and the index unchanged.")
                    }
                }

                onTriggered: root.gitModule.reset(logMenu.hash, GitResetMode.Soft)
            }

            MenuItem {
                text: qsTr("Hard")

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Overwrite all files and directories with the version from commit, and may overwrite untracked files.")
                    }
                }

                onTriggered: root.gitModule.reset(logMenu.hash, GitResetMode.Hard)
            }

            MenuItem {
                text: qsTr("Merge")

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Reset the index and update the files in the working tree that are different between commit and HEAD, but keep those which are different between the index and working tree.")
                    }
                }

                onTriggered: root.gitModule.reset(logMenu.hash, GitResetMode.Merge)
            }

            MenuItem {
                text: qsTr("Keep")

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Resets index entries and updates files in the working tree that are different between commit and HEAD.")
                    }
                }

                onTriggered: root.gitModule.reset(logMenu.hash, GitResetMode.Keep)
            }
        }
    }
}
