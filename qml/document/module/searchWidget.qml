import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Item {
    id: rootItem
    required property ScintillaWidget scintillaWidget

    function search(): void {
        replaceBar.visible = false
        searchTextField.text = scintillaWidget.textGetSelected()
        searchTextField.forceActiveFocus()
        searchTextField.selectAll()
    }

    function replace(): void {
        replaceBar.visible = true
        searchTextField.text = scintillaWidget.textGetSelected()
        if (searchTextField.length) replaceTextField.forceActiveFocus()
        else searchTextField.forceActiveFocus()
    }

    function clear(): void {
        searchTextField.clear()
    }

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 4

        RowLayout {
            Item {
                Layout.preferredWidth: 600; Layout.preferredHeight: 32

                TextField {
                    id: searchTextField
                    anchors.fill: parent
                    rightPadding: 120
                    KeyNavigation.tab: replaceBar.visible ? replaceTextField : matchCaseButton

                    onTextChanged: rootItem.scintillaWidget.pattern = text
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
                        id: matchCaseButton
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        icon.source: "qrc:/icon/matchCase.svg"
                        icon.width: 16; icon.height: 16

                        checked: rootItem.scintillaWidget.matchCase
                        onClicked: rootItem.scintillaWidget.matchCase = checked

                        HoverHandler {
                            onHoveredChanged: {
                                if (!hovered) {
                                    mainTooltip.text = ""
                                }
                            }
                            onPointChanged: {
                                mainTooltip.position = parent.mapToGlobal(point.position)
                                mainTooltip.text = parent.checked ? qsTr("Disable Match Case") : qsTr("Enable Match Case")
                            }
                        }
                    }

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        icon.source: "qrc:/icon/wholeWord.svg"
                        icon.width: 16; icon.height: 16

                        checked: rootItem.scintillaWidget.wholeWord
                        onClicked: rootItem.scintillaWidget.wholeWord = checked

                        HoverHandler {
                            onHoveredChanged: {
                                if (!hovered) {
                                    mainTooltip.text = ""
                                }
                            }
                            onPointChanged: {
                                mainTooltip.position = parent.mapToGlobal(point.position)
                                mainTooltip.text = parent.checked ? qsTr("Disable Whole Word") : qsTr("Enable Whole Word")
                            }
                        }
                    }

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        icon.source: "qrc:/icon/wordStart.svg"
                        icon.width: 16; icon.height: 16

                        checked: rootItem.scintillaWidget.wordStart
                        onClicked: rootItem.scintillaWidget.wordStart = checked

                        HoverHandler {
                            onHoveredChanged: {
                                if (!hovered) {
                                    mainTooltip.text = ""
                                }
                            }
                            onPointChanged: {
                                mainTooltip.position = parent.mapToGlobal(point.position)
                                mainTooltip.text = parent.checked ? qsTr("Disable Word Start") : qsTr("Enable Word Start")
                            }
                        }
                    }

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        checkable: true
                        flat: true
                        icon.source: "qrc:/icon/regExp.svg"
                        icon.width: 16; icon.height: 16

                        checked: rootItem.scintillaWidget.regExp
                        onClicked: rootItem.scintillaWidget.regExp = checked

                        HoverHandler {
                            onHoveredChanged: {
                                if (!hovered) {
                                    mainTooltip.text = ""
                                }
                            }
                            onPointChanged: {
                                mainTooltip.position = parent.mapToGlobal(point.position)
                                mainTooltip.text = parent.checked ? qsTr("Disable Regular Expression") : qsTr("Enable Regular Expression")
                            }
                        }
                    }
                }
            }

            Button {
                Layout.preferredWidth: 24; Layout.preferredHeight: 24
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: rootItem.scintillaWidget.matchCount > 0
                flat: true
                icon.source: "qrc:/icon/arrowUp.svg"
                icon.width: 16; icon.height: 16

                onClicked: rootItem.scintillaWidget.searchPrev()

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Search Previous")
                    }
                }
            }

            Button {
                Layout.preferredWidth: 24; Layout.preferredHeight: 24
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: rootItem.scintillaWidget.matchCount > 0
                flat: true
                icon.source: "qrc:/icon/arrowDown.svg"
                icon.width: 16; icon.height: 16

                onClicked: rootItem.scintillaWidget.searchNext()

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Search Next")
                    }
                }
            }

            Label {
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                text: rootItem.scintillaWidget.matchIndex + "/" + rootItem.scintillaWidget.matchCount
                Layout.preferredWidth: 80; Layout.preferredHeight: 24
            }

            Item {
                Layout.fillWidth: true
            }
        }

        RowLayout {
            id: replaceBar
            visible: false

            Item {
                Layout.preferredWidth: 600; Layout.preferredHeight: 32

                TextField {
                    id: replaceTextField
                    anchors.fill: parent
                    rightPadding: 24
                    
                    KeyNavigation.tab: matchCaseButton
                }

                RowLayout {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 0

                    Button {
                        Layout.preferredWidth: 24; Layout.preferredHeight: 24
                        leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                        flat: true
                        // focusPolicy: Qt.NoFocus
                        icon.source: "qrc:/icon/dismiss.svg"
                        icon.width: 12; icon.height: 12

                        onClicked: replaceTextField.clear()
                    }
                }
            }

            Button {
                Layout.preferredWidth: 24; Layout.preferredHeight: 24
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: rootItem.scintillaWidget.matchCount > 0
                flat: true
                icon.source: "qrc:/icon/replace.svg"
                icon.width: 16; icon.height: 16

                onClicked: rootItem.scintillaWidget.replace(replaceTextField.text)

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Replace")
                    }
                }
            }

            Button {
                Layout.preferredWidth: 24; Layout.preferredHeight: 24
                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                enabled: rootItem.scintillaWidget.matchCount > 0
                flat: true
                icon.source: "qrc:/icon/replaceAll.svg"
                icon.width: 16; icon.height: 16

                onClicked: rootItem.scintillaWidget.replaceAll(replaceTextField.text)

                HoverHandler {
                    onHoveredChanged: {
                        if (!hovered) {
                            mainTooltip.text = ""
                        }
                    }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = qsTr("Replace All")
                    }
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }
    }

}
