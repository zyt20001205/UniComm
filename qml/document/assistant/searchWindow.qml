pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    id: root
    required property SearchWindow searchWindow

    function search(): void {
        searchTimer.stop()
        searchWindow.search()
    }

    Timer {
        id: searchTimer
        interval: 150
        onTriggered: root.searchWindow.search()
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Item {
                Layout.fillWidth: true; Layout.preferredHeight: 32

                TextField {
                    id: searchTextField
                    anchors.fill: parent
                    rightPadding: 120
                    focus: true
                    placeholderText: qsTr("Search")
                    onTextChanged: {
                        root.searchWindow.pattern = text
                        if (text.length) searchTimer.restart()
                        else searchTimer.stop()
                    }
                    onAccepted: root.searchWindow.searchNavigate(listView.currentIndex)
                    Keys.onUpPressed: listView.decrementCurrentIndex()
                    Keys.onDownPressed: listView.incrementCurrentIndex()
                    Keys.onEscapePressed: root.searchWindow.hide()
                }

                RowLayout {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 0

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        flat: true
                        focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/dismiss.svg"
                        icon.width: 12; icon.height: 12

                        onClicked: searchTextField.clear()
                    }

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/matchCase.svg"
                        icon.width: 16; icon.height: 16
                        Accessible.name: checked ? qsTr("Disable Match Case") : qsTr("Enable Match Case")
                        checked: root.searchWindow.matchCase
                        onClicked: {
                            root.searchWindow.matchCase = checked
                            root.search()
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
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/wholeWord.svg"
                        icon.width: 16; icon.height: 16
                        Accessible.name: checked ? qsTr("Disable Whole Word") : qsTr("Enable Whole Word")
                        checked: root.searchWindow.wholeWord
                        onClicked: {
                            root.searchWindow.wholeWord = checked
                            root.search()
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
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/wordStart.svg"
                        icon.width: 16; icon.height: 16
                        Accessible.name: checked ? qsTr("Disable Word Start") : qsTr("Enable Word Start")
                        checked: root.searchWindow.wordStart
                        onClicked: {
                            root.searchWindow.wordStart = checked
                            root.search()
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
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/regExp.svg"
                        icon.width: 16; icon.height: 16
                        Accessible.name: checked ? qsTr("Disable Regular Expression") : qsTr("Enable Regular Expression")
                        checked: root.searchWindow.regExp
                        onClicked: {
                            root.searchWindow.regExp = checked
                            root.search()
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

            Label {
                Layout.minimumWidth: 48
                horizontalAlignment: Text.AlignRight
                text: listView.count ? (listView.currentIndex + 1) + "/" + listView.count : "0/0"
            }
        }

        ListView {
            id: listView
            Layout.fillWidth: true; Layout.fillHeight: true
            clip: true
            flickableDirection: Flickable.VerticalFlick
            model: root.searchWindow.model
            readonly property url previewUrl: currentIndex >= 0 && currentIndex < model.length ? model[currentIndex].documentUrl : ""
            onPreviewUrlChanged: root.searchWindow.searchPreview(previewUrl)
            onModelChanged: {
                currentIndex = count ? 0 : -1
                positionViewAtBeginning()
            }

            Label {
                anchors.centerIn: parent
                visible: !listView.count
                text: qsTr("Nothing Found")
            }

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
                width: listView.width; height: 28
                leftPadding: 11; rightPadding: 6 + verticalScrollBar.width
                topPadding: 0; bottomPadding: 0
                focusPolicy: Qt.NoFocus
                hoverEnabled: true
                highlighted: ListView.isCurrentItem

                contentItem: RowLayout {
                    spacing: 10

                    Label {
                        Layout.preferredWidth: row.availableWidth * 0.3
                        text: row.modelData.relativePath
                        textFormat: Text.PlainText
                        elide: Text.ElideLeft
                    }

                    Label {
                        Layout.minimumWidth: 40
                        horizontalAlignment: Text.AlignRight
                        text: row.modelData.line + 1
                        color: global.theme.general.foreDisabled
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        clip: true
                        text: row.modelData.text
                        textFormat: Text.RichText
                        wrapMode: Text.NoWrap
                    }
                }

                onClicked: listView.currentIndex = index
                onDoubleClicked: root.searchWindow.searchNavigate(index)
            }
        }
    }
}
