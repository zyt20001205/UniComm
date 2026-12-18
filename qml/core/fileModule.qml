pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import UniComm

Dialog {
    id: root
    required property FileModule fileModule
    parent: mainScreen
    anchors.centerIn: parent
    popupType: Popup.Item
    width: 600
    modal: true
    focus: true
    title: qsTr("File Property")
    standardButtons: Dialog.Ok | Dialog.Cancel
    property url documentUrl
    property var info: ({})

    function openFor(fileUrl: url): void {
        documentUrl = fileUrl
        info = fileModule.fileInfo(fileUrl)
        nameField.text = info.baseName
        writableBox.checked = info.writable
        open()
    }

    function propertyShow(fileUrl: url): void {
        openFor(fileUrl)
        nameField.forceActiveFocus()
        nameField.cursorPosition = nameField.length
    }

    function renameShow(fileUrl: url): void {
        openFor(fileUrl)
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    function permissionShow(fileUrl: url): void {
        openFor(fileUrl)
        writableBox.forceActiveFocus()
    }

    onOpened: {
        global.mainWindow.overlayFlagSet(false, true)
        mainOverlay.widgetCount += 1
    }
    onClosed: mainOverlay.widgetCount -= 1
    onAccepted: {
        let url = root.documentUrl
        if (nameField.text !== root.info.baseName) {
            const suffix = root.info.directory || !root.info.suffix ? "" : "." + root.info.suffix
            const targetUrl = root.info.parentUrl + "/" + encodeURIComponent(nameField.text + suffix)
            if (fileModule.fileRename(url, targetUrl)) url = targetUrl
        }
        if (writableBox.checked !== root.info.writable)
            fileModule.fileWritable(url, writableBox.checked)
    }

    ColumnLayout {
        width: parent.width

        RowLayout {
            Layout.preferredHeight: 64

            Image {
                source: root.info.source ?? ""
                sourceSize.width: 48
                sourceSize.height: 48
                horizontalAlignment: Image.AlignLeft
                fillMode: Image.PreserveAspectFit
                Layout.preferredWidth: 150
            }

            TextField {
                id: nameField
                placeholderText: qsTr("Enter new name:")
                Layout.fillWidth: true

                onAccepted: root.accept()
                Keys.onEscapePressed: root.reject()
            }
        }

        Rectangle {
            color: global.theme.general.stroke
            Layout.fillWidth: true; Layout.preferredHeight: 1
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Absolute Path:")
                Layout.preferredWidth: 150
            }

            Label {
                text: root.info.absolutePath ?? ""
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Size:")
                Layout.preferredWidth: 150
            }

            Label {
                text: root.info.size ?? ""
            }
        }

        Rectangle {
            color: global.theme.general.stroke
            Layout.fillWidth: true; Layout.preferredHeight: 1
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Birth Time:")
                Layout.preferredWidth: 150
            }

            Label {
                text: root.info.birthTime ?? ""
            }
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Last Modified:")
                Layout.preferredWidth: 150
            }

            Label {
                text: root.info.lastModified ?? ""
            }
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Last Read:")
                Layout.preferredWidth: 150
            }

            Label {
                text: root.info.lastRead ?? ""
            }
        }

        Rectangle {
            color: global.theme.general.stroke
            Layout.fillWidth: true; Layout.preferredHeight: 1
        }

        RowLayout {
            Layout.preferredHeight: 32

            Label {
                text: qsTr("Attributes:")
                Layout.preferredWidth: 150
            }

            CheckBox {
                checked: root.info.readable ?? false
                text: qsTr("Readable")
            }

            CheckBox {
                id: writableBox
                text: qsTr("Writable")

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: -3
                    z: -1
                    visible: parent.activeFocus
                    color: "transparent"
                    border.width: 2
                    border.color: global.theme.general.warningBack3
                    radius: 7
                }
            }

            CheckBox {
                checked: root.info.hidden ?? false
                text: qsTr("Hidden")
            }
        }
    }
}
