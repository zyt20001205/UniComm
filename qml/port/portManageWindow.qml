import QtMultimedia
import QtQml.Models
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.impl
import QtQuick.Layouts
import QtQuick.Shapes
import UniComm
import "../quick"

Item {
    id: root
    required property PortManageWindow portManageWindow
    readonly property var rois: portManageWindow.config.rois ?? []
    property alias pageIndex: swipeView.currentIndex
    readonly property int portType: root.portManageWindow.config.portType ?? PortType.SerialPort

    Rectangle {
        anchors.fill: parent
        color: global.theme.general.back
    }

    ColumnLayout {
        anchors.fill: parent

        SwipeView {
            id: swipeView
            clip: true
            currentIndex: 0
            interactive: false
            Layout.fillWidth: true; Layout.fillHeight: true
            Layout.margins: 20

            // port type selection
            ColumnLayout {
                Layout.fillWidth: true; Layout.fillHeight: true

                Tumbler {
                    id: tumbler
                    currentIndex: root.portType
                    delegate: delegateComponent
                    model: [qsTr("Serial Port"), qsTr("Vision"), qsTr("Tcp Client"), qsTr("Tcp Server"), qsTr("Ssl Client"), qsTr("Ssl Server"), qsTr("WebSocket Client"), qsTr("WebSocket Server"), qsTr("Udp Socket"), qsTr("Bluetooth LE"), qsTr("HID")]
                    wrap: false
                    Layout.fillWidth: true; Layout.fillHeight: true

                    onMovingChanged: {
                        if (!moving) {
                            root.portManageWindow.typeSelect(currentIndex)
                        }
                    }
                }

                Component {
                    id: delegateComponent

                    Label {
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        opacity: 1.0 - Math.abs(Tumbler.displacement) / (Tumbler.tumbler.visibleItemCount / 2)
                        text: modelData
                        font.pointSize: 16
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true; Layout.fillHeight: false

                    IconImage {
                        visible: source !== ""
                        source: sourceGet()
                        sourceSize: Qt.size(80, 80)
                        color: global.theme.general.fore
                        Layout.preferredWidth: 80; Layout.preferredHeight: 80
                        Layout.alignment: Qt.AlignHCenter

                        function sourceGet() {
                            switch (root.portType) {
                                case PortType.SerialPort:
                                    return "qrc:/icon/serialPort.svg"
                                case PortType.Vision:
                                    return "qrc:/icon/video.svg"
                                case PortType.TcpClient:
                                    return "qrc:/icon/tcpClient.svg"
                                case PortType.TcpServer:
                                    return "qrc:/icon/tcpServer.svg"
                                case PortType.SslClient:
                                    return ""
                                case PortType.SslServer:
                                    return ""
                                case PortType.WebSocketClient:
                                    return ""
                                case PortType.WebSocketServer:
                                    return ""
                                case PortType.UdpSocket:
                                    return "qrc:/icon/udpSocket.svg"
                                case PortType.BluetoothLe:
                                    return ""
                                default:
                                    return ""
                            }
                        }
                    }

                    Label {
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        text: textGet()
                        wrapMode: Text.WordWrap
                        font.pointSize: 12
                        Layout.alignment: Qt.AlignHCenter; Layout.fillWidth: true

                        function textGet() {
                            switch (root.portType) {
                                case PortType.SerialPort:
                                    return qsTr("A serial communication interface through which information transfers in or out sequentially one bit at a time.")
                                case PortType.Vision:
                                    return qsTr("A vision input that captures frames from a screen or camera for image processing and recognition.")
                                case PortType.TcpClient:
                                    return qsTr("A device that initiates a connection with a TCP server to send and receive reliable, ordered data over a network.")
                                case PortType.TcpServer:
                                    return qsTr("A device that listens on a network port, accepts incoming connections from TCP clients, and manages reliable, ordered data exchange.")
                                case PortType.SslClient:
                                    return qsTr("A secure client that establishes encrypted connections with SSL/TLS servers to ensure data confidentiality and integrity during transmission.")
                                case PortType.SslServer:
                                    return qsTr("A secure server that accepts encrypted SSL/TLS byte-stream connections from multiple clients.")
                                case PortType.WebSocketClient:
                                    return qsTr("A client that establishes a full-duplex WebSocket connection and exchanges text or binary messages.")
                                case PortType.WebSocketServer:
                                    return qsTr("A server that accepts multiple WebSocket clients over ws or wss and manages each peer independently.")
                                case PortType.UdpSocket:
                                    return qsTr("A device that uses the User Datagram Protocol to send independent, connectionless messages (datagrams) over an IP network.")
                                case PortType.BluetoothLe:
                                    return qsTr("A Bluetooth Low Energy central that exchanges data through GATT characteristics.")
                                case PortType.Hid:
                                    return qsTr("A Human Interface Device (HID) that exchanges data through reports.")
                                default:
                                    return ""
                            }
                        }
                    }
                }
            }

            // port setting
            ColumnLayout {
                Layout.fillWidth: true; Layout.fillHeight: true

                ScrollView {
                    id: portSettingsScrollView
                    clip: true
                    contentWidth: availableWidth
                    contentHeight: portSettingsLayout.height
                    rightPadding: portSettingsScrollBar.width
                    Layout.fillWidth: true; Layout.fillHeight: true

                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ScrollBar.vertical: ScrollBar {
                        id: portSettingsScrollBar
                        minimumSize: Math.min(1, 20 / Math.max(1, height))
                        x: portSettingsScrollView.width - width
                        y: portSettingsScrollView.topPadding
                        height: portSettingsScrollView.availableHeight
                        policy: ScrollBar.AsNeeded
                        palette {
                            mid: global.theme.general.stroke
                            dark: global.theme.general.strokePressed
                        }
                    }

                    StackLayout {
                        id: portSettingsLayout
                        currentIndex: root.portType
                        width: portSettingsScrollView.availableWidth
                        height: implicitHeight
                        implicitHeight: children[currentIndex] ? children[currentIndex].implicitHeight : 0

                    // serial port
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Serial Port")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Device Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            id: serialPortDeviceNameComboBox
                            currentValue: root.portManageWindow.config.deviceName
                            font.pointSize: 12
                            model: root.portManageWindow.serialPorts
                            textRole: "display"
                            valueRole: "deviceName"
                            Layout.fillWidth: true

                            onActivated: {
                                const device = root.portManageWindow.serialPorts[currentIndex]
                                root.portManageWindow.config.deviceName = device.deviceName
                                root.portManageWindow.config.portName = device.name || device.deviceName
                            }
                        }

                        Label {
                            text: qsTr("Baud Rate")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        SpinBox {
                            value: root.portManageWindow.config.baudRate ?? 115200
                            onValueModified: root.portManageWindow.config.baudRate = value
                            font.pointSize: 12
                            editable: true
                            from: 1
                            to: 5000000
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Databits")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            currentValue: root.portManageWindow.config.dataBits ?? 8
                            onActivated: root.portManageWindow.config.dataBits = currentValue
                            font.pointSize: 12
                            model: [5, 6, 7, 8]
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Parity")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            currentValue: root.portManageWindow.config.parity ?? 0
                            onActivated: root.portManageWindow.config.parity = currentValue
                            font.pointSize: 12
                            model: [
                                { text: qsTr("No"), value: 0 },
                                { text: qsTr("Even"), value: 2 },
                                { text: qsTr("Odd"), value: 3 },
                                { text: qsTr("Space"), value: 4 },
                                { text: qsTr("Mark"), value: 5 }
                            ]
                            textRole: "text"
                            valueRole: "value"
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Stop Bits")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            currentValue: root.portManageWindow.config.stopBits ?? 1
                            onActivated: root.portManageWindow.config.stopBits = currentValue
                            font.pointSize: 12
                            model: [
                                { text: "1", value: 1 },
                                { text: "1.5", value: 3 },
                                { text: "2", value: 2 }
                            ]
                            textRole: "text"
                            valueRole: "value"
                            Layout.fillWidth: true
                        }
                    }

                    // vision
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Vision")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Source")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            id: visionSourceComboBox
                            editable: true
                            selectTextByMouse: true
                            model: root.portManageWindow.visionSources
                            currentValue: root.portManageWindow.config.source
                            editText: root.portManageWindow.config.source ?? ""
                            font.pointSize: 12
                            Layout.fillWidth: true

                            onActivated: root.portManageWindow.config.source = currentText

                            Connections {
                                target: visionSourceComboBox.contentItem
                                function onEditingFinished() { root.portManageWindow.config.source = visionSourceComboBox.contentItem.text.trim() }
                            }
                        }
                    }

                    // tcp client
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Tcp Client")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Remote Host")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.remoteHost ?? "" }

                            onValueCommitted: root.portManageWindow.config.remoteHost = text
                        }

                        Label {
                            text: qsTr("Remote Port")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        SpinBox {
                            value: root.portManageWindow.config.remotePort ?? 0
                            onValueModified: root.portManageWindow.config.remotePort = value
                            font.pointSize: 12
                            editable: true
                            from: 0
                            to: 65535
                            Layout.fillWidth: true
                        }
                    }

                    // tcp server
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Tcp Server")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Local Host")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            id: tcpServerLocalHost
                            editable: true
                            selectTextByMouse: true
                            model: root.portManageWindow.localHosts
                            currentValue: root.portManageWindow.config.localHost
                            editText: root.portManageWindow.config.localHost ?? ""
                            font.pointSize: 12
                            Layout.fillWidth: true

                            onActivated: root.portManageWindow.config.localHost = currentText

                            Connections {
                                target: tcpServerLocalHost.contentItem
                                function onEditingFinished() { root.portManageWindow.config.localHost = tcpServerLocalHost.contentItem.text }
                            }
                        }

                        Label {
                            text: qsTr("Local Port")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        SpinBox {
                            value: root.portManageWindow.config.localPort ?? 0
                            onValueModified: root.portManageWindow.config.localPort = value
                            font.pointSize: 12
                            editable: true
                            from: 0
                            to: 65535
                            Layout.fillWidth: true
                        }
                    }

                    // ssl client
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Ssl Client")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Remote Host")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.remoteHost ?? "" }

                            onValueCommitted: root.portManageWindow.config.remoteHost = text
                        }

                        Label {
                            text: qsTr("Remote Port")
                            font.pointSize: 12
                        }

                        SpinBox {
                            value: root.portManageWindow.config.remotePort ?? 0
                            onValueModified: root.portManageWindow.config.remotePort = value
                            font.pointSize: 12
                            editable: true
                            from: 0
                            to: 65535
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            color: global.theme.general.stroke
                            implicitHeight: 1
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.bottomMargin: 8
                        }

                        Label {
                            text: qsTr("Secure")
                            font.pointSize: 12
                        }

                        Switch {
                            id: sslClientSecureSwitch
                            checked: root.portManageWindow.config.secure ?? false
                            onToggled: root.portManageWindow.config.secure = checked
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }

                        Label {
                            visible: sslClientSecureSwitch.checked
                            text: qsTr("CA Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: sslClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select CA Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("Default trust store")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.caCertificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.caCertificate = text
                        }

                        Label {
                            visible: sslClientSecureSwitch.checked
                            text: qsTr("Client Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: sslClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Client Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("PEM certificate URL")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.certificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.certificate = text
                        }

                        Label {
                            visible: sslClientSecureSwitch.checked
                            text: qsTr("Private Key")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: sslClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Private Key")
                            nameFilters: [qsTr("PEM private keys (*.pem *.key)"), qsTr("All files (*)")]
                            placeholderText: qsTr("PEM private key URL")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKey ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKey = text
                        }

                        Label {
                            visible: sslClientSecureSwitch.checked
                            text: qsTr("Private Key Password")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: sslClientSecureSwitch.checked
                            revealable: true
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKeyPassword ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKeyPassword = text
                        }
                    }

                    // ssl server
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Ssl Server")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Local Host")
                            font.pointSize: 12
                        }

                        ComboBox {
                            id: sslServerLocalHost
                            editable: true
                            selectTextByMouse: true
                            model: root.portManageWindow.localHosts
                            currentValue: root.portManageWindow.config.localHost
                            editText: root.portManageWindow.config.localHost ?? ""
                            font.pointSize: 12
                            Layout.fillWidth: true

                            onActivated: root.portManageWindow.config.localHost = currentText

                            Connections {
                                target: sslServerLocalHost.contentItem
                                function onEditingFinished() { root.portManageWindow.config.localHost = sslServerLocalHost.contentItem.text }
                            }
                        }

                        Label {
                            text: qsTr("Local Port")
                            font.pointSize: 12
                        }

                        SpinBox {
                            value: root.portManageWindow.config.localPort ?? 0
                            onValueModified: root.portManageWindow.config.localPort = value
                            font.pointSize: 12
                            editable: true
                            from: 1
                            to: 65535
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            color: global.theme.general.stroke
                            implicitHeight: 1
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.bottomMargin: 8
                        }

                        Label {
                            text: qsTr("Server Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            browsable: true
                            title: qsTr("Select Server Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            font.pointSize: 12
                            placeholderText: qsTr("PEM certificate URL")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.certificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.certificate = text
                        }

                        Label {
                            text: qsTr("Private Key")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            browsable: true
                            title: qsTr("Select Private Key")
                            nameFilters: [qsTr("PEM private keys (*.pem *.key)"), qsTr("All files (*)")]
                            font.pointSize: 12
                            placeholderText: qsTr("PEM private key URL")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKey ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKey = text
                        }

                        Label {
                            text: qsTr("Private Key Password")
                            font.pointSize: 12
                        }

                        LineEdit {
                            revealable: true
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKeyPassword ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKeyPassword = text
                        }

                        Label {
                            text: qsTr("CA Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            browsable: true
                            title: qsTr("Select CA Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("No client certificate required")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.caCertificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.caCertificate = text
                        }
                    }

                    // web socket client
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("WebSocket Client")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Remote Host")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: "ws.postman-echo.com/raw"
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.remoteHost ?? "" }

                            onValueCommitted: root.portManageWindow.config.remoteHost = text
                        }

                        Label {
                            text: qsTr("Remote Port")
                            font.pointSize: 12
                        }

                        SpinBox {
                            value: root.portManageWindow.config.remotePort ?? 0
                            onValueModified: root.portManageWindow.config.remotePort = value
                            font.pointSize: 12
                            editable: true
                            from: 1
                            to: 65535
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            color: global.theme.general.stroke
                            implicitHeight: 1
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.bottomMargin: 8
                        }

                        Label {
                            text: qsTr("Secure")
                            font.pointSize: 12
                        }

                        Switch {
                            id: webSocketClientSecureSwitch
                            checked: root.portManageWindow.config.secure ?? false
                            onToggled: {
                                root.portManageWindow.config.secure = checked
                                root.portManageWindow.config.remotePort = checked ? 443 : 80
                            }
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }

                        Label {
                            visible: webSocketClientSecureSwitch.checked
                            text: qsTr("CA Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select CA Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("Default trust store")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.caCertificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.caCertificate = text
                        }

                        Label {
                            visible: webSocketClientSecureSwitch.checked
                            text: qsTr("Client Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Client Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("PEM certificate URL")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.certificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.certificate = text
                        }

                        Label {
                            visible: webSocketClientSecureSwitch.checked
                            text: qsTr("Private Key")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketClientSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Private Key")
                            nameFilters: [qsTr("PEM private keys (*.pem *.key)"), qsTr("All files (*)")]
                            placeholderText: qsTr("PEM private key URL")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKey ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKey = text
                        }

                        Label {
                            visible: webSocketClientSecureSwitch.checked
                            text: qsTr("Private Key Password")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketClientSecureSwitch.checked
                            revealable: true
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKeyPassword ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKeyPassword = text
                        }
                    }

                    // web socket server
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("WebSocket Server")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Local Host")
                            font.pointSize: 12
                        }

                        ComboBox {
                            id: webSocketServerLocalHost
                            editable: true
                            selectTextByMouse: true
                            model: root.portManageWindow.localHosts
                            currentValue: root.portManageWindow.config.localHost
                            editText: root.portManageWindow.config.localHost ?? ""
                            font.pointSize: 12
                            Layout.fillWidth: true

                            onActivated: root.portManageWindow.config.localHost = currentText

                            Connections {
                                target: webSocketServerLocalHost.contentItem
                                function onEditingFinished() { root.portManageWindow.config.localHost = webSocketServerLocalHost.contentItem.text }
                            }
                        }

                        Label {
                            text: qsTr("Local Port")
                            font.pointSize: 12
                        }

                        SpinBox {
                            value: root.portManageWindow.config.localPort ?? 0
                            onValueModified: root.portManageWindow.config.localPort = value
                            font.pointSize: 12
                            editable: true
                            from: 1
                            to: 65535
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            color: global.theme.general.stroke
                            implicitHeight: 1
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.bottomMargin: 8
                        }

                        Label {
                            text: qsTr("Secure")
                            font.pointSize: 12
                        }

                        Switch {
                            id: webSocketServerSecureSwitch
                            checked: root.portManageWindow.config.secure ?? false
                            onToggled: {
                                root.portManageWindow.config.secure = checked
                                root.portManageWindow.config.localPort = checked ? 443 : 80
                            }
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        }

                        Label {
                            visible: webSocketServerSecureSwitch.checked
                            text: qsTr("Server Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketServerSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Server Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            font.pointSize: 12
                            placeholderText: qsTr("PEM certificate URL")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.certificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.certificate = text
                        }

                        Label {
                            visible: webSocketServerSecureSwitch.checked
                            text: qsTr("Private Key")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketServerSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select Private Key")
                            nameFilters: [qsTr("PEM private keys (*.pem *.key)"), qsTr("All files (*)")]
                            font.pointSize: 12
                            placeholderText: qsTr("PEM private key URL")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKey ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKey = text
                        }

                        Label {
                            visible: webSocketServerSecureSwitch.checked
                            text: qsTr("Private Key Password")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketServerSecureSwitch.checked
                            revealable: true
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.privateKeyPassword ?? "" }

                            onValueCommitted: root.portManageWindow.config.privateKeyPassword = text
                        }

                        Label {
                            visible: webSocketServerSecureSwitch.checked
                            text: qsTr("CA Certificate")
                            font.pointSize: 12
                        }

                        LineEdit {
                            visible: webSocketServerSecureSwitch.checked
                            clearable: true
                            browsable: true
                            title: qsTr("Select CA Certificate")
                            nameFilters: [qsTr("PEM certificates (*.pem *.crt *.cer)"), qsTr("All files (*)")]
                            placeholderText: qsTr("No client certificate required")
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.caCertificate ?? "" }

                            onValueCommitted: root.portManageWindow.config.caCertificate = text
                        }
                    }

                    // udp socket
                    GridLayout {
                        columns: 2
                        columnSpacing: 20; rowSpacing: 20

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Udp Socket")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Local Host")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        ComboBox {
                            id: udpSocketLocalHostComboBox
                            currentValue: root.portManageWindow.config.localHost
                            onActivated: root.portManageWindow.config.localHost = currentValue
                            font.pointSize: 12
                            model: root.portManageWindow.localHosts
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Local Port")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        SpinBox {
                            value: root.portManageWindow.config.localPort ?? 0
                            onValueModified: root.portManageWindow.config.localPort = value
                            font.pointSize: 12
                            editable: true
                            from: 0
                            to: 65535
                            Layout.fillWidth: true
                        }

                        Label {
                            text: qsTr("Remote Host")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.remoteHost ?? "" }

                            onValueCommitted: root.portManageWindow.config.remoteHost = text
                        }

                        Label {
                            text: qsTr("Remote Port")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        SpinBox {
                            value: root.portManageWindow.config.remotePort ?? 0
                            onValueModified: root.portManageWindow.config.remotePort = value
                            font.pointSize: 12
                            editable: true
                            from: 0
                            to: 65535
                            Layout.fillWidth: true
                        }
                    }

                    // bluetooth le
                    GridLayout {
                        columns: 2
                        columnSpacing: 16; rowSpacing: 10

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("Bluetooth LE")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        Label {
                            text: qsTr("Address")
                            font.pointSize: 12
                            Layout.fillWidth: true
                        }

                        RowLayout {
                            Layout.fillWidth: true

                            ComboBox {
                                id: bluetoothPeripheralComboBox
                                currentValue: root.portManageWindow.config.peripheralAddress
                                font.pointSize: 12
                                model: root.portManageWindow.bluetoothPeripherals
                                textRole: "display"
                                valueRole: "peripheralAddress"
                                Layout.fillWidth: true

                                onActivated: {
                                    const device = root.portManageWindow.bluetoothPeripherals[currentIndex]
                                    root.portManageWindow.config.peripheralAddress = device.peripheralAddress
                                    root.portManageWindow.config.adapterAddress = device.adapterAddress
                                    root.portManageWindow.config.portName = device.name || device.peripheralAddress
                                }
                            }

                            Button {
                                leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                enabled: bluetoothPeripheralComboBox.currentIndex >= 0
                                    && bluetoothPeripheralComboBox.currentIndex < root.portManageWindow.bluetoothPeripherals.length
                                    && root.portManageWindow.bluetoothPeripherals[bluetoothPeripheralComboBox.currentIndex].peripheral !== undefined
                                icon.source: "qrc:/icon/link.svg"
                                icon.width: 24; icon.height: 24
                                Layout.preferredWidth: 32; Layout.preferredHeight: 32
                                HoverHandler {
                                    onHoveredChanged: {
                                        if (!hovered) mainTooltip.text = ""
                                    }
                                    onPointChanged: {
                                        mainTooltip.position = parent.mapToGlobal(point.position)
                                        mainTooltip.text = qsTr("Discover Services")
                                    }
                                }

                                onClicked: root.portManageWindow.bleConnect(root.portManageWindow.bluetoothPeripherals[bluetoothPeripheralComboBox.currentIndex].peripheral)
                            }
                        }

                        TreeView {
                            id: bluetoothTreeView
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            acceptedButtons: Qt.NoButton
                            selectionBehavior: TableView.SelectRows
                            selectionMode: TableView.SingleSelection
                            Keys.onEscapePressed: bluetoothTreeView.selectionModel.clear()
                            selectionModel: ItemSelectionModel {
                                model: bluetoothTreeView.model
                            }
                            Layout.columnSpan: 2
                            Layout.fillWidth: true; Layout.fillHeight: true
                            Layout.preferredHeight: 180

                            model: root.portManageWindow.bluetoothServiceAddress === bluetoothPeripheralComboBox.currentValue
                                ? root.portManageWindow.bluetoothServices : null
                            TapHandler {
                                acceptedButtons: Qt.LeftButton
                                onTapped: {
                                    if (bluetoothTreeView.cellAtPosition(bluetoothTreeView.contentItem.mapFromItem(bluetoothTreeView, point.position)).y < 0) {
                                        bluetoothTreeView.forceActiveFocus()
                                        bluetoothTreeView.selectionModel.clear()
                                    }
                                }
                            }

                            delegate: ItemDelegate {
                                id: bluetoothTreeDelegate
                                required property bool current
                                required property TreeView treeView
                                required property bool isTreeNode
                                required property bool expanded
                                required property bool hasChildren
                                required property int depth
                                required property int row
                                required property string uuid
                                required property string shortUuid
                                required property string name
                                required property var capabilities
                                implicitWidth: bluetoothTreeView.width
                                implicitHeight: Math.max(24, bluetoothTreeRow.implicitHeight)

                                onImplicitHeightChanged: Qt.callLater(bluetoothTreeView.forceLayout)

                                leftPadding: 11; rightPadding: 6 + bluetoothTreeScrollBar.width
                                topPadding: 0; bottomPadding: 0
                                focusPolicy: Qt.NoFocus
                                highlighted: current
                                onClicked: {
                                    bluetoothTreeView.forceActiveFocus()
                                    bluetoothTreeView.selectionModel.setCurrentIndex(bluetoothTreeView.index(bluetoothTreeDelegate.row, 0), ItemSelectionModel.ClearAndSelect)
                                }

                                contentItem: RowLayout {
                                    id: bluetoothTreeRow
                                    spacing: 0

                                    Item {
                                        Layout.preferredWidth: bluetoothTreeDelegate.depth * 24
                                        Layout.preferredHeight: 24
                                    }

                                    Item {
                                        Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                        IconImage {
                                            anchors.centerIn: parent
                                            width: 16; height: 16
                                            source: bluetoothTreeDelegate.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                            color: global.theme.general.fore
                                            visible: bluetoothTreeDelegate.isTreeNode && bluetoothTreeDelegate.hasChildren
                                        }

                                        TapHandler {
                                            acceptedButtons: Qt.LeftButton
                                            gesturePolicy: TapHandler.DragWithinBounds

                                            onTapped: {
                                                bluetoothTreeView.forceActiveFocus()
                                                bluetoothTreeView.selectionModel.setCurrentIndex(bluetoothTreeView.index(bluetoothTreeDelegate.row, 0), ItemSelectionModel.ClearAndSelect)
                                                if (bluetoothTreeDelegate.isTreeNode && bluetoothTreeDelegate.hasChildren) {
                                                    bluetoothTreeView.toggleExpanded(bluetoothTreeDelegate.row)
                                                }
                                            }
                                        }
                                    }

                                    RowLayout {
                                        id: bluetoothTreeContent
                                        spacing: 6
                                        Layout.minimumWidth: 0
                                        Layout.fillWidth: true

                                        Label {
                                            text: bluetoothTreeDelegate.name.length > 0
                                                ? bluetoothTreeDelegate.name + " \u00b7 " + bluetoothTreeDelegate.shortUuid
                                                : bluetoothTreeDelegate.shortUuid
                                            textFormat: Text.PlainText
                                            font.pointSize: 12
                                            font.weight: bluetoothTreeDelegate.depth === 0 ? Font.DemiBold : Font.Normal
                                            color: global.theme.general.fore
                                            wrapMode: Text.NoWrap
                                            verticalAlignment: Text.AlignVCenter
                                            Layout.minimumWidth: implicitWidth
                                            Layout.minimumHeight: 24
                                        }

                                        RowLayout {
                                            visible: bluetoothTreeDelegate.capabilities.length > 0
                                            spacing: 6
                                            Layout.minimumWidth: implicitWidth

                                            Repeater {
                                                model: bluetoothTreeDelegate.capabilities

                                                Control {
                                                    id: capabilityBadge
                                                    required property string modelData
                                                    leftPadding: 6; rightPadding: 6; topPadding: 2; bottomPadding: 2
                                                    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
                                                    implicitHeight: Math.max(24, contentItem.implicitHeight + topPadding + bottomPadding)

                                                    contentItem: Label {
                                                        text: {
                                                            switch (capabilityBadge.modelData) {
                                                                case "read": return qsTr("Read")
                                                                case "write_request": return qsTr("Write request")
                                                                case "write_command": return qsTr("Write command")
                                                                case "notify": return qsTr("Notify")
                                                                case "indicate": return qsTr("Indicate")
                                                                default: return capabilityBadge.modelData
                                                            }
                                                        }
                                                        textFormat: Text.PlainText
                                                        font.pointSize: 10
                                                        font.weight: Font.DemiBold
                                                        color: global.theme.general.fore
                                                        horizontalAlignment: Text.AlignHCenter
                                                        verticalAlignment: Text.AlignVCenter
                                                    }

                                                    background: Rectangle {
                                                        radius: 4 // Fluent borderRadiusMedium.
                                                        color: global.theme.general.backSelected
                                                        border.width: 1
                                                        border.color: global.theme.general.stroke
                                                    }
                                                }
                                            }
                                        }

                                        Item {
                                            Layout.fillWidth: true
                                        }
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
                                        mainTooltip.text = bluetoothTreeDelegate.uuid
                                    }
                                }

                            }

                            ScrollBar.vertical: ScrollBar {
                                id: bluetoothTreeScrollBar
                                minimumSize: Math.min(1, 20 / Math.max(1, height))
                                palette {
                                    mid: global.theme.general.stroke
                                    dark: global.theme.general.strokePressed
                                }
                            }

                            Connections {
                                target: portManageWindow

                                function onBluetoothServicesChanged() {
                                    bluetoothTreeView.selectionModel.clear()
                                    if (bluetoothTreeView.model) Qt.callLater(bluetoothTreeView.expandRecursively)
                                }
                            }
                        }
                    }

                    // hid
                    GridLayout {
                        columns: 2
                        columnSpacing: 16; rowSpacing: 10

                        Label {
                            text: qsTr("Port Name")
                            font.pointSize: 12
                        }

                        LineEdit {
                            clearable: true
                            font.pointSize: 12
                            placeholderText: qsTr("HID")
                            Layout.fillWidth: true
                            Binding on text { value: root.portManageWindow.config.portName ?? "" }

                            onValueCommitted: root.portManageWindow.config.portName = text
                        }

                        TreeView {
                            id: hidTreeView
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            acceptedButtons: Qt.NoButton
                            model: root.portManageWindow.hidDevices
                            Layout.columnSpan: 2
                            Layout.fillWidth: true
                            Layout.preferredHeight: 300

                            delegate: ItemDelegate {
                                id: hidRow
                                required property TreeView treeView
                                required property int row
                                required property bool expanded
                                required property bool hasChildren
                                required property string name
                                required property string details
                                required property string path
                                required property string deviceName
                                required property string identifier
                                required property var reports
                                implicitWidth: hidTreeView.width
                                implicitHeight: 30
                                leftPadding: hasChildren ? 11 : 35
                                rightPadding: 6 + hidScrollBar.width
                                topPadding: 0; bottomPadding: 0
                                highlighted: !hasChildren && root.portManageWindow.config.path === path

                                onClicked: {
                                    if (hasChildren) {
                                        treeView.toggleExpanded(row)
                                        return
                                    }
                                    root.portManageWindow.config.path = path
                                    root.portManageWindow.config.portName = deviceName
                                }

                                contentItem: RowLayout {
                                    spacing: 6

                                    IconImage {
                                        visible: hidRow.hasChildren
                                        source: hidRow.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                        color: global.theme.general.fore
                                        Layout.preferredWidth: 16; Layout.preferredHeight: 16
                                    }

                                    Label {
                                        text: hidRow.name
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.pointSize: 11
                                        font.weight: hidRow.hasChildren ? Font.DemiBold : Font.Normal
                                        Layout.fillWidth: true
                                    }

                                    Label {
                                        visible: text.length > 0
                                        text: hidRow.identifier
                                        font.pointSize: 10
                                        Layout.minimumWidth: implicitWidth
                                    }

                                    Repeater {
                                        model: hidRow.reports

                                        Label {
                                            required property string modelData
                                            text: modelData
                                            font.pointSize: 10
                                            font.weight: Font.DemiBold
                                            leftPadding: 6; rightPadding: 6; topPadding: 2; bottomPadding: 2
                                            Layout.minimumWidth: implicitWidth
                                            background: Rectangle {
                                                radius: 4
                                                color: global.theme.general.backSelected
                                                border.color: global.theme.general.stroke
                                            }
                                        }
                                    }
                                }

                                HoverHandler {
                                    onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                    onPointChanged: {
                                        mainTooltip.position = parent.mapToGlobal(point.position)
                                        mainTooltip.text = hidRow.details
                                    }
                                }
                            }

                            ScrollBar.vertical: ScrollBar {
                                id: hidScrollBar
                                minimumSize: Math.min(1, 20 / Math.max(1, height))
                                palette {
                                    mid: global.theme.general.stroke
                                    dark: global.theme.general.strokePressed
                                }
                            }

                            Connections {
                                target: hidTreeView.model
                                function onRowsInserted(parent, first, last) {
                                    const path = root.portManageWindow.config.path
                                    if (!parent.valid || !path) return
                                    const index = hidTreeView.model.index(first, 0, parent)
                                    if (hidTreeView.model.data(index, Qt.UserRole + 1) !== path) return
                                    Qt.callLater(() => {
                                        hidTreeView.expandToIndex(index)
                                        hidTreeView.positionViewAtIndex(index, TableView.Contain)
                                    })
                                }
                            }
                        }
                    }
                }

                }

                Label {
                    id: portNameValidator
                    Layout.fillWidth: true; Layout.fillHeight: false
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    color: "#c50f1f"
                    text: ""
                    font.pointSize: 16
                }

                Timer {
                    id: portNameValidatorTimer
                    interval: 3000
                    onTriggered: portNameValidator.text = ""
                }
            }

            // port format
            StackLayout {
                currentIndex: root.portType === PortType.Vision ? 1 : 0
                Layout.fillWidth: true; Layout.fillHeight: true

                // format
                GridLayout {
                    columns: 2
                    columnSpacing: 20; rowSpacing: 20
                    Layout.fillWidth: true; Layout.fillHeight: true

                    Label {
                        text: qsTr("Log Format")
                        font.pointSize: 12
                        Layout.fillWidth: true
                    }

                    ComboBox {
                        currentValue: root.portManageWindow.config.logFormat
                        onActivated: root.portManageWindow.config.logFormat = currentValue
                        model: [
                            { text: qsTr("raw"), value: "raw" },
                            { text: qsTr("hex"), value: "hex" },
                            { text: qsTr("ascii"), value: "ascii" },
                            { text: qsTr("utf-8"), value: "utf-8" }
                        ]
                        textRole: "text"
                        valueRole: "value"
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("Tx Suffix")
                        font.pointSize: 12
                        Layout.fillWidth: true
                    }

                    ComboBox {
                        currentValue: root.portManageWindow.config.txSuffix
                        onActivated: root.portManageWindow.config.txSuffix = currentValue
                        model: [
                            { text: qsTr("null"), value: "null" },
                            { text: qsTr("crlf"), value: "crlf" },
                            { text: qsTr("modbus crc"), value: "modbus crc" },
                            { text: qsTr("modbus lrc"), value: "modbus lrc" }
                        ]
                        textRole: "text"
                        valueRole: "value"
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("Buffer Size")
                        font.pointSize: 12
                        Layout.fillWidth: true
                    }

                    SpinBox {
                        value: root.portManageWindow.config.bufferSize ?? 65536
                        onValueModified: root.portManageWindow.config.bufferSize = value
                        font.pointSize: 12
                        editable: true
                        from: 1
                        to: 67108864 // 64MB
                        Layout.fillWidth: true
                    }
                }

                // image
                SplitView {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    orientation: Qt.Horizontal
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

                    ColumnLayout {
                        SplitView.fillWidth: true; SplitView.fillHeight: true

                        Flickable {
                            clip: true
                            contentWidth: videoOutput.width
                            contentHeight: videoOutput.height
                            Layout.fillWidth: true; Layout.fillHeight: true

                            ScrollBar.vertical: ScrollBar {
                                minimumSize: Math.min(1, 20 / Math.max(1, height))
                                policy: ScrollBar.AsNeeded
                                palette {
                                    mid: global.theme.general.stroke
                                    dark: global.theme.general.strokePressed
                                }
                            }
                            ScrollBar.horizontal: ScrollBar {
                                minimumSize: Math.min(1, 20 / Math.max(1, width))
                                policy: ScrollBar.AsNeeded
                                palette {
                                    mid: global.theme.general.stroke
                                    dark: global.theme.general.strokePressed
                                }
                            }

                            VideoOutput {
                                id: videoOutput
                                Repeater {
                                    model: root.rois
                                    delegate: Loader {
                                        id: marker
                                        required property int index
                                        required property var modelData
                                        enabled: roiSelection.step === 0
                                        anchors.fill: parent
                                        sourceComponent: modelData.length === 4 ? rectangleMarker : quadrilateralMarker

                                        Component {
                                            id: rectangleMarker
                                            Item {
                                                RectIndicator {
                                                    roiView: roiListView
                                                    surface: videoOutput
                                                    portManageWindow: root.portManageWindow
                                                    index: marker.index
                                                    x: marker.modelData[0]; y: marker.modelData[1]
                                                    width: marker.modelData[2]; height: marker.modelData[3]
                                                }
                                            }
                                        }
                                        Component {
                                            id: quadrilateralMarker
                                            QuadIndicator {
                                                roiView: roiListView
                                                surface: videoOutput
                                                portManageWindow: root.portManageWindow
                                                index: marker.index
                                                x0: marker.modelData[0]; y0: marker.modelData[1]
                                                x1: marker.modelData[2]; y1: marker.modelData[3]
                                                x2: marker.modelData[4]; y2: marker.modelData[5]
                                                x3: marker.modelData[6]; y3: marker.modelData[7]
                                            }
                                        }
                                    }
                                }
                            }

                            Rectangle {
                                id: roiSelection
                                anchors.fill: videoOutput
                                color: Qt.alpha(global.theme.general.stroke, 0.3)
                                visible: step !== 0
                                property int step: 0
                                property var roiList: []

                                Shape {
                                    anchors.fill: parent
                                    ShapePath {
                                        strokeWidth: 1
                                        strokeColor: global.theme.general.brandStroke
                                        fillColor: roiHover.hovered && roiSelection.roiList.length === roiSelection.step - 1
                                            ? Qt.alpha(global.theme.general.brandBackSelected, 0.3) : "transparent"
                                        PathPolyline {
                                            path: {
                                                const points = roiSelection.roiList
                                                if (!roiHover.hovered || !points.length) return points
                                                const cursor = roiHover.point.position
                                                const first = points[0]
                                                if (roiSelection.step === 2)
                                                    return [first, Qt.point(cursor.x, first.y), cursor, Qt.point(first.x, cursor.y), first]
                                                if (points.length === 3) return [...points, cursor, first]
                                                return [...points, cursor]
                                            }
                                        }
                                    }
                                }

                                TapHandler {
                                    acceptedButtons: Qt.LeftButton
                                    enabled: roiSelection.visible

                                    onTapped: (eventPoint) => {
                                        const position = eventPoint.position;
                                        roiSelection.roiRecord(position)
                                    }
                                }

                                Shortcut {
                                    enabled: roiSelection.visible
                                    sequence: "Esc"

                                    onActivated: roiSelection.roiStop()
                                }

                                HoverHandler {
                                    id: roiHover
                                    onHoveredChanged: {
                                        if (!hovered) {
                                            mainTooltip.text = ""
                                        }
                                    }
                                    onPointChanged: {
                                        mainTooltip.position = parent.mapToGlobal(point.position)
                                        mainTooltip.text = qsTr("%1, %2\nSelect %3/%4  Esc: Exit")
                                            .arg(Math.round(point.position.x))
                                            .arg(Math.round(point.position.y))
                                            .arg(roiSelection.roiList.length + 1)
                                            .arg(roiSelection.step)
                                    }
                                }

                                function roiRecord(position) {
                                    roiList = [...roiList, position]
                                    if (roiList.length === step) {
                                        if (step === 2) {
                                            let ix = Math.round(Math.min(roiList[0].x, roiList[1].x))
                                            let iy = Math.round(Math.min(roiList[0].y, roiList[1].y))
                                            let iw = Math.round(Math.abs(roiList[1].x - roiList[0].x))
                                            let ih = Math.round(Math.abs(roiList[1].y - roiList[0].y))
                                            roiListView.appendEntry([ix, iy, iw, ih])
                                        } else if (step === 4) {
                                            let ix0 = Math.round(roiList[0].x)
                                            let iy0 = Math.round(roiList[0].y)
                                            let ix1 = Math.round(roiList[1].x)
                                            let iy1 = Math.round(roiList[1].y)
                                            let ix2 = Math.round(roiList[2].x)
                                            let iy2 = Math.round(roiList[2].y)
                                            let ix3 = Math.round(roiList[3].x)
                                            let iy3 = Math.round(roiList[3].y)
                                            roiListView.appendEntry([ix0, iy0, ix1, iy1, ix2, iy2, ix3, iy3])
                                        }
                                        roiSelection.roiStop()
                                    }
                                }

                                function roiStart(step) {
                                    roiSelection.roiList = []
                                    roiSelection.step = step
                                }

                                function roiStop() {
                                    roiSelection.step = 0
                                    roiSelection.roiList = []
                                    mainTooltip.text = ""
                                }
                            }
                        }
                    }

                    SplitView {
                        SplitView.preferredWidth: 300; SplitView.fillHeight: true
                        orientation: Qt.Vertical
                        handle: Item {
                            implicitHeight: 5

                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.right: parent.right
                                height: 1
                                color: global.theme.general.stroke
                            }
                        }

                        // roi
                        ColumnLayout {
                            id: roiLayout
                            SplitView.fillWidth: true
                            SplitView.minimumHeight: roiHeader.implicitHeight
                            SplitView.maximumHeight: expanded ? Infinity : roiHeader.implicitHeight
                            property bool expanded: false

                            RowLayout {
                                id: roiHeader
                                Layout.fillWidth: true

                                Button {
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: roiLayout.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                    onClicked: roiLayout.expanded = !roiLayout.expanded
                                }

                                Label {
                                    leftPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: qsTr("ROI")
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }

                                Button {
                                    id: roiAddButton
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: "qrc:/icon/addSquare.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                    Accessible.name: qsTr("Add ROI")

                                    onClicked: {
                                        mainTooltip.text = ""
                                        const position = roiAddButton.mapToGlobal(0, roiAddButton.height)
                                        const localPosition = mainOverlay.mapFromGlobal(position)
                                        roiAddMenu.popup(localPosition.x, localPosition.y)
                                    }

                                    HoverHandler {
                                        enabled: !roiAddMenu.visible
                                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                        onPointChanged: {
                                            mainTooltip.position = roiAddButton.mapToGlobal(point.position)
                                            mainTooltip.text = roiAddButton.Accessible.name
                                        }
                                    }
                                }

                                Button {
                                    id: roiDeleteButton
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: "qrc:/icon/delete.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                    Accessible.name: qsTr("Delete ROI")
                                    enabled: roiListView.currentIndex >= 0

                                    onClicked: roiListView.deleteEntry()

                                    HoverHandler {
                                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                        onPointChanged: {
                                            mainTooltip.position = roiDeleteButton.mapToGlobal(point.position)
                                            mainTooltip.text = roiDeleteButton.Accessible.name
                                        }
                                    }
                                }
                            }

                            Item {
                                visible: roiLayout.expanded
                                implicitHeight: roiListView.count ? roiListView.contentHeight : roiHint.implicitHeight
                                Layout.fillWidth: true; Layout.fillHeight: true

                                Item {
                                    anchors.fill: parent
                                    visible: root.rois.length === 0

                                    RowLayout {
                                        id: roiHint
                                        anchors.centerIn: parent

                                        Label {
                                            text: qsTr("No ROI: using the full frame.")
                                            font.pixelSize: 16
                                            Layout.alignment: Qt.AlignVCenter
                                        }

                                        IconImage {
                                            source: "qrc:/icon/rectangle.svg"
                                            color: global.theme.general.fore
                                            Layout.alignment: Qt.AlignVCenter
                                        }
                                    }
                                }

                                VisionListView {
                                    id: roiListView
                                    entries: root.rois
                                    onEdited: entries => root.portManageWindow.config.rois = entries
                                    rowDelegate: VisionRow {
                                        id: roiRow
                                        view: roiListView
                                        keys: ["roi"]
                                        controls: [
                                            Label {
                                                text: root.rois[roiRow.index]?.length === 4 ? qsTr("Rectangle") : qsTr("Quadrilateral")
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                        ]
                                    }
                                }
                            }
                        }

                        // pipeline
                        ColumnLayout {
                            id: pipelineLayout
                            SplitView.fillWidth: true
                            SplitView.minimumHeight: pipelineHeader.implicitHeight
                            SplitView.maximumHeight: expanded ? Infinity : pipelineHeader.implicitHeight
                            property bool expanded: false

                            RowLayout {
                                id: pipelineHeader
                                Layout.fillWidth: true

                                Button {
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: pipelineLayout.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                    onClicked: pipelineLayout.expanded = !pipelineLayout.expanded
                                }

                                Label {
                                    leftPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: qsTr("Image Pipeline")
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }

                                Button {
                                    id: pipelineAddButton
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: "qrc:/icon/addSquare.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                    Accessible.name: qsTr("Add step")

                                    onClicked: {
                                        mainTooltip.text = ""
                                        const position = pipelineAddButton.mapToGlobal(0, pipelineAddButton.height)
                                        const localPosition = mainOverlay.mapFromGlobal(position)
                                        pipelineAddMenu.popup(localPosition.x, localPosition.y)
                                    }

                                    HoverHandler {
                                        enabled: !pipelineAddMenu.visible
                                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                        onPointChanged: {
                                            mainTooltip.position = pipelineAddButton.mapToGlobal(point.position)
                                            mainTooltip.text = pipelineAddButton.Accessible.name
                                        }
                                    }
                                }

                                Button {
                                    id: pipelineDeleteButton
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: "qrc:/icon/delete.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                    Accessible.name: qsTr("Delete step")
                                    enabled: pipelineListView.currentIndex >= 0

                                    onClicked: pipelineListView.deleteEntry()

                                    HoverHandler {
                                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                        onPointChanged: {
                                            mainTooltip.position = pipelineDeleteButton.mapToGlobal(point.position)
                                            mainTooltip.text = pipelineDeleteButton.Accessible.name
                                        }
                                    }
                                }
                            }

                            Item {
                                visible: pipelineLayout.expanded
                                implicitHeight: pipelineListView.count ? pipelineListView.contentHeight : pipelineHint.implicitHeight
                                Layout.fillWidth: true; Layout.fillHeight: true

                                Item {
                                    anchors.fill: parent
                                    visible: pipelineListView.count === 0

                                    RowLayout {
                                        id: pipelineHint
                                        anchors.centerIn: parent

                                        Label {
                                            text: qsTr("Raw output.")
                                            font.pixelSize: 16
                                            Layout.alignment: Qt.AlignVCenter
                                        }
                                    }
                                }

                                VisionListView {
                                    id: pipelineListView
                                    property list<bool> expanded
                                    entries: root.portManageWindow.config.pipeline ?? []
                                    onEdited: (entries, from, to) => {
                                        const open = from < 0 || expanded[from]
                                        if (from >= 0) expanded.splice(from, 1)
                                        if (to >= 0) expanded.splice(to, 0, open)
                                        root.portManageWindow.config.pipeline = entries
                                    }
                                    Connections {
                                        target: root.portManageWindow
                                        function onVisibleChanged(visible) {
                                            if (visible) pipelineListView.expanded = Array(pipelineListView.entries.length).fill(false)
                                        }
                                    }
                                    onCountChanged: expanded.length = count
                                    rowDelegate: VisionRow {
                                        id: stepRow
                                        view: pipelineListView
                                        keys: ["pipeline"]
                                        height: 28 + details.implicitHeight
                                        readonly property var step: view.entries[index]
                                        readonly property int operation: step?.type ?? -1
                                        // OpenCV stores the base mode in the low three bits.
                                        readonly property int mode: (step?.mode ?? 0) & 7
                                        readonly property int method: (step?.mode ?? 0) & ~7

                                        function setParameter(key, value) {
                                            view.currentIndex = index
                                            root.portManageWindow.config.pipeline[index][key] = value
                                        }

                                        controls: [
                                            RowLayout {
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 28
                                                Label {
                                                    text: {
                                                        switch (stepRow.operation) {
                                                        case ImageOperation.Scale: return qsTr("Scale")
                                                        case ImageOperation.Rotate: return qsTr("Rotate")
                                                        case ImageOperation.Flip: return qsTr("Flip")
                                                        case ImageOperation.Blur: return qsTr("Blur")
                                                        case ImageOperation.Threshold: return qsTr("Threshold")
                                                        case ImageOperation.ColorMask: return qsTr("Color Mask")
                                                        case ImageOperation.Morphology: return qsTr("Morphology")
                                                        default: return ""
                                                        }
                                                    }
                                                    elide: Text.ElideRight
                                                    Layout.fillWidth: true
                                                }
                                                Button {
                                                    id: detailsButton
                                                    flat: true
                                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                                    icon.source: "qrc:/icon/moreHorizontal.svg"
                                                    icon.width: 16; icon.height: 16
                                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24
                                                    Accessible.name: qsTr("Step details")
                                                    checkable: true
                                                    checked: pipelineListView.expanded[stepRow.index] === true
                                                    onClicked: {
                                                        pipelineListView.currentIndex = stepRow.visualIndex
                                                        pipelineListView.expanded[stepRow.index] = checked
                                                    }

                                                    HoverHandler {
                                                        onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                                        onPointChanged: {
                                                            mainTooltip.position = detailsButton.mapToGlobal(point.position)
                                                            mainTooltip.text = detailsButton.Accessible.name
                                                        }
                                                    }
                                                }
                                            },
                                            Item {
                                                id: details
                                                property real reveal: detailsButton.checked ? 1 : 0
                                                implicitHeight: settings.implicitHeight * reveal
                                                Layout.fillWidth: true
                                                clip: true
                                                enabled: detailsButton.checked

                                                Behavior on reveal {
                                                    NumberAnimation {
                                                        duration: detailsButton.checked ? AnimationStyle.paneOpen : AnimationStyle.paneClose
                                                        easing.type: Easing.OutCubic
                                                    }
                                                }

                                                Loader {
                                                    id: settings
                                                    width: parent.width
                                                    active: detailsButton.checked || details.reveal > 0
                                                    sourceComponent: {
                                                        switch (stepRow.operation) {
                                                        case ImageOperation.Scale: return scaleSettings
                                                        case ImageOperation.Rotate: return rotateSettings
                                                        case ImageOperation.Flip: return flipSettings
                                                        case ImageOperation.Blur: return blurSettings
                                                        case ImageOperation.Threshold: return thresholdSettings
                                                        case ImageOperation.ColorMask: return colorMaskSettings
                                                        case ImageOperation.Morphology: return morphologySettings
                                                        default: return null
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: scaleSettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Ratio")
                                                        }
                                                        DoubleSpinBox {
                                                            value: stepRow.step?.ratio ?? 1
                                                            from: 0.1; to: 10; stepSize: 0.1
                                                            editable: true
                                                            Layout.fillWidth: true
                                                            textFromValue: value => "×" + value.toFixed(2)
                                                            valueFromText: text => Number(text.replace(/^[x×]/, ""))
                                                            onValueModified: stepRow.setParameter("ratio", value)
                                                        }

                                                        Label {
                                                            text: qsTr("Interpolation")
                                                        }
                                                        ComboBox {
                                                            model: [qsTr("Nearest"), qsTr("Linear"), qsTr("Cubic"), qsTr("Area"), qsTr("Lanczos4"), qsTr("Linear Exact"), qsTr("Nearest Exact")]
                                                            currentIndex: stepRow.step?.interpolation ?? -1
                                                            Layout.fillWidth: true
                                                            onActivated: stepRow.setParameter("interpolation", currentIndex)
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: rotateSettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Angle")
                                                        }
                                                        DoubleSpinBox {
                                                            id: angleInput
                                                            value: stepRow.step?.angle ?? 0
                                                            from: -180; to: 180; stepSize: 1
                                                            decimals: 1
                                                            editable: true
                                                            Layout.fillWidth: true
                                                            validator: RegularExpressionValidator {
                                                                regularExpression: /[+-]?\d{1,3}(\.\d)?°?/
                                                            }
                                                            textFromValue: value => value.toFixed(1) + "°"
                                                            valueFromText: text => Number(text.replace("°", ""))
                                                            onValueModified: stepRow.setParameter("angle", value)

                                                            HoverHandler {
                                                                onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                                                                onPointChanged: {
                                                                    mainTooltip.position = angleInput.mapToGlobal(point.position)
                                                                    mainTooltip.text = qsTr("Positive angles rotate counterclockwise.")
                                                                }
                                                            }
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: flipSettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Direction")
                                                        }
                                                        PipelineChoices {
                                                            options: [{ label: qsTr("Horizontal"), value: 1 }, { label: qsTr("Vertical"), value: 0 }]
                                                            value: stepRow.step?.direction ?? 1
                                                            onSelected: direction => stepRow.setParameter("direction", direction)
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: blurSettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Method")
                                                        }
                                                        PipelineChoices {
                                                            options: [{ label: qsTr("Gaussian"), value: 0 }, { label: qsTr("Median"), value: 1 }]
                                                            value: stepRow.step?.method ?? 0
                                                            onSelected: method => stepRow.setParameter("method", method)
                                                        }

                                                        Label {
                                                            text: qsTr("Kernel Size")
                                                        }
                                                        KernelSizeBox {
                                                            currentValue: stepRow.step?.kernelSize ?? 3
                                                            onActivated: stepRow.setParameter("kernelSize", currentValue)
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: thresholdSettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Mode")
                                                        }
                                                        ComboBox {
                                                            model: [qsTr("Binary"), qsTr("Binary Inv"), qsTr("Trunc"), qsTr("To Zero"), qsTr("To Zero Inv")]
                                                            currentIndex: stepRow.mode
                                                            Layout.fillWidth: true
                                                            onActivated: stepRow.setParameter("mode", stepRow.method | currentIndex)
                                                        }

                                                        Label {
                                                            text: qsTr("Method")
                                                        }
                                                        PipelineChoices {
                                                            options: [
                                                                { label: qsTr("Manual"), value: 0 },
                                                                { label: qsTr("Otsu"), value: 8 },
                                                                { label: qsTr("Triangle"), value: 16 }
                                                            ]
                                                            value: stepRow.method
                                                            onSelected: flag => stepRow.setParameter("mode", stepRow.mode | flag)
                                                        }

                                                        Label {
                                                            text: qsTr("Threshold")
                                                            visible: thresholdInput.visible
                                                        }
                                                        SpinBox {
                                                            id: thresholdInput
                                                            visible: stepRow.method === 0
                                                            from: 0; to: 255
                                                            value: stepRow.step?.thresh ?? 0
                                                            editable: true
                                                            Layout.fillWidth: true
                                                            onValueModified: stepRow.setParameter("thresh", value)
                                                        }

                                                        Label {
                                                            text: qsTr("Max Value")
                                                            visible: maxValueInput.visible
                                                        }
                                                        SpinBox {
                                                            id: maxValueInput
                                                            visible: stepRow.mode === 0 || stepRow.mode === 1
                                                            from: 0; to: 255
                                                            value: stepRow.step?.maxval ?? 255
                                                            editable: true
                                                            Layout.fillWidth: true
                                                            onValueModified: stepRow.setParameter("maxval", value)
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: colorMaskSettings
                                                    ColumnLayout {
                                                        id: maskSettings
                                                        readonly property color hueColor: {
                                                            const [start, end] = hueRange.bounds
                                                            const span = (end - start + 180) % 180
                                                            return Qt.hsva(((start + span / 2) % 180) / 180, 1, 1, 1)
                                                        }

                                                        MaskRange {
                                                            id: hueRange
                                                            label: "H"; hint: qsTr("Hue")
                                                            maximum: 179
                                                            crossingEnabled: true
                                                            bounds: stepRow.step.hue
                                                            onEdited: bounds => stepRow.setParameter("hue", bounds)
                                                            colors: Gradient {
                                                                orientation: Gradient.Horizontal
                                                                GradientStop { position: 0; color: "red" }
                                                                GradientStop { position: 1 / 6; color: "yellow" }
                                                                GradientStop { position: 2 / 6; color: "lime" }
                                                                GradientStop { position: 3 / 6; color: "cyan" }
                                                                GradientStop { position: 4 / 6; color: "blue" }
                                                                GradientStop { position: 5 / 6; color: "magenta" }
                                                                GradientStop { position: 1; color: "red" }
                                                            }
                                                        }
                                                        MaskRange {
                                                            label: "S"; hint: qsTr("Saturation")
                                                            maximum: 255
                                                            bounds: stepRow.step.saturation
                                                            onEdited: bounds => stepRow.setParameter("saturation", bounds)
                                                            colors: Gradient {
                                                                orientation: Gradient.Horizontal
                                                                GradientStop { position: 0; color: "white" }
                                                                GradientStop { position: 1; color: maskSettings.hueColor }
                                                            }
                                                        }
                                                        MaskRange {
                                                            label: "V"; hint: qsTr("Value")
                                                            maximum: 255
                                                            bounds: stepRow.step.value
                                                            onEdited: bounds => stepRow.setParameter("value", bounds)
                                                            colors: Gradient {
                                                                orientation: Gradient.Horizontal
                                                                GradientStop { position: 0; color: "black" }
                                                                GradientStop { position: 1; color: maskSettings.hueColor }
                                                            }
                                                        }
                                                    }
                                                }

                                                Component {
                                                    id: morphologySettings
                                                    GridLayout {
                                                        columns: 2

                                                        Label {
                                                            text: qsTr("Method")
                                                        }
                                                        ComboBox {
                                                            model: [qsTr("Erode"), qsTr("Dilate"), qsTr("Open"), qsTr("Close")]
                                                            currentIndex: stepRow.step?.method ?? 2
                                                            Layout.fillWidth: true
                                                            onActivated: stepRow.setParameter("method", currentIndex)
                                                        }

                                                        Label {
                                                            text: qsTr("Kernel Size")
                                                        }
                                                        KernelSizeBox {
                                                            currentValue: stepRow.step?.kernelSize ?? 3
                                                            onActivated: stepRow.setParameter("kernelSize", currentValue)
                                                        }
                                                    }
                                                }
                                            }
                                        ]
                                    }
                                }
                            }
                        }

                        // recognition
                        ColumnLayout {
                            id: recognitionLayout
                            SplitView.fillWidth: true
                            SplitView.minimumHeight: expanded ? implicitHeight : recognitionHeader.implicitHeight
                            SplitView.maximumHeight: expanded ? Infinity : recognitionHeader.implicitHeight
                            property bool expanded: false

                            RowLayout {
                                id: recognitionHeader
                                Layout.fillWidth: true

                                Button {
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: recognitionLayout.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                    onClicked: recognitionLayout.expanded = !recognitionLayout.expanded
                                }

                                Label {
                                    leftPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: qsTr("Recognition")
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            GridLayout {
                                visible: recognitionLayout.expanded
                                columns: 2
                                Layout.fillWidth: true

                                Label {
                                    text: qsTr("Method")
                                }
                                ComboBox {
                                    id: recognitionComboBox
                                    Layout.fillWidth: true
                                    textRole: "text"; valueRole: "value"
                                    currentValue: root.portManageWindow.config.recognition?.mode ?? RecognitionMethod.OCR
                                    model: [
                                        { text: qsTr("OCR · PaddleOCR"), value: RecognitionMethod.OCR },
                                        { text: qsTr("Object Detection · YOLO"), value: RecognitionMethod.YOLO },
                                        { text: qsTr("Template Match"), value: RecognitionMethod.TemplateMatch },
                                        { text: qsTr("Corner"), value: RecognitionMethod.Corner }
                                    ]
                                    onActivated: root.portManageWindow.config.recognition.mode = currentValue
                                }
                                Label {
                                    text: qsTr("Detect text lines")
                                    visible: detectionSwitch.visible
                                }
                                Switch {
                                    id: detectionSwitch
                                    visible: recognitionComboBox.currentValue === RecognitionMethod.OCR
                                    checked: root.portManageWindow.config.recognition?.detection ?? false
                                    Layout.alignment: Qt.AlignRight
                                    onToggled: root.portManageWindow.config.recognition.detection = checked
                                }
                                Label {
                                    text: qsTr("Min Confidence (%)")
                                    visible: confidenceInput.visible
                                }
                                SpinBox {
                                    id: confidenceInput
                                    visible: recognitionComboBox.currentValue === RecognitionMethod.YOLO
                                    from: 0; to: 100
                                    value: root.portManageWindow.config.recognition?.minConfidence ?? 35
                                    editable: true
                                    Layout.fillWidth: true
                                    onValueModified: root.portManageWindow.config.recognition.minConfidence = value
                                }

                                Label {
                                    text: qsTr("Classes")
                                    visible: classesBox.visible
                                }
                                ComboBox {
                                    id: classesBox
                                    readonly property var selectedClasses: root.portManageWindow.config.recognition?.classes ?? []
                                    visible: recognitionComboBox.currentValue === RecognitionMethod.YOLO
                                    model: [qsTr("All"), ...root.portManageWindow.yoloClasses]
                                    displayText: selectedClasses.length === 0 ? qsTr("All")
                                        : selectedClasses.length === 1 ? selectedClasses[0] : qsTr("%1 selected").arg(selectedClasses.length)
                                    Layout.fillWidth: true

                                    function toggleClass(index) {
                                        if (index < 0) return
                                        const name = model[index]
                                        const next = index === 0 ? [] : selectedClasses.includes(name)
                                            ? selectedClasses.filter(item => item !== name) : selectedClasses.concat(name)
                                        root.portManageWindow.config.recognition.classes = next.length === count - 1 ? [] : next
                                    }

                                    popup.popupType: Popup.Item
                                    popup.closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
                                    popup.height: Math.min(count, 8) * 28 + popup.topPadding + popup.bottomPadding
                                    popup.y: classesBox.height
                                    popup.onOpened: classesList.forceActiveFocus()
                                    popup.contentItem: ListView {
                                        id: classesList
                                        clip: true
                                        model: classesBox.model
                                        keyNavigationEnabled: true
                                        Keys.onSpacePressed: classesBox.toggleClass(currentIndex)
                                        Keys.onReturnPressed: classesBox.toggleClass(currentIndex)
                                        ScrollBar.vertical: ScrollBar {
                                            id: classesScroll
                                            minimumSize: Math.min(1, 20 / Math.max(1, height))
                                            palette {
                                                mid: global.theme.general.stroke
                                                dark: global.theme.general.strokePressed
                                            }
                                        }
                                        delegate: CheckDelegate {
                                            required property int index
                                            required property string modelData
                                            width: classesList.width - classesScroll.width
                                            height: 28
                                            text: modelData
                                            checkable: index !== 0
                                            checked: index === 0 ? classesBox.selectedClasses.length === 0
                                                : classesBox.selectedClasses.includes(modelData)
                                            highlighted: ListView.isCurrentItem
                                            onClicked: {
                                                classesList.currentIndex = index
                                                classesBox.toggleClass(index)
                                            }
                                        }
                                    }
                                }

                                Label {
                                    text: qsTr("Template")
                                    visible: templateInput.visible
                                }
                                LineEdit {
                                    id: templateInput
                                    visible: recognitionComboBox.currentValue === RecognitionMethod.TemplateMatch
                                    clearable: true
                                    browsable: true
                                    nameFilters: [qsTr("Image files (*.png)")]
                                    Layout.fillWidth: true
                                    Binding on text { value: root.portManageWindow.config.recognition?.template ?? "" }
                                    onValueCommitted: root.portManageWindow.config.recognition.template = text
                                }

                                Label {
                                    text: qsTr("Algorithm")
                                    visible: cornerBox.visible
                                }
                                ComboBox {
                                    id: cornerBox
                                    visible: recognitionComboBox.currentValue === RecognitionMethod.Corner
                                    textRole: "text"; valueRole: "value"
                                    currentValue: root.portManageWindow.config.recognition?.algorithm ?? CornerAlgorithm.ShiTomasi
                                    model: [
                                        { text: qsTr("Shi-Tomasi"), value: CornerAlgorithm.ShiTomasi },
                                        { text: qsTr("Harris"), value: CornerAlgorithm.Harris }
                                    ]
                                    Layout.fillWidth: true
                                    onActivated: root.portManageWindow.config.recognition.algorithm = currentValue
                                }
                            }
                        }

                        // preview
                        ColumnLayout {
                            id: previewLayout
                            SplitView.fillWidth: true; SplitView.fillHeight: true
                            SplitView.minimumHeight: previewHeader.implicitHeight
                            SplitView.maximumHeight: expanded ? Infinity : previewHeader.implicitHeight
                            property bool expanded: false

                            RowLayout {
                                id: previewHeader
                                Layout.fillWidth: true

                                Button {
                                    flat: true
                                    leftPadding: 0; rightPadding: 0; topPadding: 0; bottomPadding: 0
                                    icon.source: previewLayout.expanded ? "qrc:/icon/arrowExpand.svg" : "qrc:/icon/arrowCollapse.svg"
                                    icon.width: 16; icon.height: 16
                                    Layout.preferredWidth: 24; Layout.preferredHeight: 24

                                    onClicked: previewLayout.expanded = !previewLayout.expanded
                                }

                                Label {
                                    leftPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: qsTr("Image Preview")
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            ImageViewer {
                                id: previewImage
                                property var recognition: ({})
                                readonly property int selectedIndex: {
                                    if (root.pageIndex !== 2 || root.portType !== PortType.Vision || !root.portManageWindow.visible
                                        || !previewLayout.expanded || roiSelection.step !== 0) return -1
                                    if (root.rois.length === 0) return 0
                                    return roiListView.currentIndex < root.rois.length ? roiListView.currentIndex : -1
                                }
                                property int framerate: 0
                                property int frames: 0
                                property double timestamp: 0
                                visible: previewLayout.expanded
                                Layout.fillWidth: true; Layout.fillHeight: true
                                source: "qrc:/icon/null.svg"
                                cache: false

                                onSelectedIndexChanged: {
                                    if (selectedIndex < 0) {
                                        source = "qrc:/icon/null.svg"
                                        recognition = ({})
                                    }
                                    framerate = 0
                                    frames = 0
                                    timestamp = Date.now()
                                    root.portManageWindow.previewIndex = selectedIndex
                                }

                                annotations: [
                                    Repeater {
                                        model: previewImage.recognition.items || []

                                        delegate: Item {
                                            id: recognitionDelegate
                                            required property var modelData
                                            readonly property bool point: modelData.width === 0 && modelData.height === 0
                                            x: modelData.x
                                            y: modelData.y
                                            width: point ? 1 : modelData.width
                                            height: point ? 1 : modelData.height

                                            Rectangle {
                                                anchors.fill: parent
                                                visible: !recognitionDelegate.point
                                                color: "transparent"
                                                border.width: 2
                                                border.color: global.theme.general.dangerFore3

                                                Label {
                                                    width: parent.width
                                                    leftPadding: 2; rightPadding: 2
                                                    color: global.theme.general.fore
                                                    font.pixelSize: 11
                                                    text: recognitionDelegate.modelData.text + "\n" + Number(recognitionDelegate.modelData.confidence).toFixed(1) + "%"
                                                    elide: Text.ElideRight
                                                    background: Rectangle {
                                                        color: global.theme.general.back
                                                        opacity: 0.8
                                                    }
                                                }
                                            }

                                            Rectangle {
                                                x: -8
                                                y: -1
                                                width: 16
                                                height: 2
                                                visible: recognitionDelegate.point
                                                color: global.theme.general.dangerFore3
                                            }

                                            Rectangle {
                                                x: -1
                                                y: -8
                                                width: 2
                                                height: 16
                                                visible: recognitionDelegate.point
                                                color: global.theme.general.dangerFore3
                                            }
                                        }
                                    }
                                ]

                                Connections {
                                    target: root.portManageWindow

                                    function onPreviewReady(source, recognition) {
                                        if (previewImage.selectedIndex < 0) return
                                        previewImage.source = source
                                        previewImage.recognition = recognition
                                        if (recognition.width === undefined) return
                                        ++previewImage.frames
                                        const now = Date.now()
                                        if (now - previewImage.timestamp >= 1000) {
                                            previewImage.framerate = Math.round(previewImage.frames * 1000 / (now - previewImage.timestamp))
                                            previewImage.frames = 0
                                            previewImage.timestamp = now
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                visible: previewLayout.expanded
                                Layout.fillWidth: true

                                Label {
                                    leftPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: previewImage.recognition.text || ""
                                    elide: Text.ElideRight
                                }

                                Item {
                                    Layout.fillWidth: true
                                }

                                Label {
                                    rightPadding: 6
                                    horizontalAlignment: Text.AlignLeft; verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: 20
                                    text: previewImage.framerate + " fps"
                                    elide: Text.ElideLeft
                                }
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: false
            Layout.alignment: Qt.AlignHCenter
            Layout.margins: 20

            Button {
                text: qsTr("Prev")
                enabled: swipeView.currentIndex !== 0
                flat: true

                onClicked: {
                    if (swipeView.currentIndex === 2 && root.portType === PortType.Vision)
                        root.portManageWindow.visionCapture(null)
                    swipeView.currentIndex = swipeView.currentIndex - 1
                    root.portManageWindow.width = 600
                    root.portManageWindow.height = 500
                }
            }

            PageIndicator {
                id: pageIndicator
                count: swipeView.count
                currentIndex: swipeView.currentIndex
                Layout.fillWidth: false
                Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter

                background: Rectangle {
                    color: "transparent"
                }
            }

            Button {
                text: swipeView.currentIndex !== 2 ? qsTr("Next") : qsTr("Confirm")
                highlighted: swipeView.currentIndex === 2
                flat: true

                function validationError() {
                    const config = root.portManageWindow.config
                    const type = root.portType
                    if (!config.portName?.trim()) return qsTr("Invalid Port Name")
                    switch (type) {
                    case PortType.SerialPort:
                        if (!serialPortDeviceNameComboBox.currentText) return qsTr("Invalid Device Name")
                        break
                    case PortType.Vision:
                        if (!config.source) return qsTr("Invalid Source")
                        if (!root.portManageWindow.visionSources.includes(config.source) && !/^https?:\/\/[^/?#\s]+/i.test(config.source))
                            return qsTr("Invalid Stream URL")
                        break
                    case PortType.TcpClient:
                    case PortType.SslClient:
                    case PortType.WebSocketClient:
                        if (!config.remoteHost) return qsTr("Empty Remote Host")
                        break
                    case PortType.TcpServer:
                    case PortType.SslServer:
                    case PortType.WebSocketServer:
                    case PortType.UdpSocket:
                        if (!config.localHost || (type === PortType.UdpSocket && !udpSocketLocalHostComboBox.currentText))
                            return qsTr("Invalid Local Host")
                        if (type === PortType.UdpSocket && !config.remoteHost) return qsTr("Invalid Remote Host")
                        if (type === PortType.SslServer || (type === PortType.WebSocketServer && config.secure)) {
                            if (!config.certificate?.trim()) return qsTr("Server Certificate Required")
                            if (!config.privateKey?.trim()) return qsTr("Private Key Required")
                        }
                        break
                    case PortType.BluetoothLe:
                        if (!config.peripheralAddress) return qsTr("Invalid Address")
                        break
                    case PortType.Hid:
                        if (!config.path) return qsTr("Select a HID collection")
                        break
                    }
                    return ""
                }

                onClicked: {
                    if (swipeView.currentIndex === 0) {
                        swipeView.currentIndex = swipeView.currentIndex + 1
                    } else if (swipeView.currentIndex === 1) {
                        const error = validationError()
                        if (error) {
                            portNameValidator.text = error
                            portNameValidatorTimer.start()
                            return
                        }
                        if (root.portType === PortType.Vision) {
                            root.portManageWindow.width = 1600
                            root.portManageWindow.height = 900
                            root.portManageWindow.visionCapture(videoOutput.videoSink)
                        }
                        swipeView.currentIndex = swipeView.currentIndex + 1
                    } else {
                        root.portManageWindow.save()
                    }
                }
            }
        }
    }

    component PipelineChoices: RowLayout {
        id: choices
        required property var options
        required property int value
        signal selected(int value)
        Layout.fillWidth: true
        spacing: 2

        ButtonGroup {
            id: group
        }
        Repeater {
            model: choices.options
            Button {
                required property var modelData
                text: modelData.label
                leftPadding: 4; rightPadding: 4
                Layout.preferredWidth: implicitContentWidth + leftPadding + rightPadding
                Layout.fillWidth: true
                ButtonGroup.group: group
                checkable: true
                checked: choices.value === modelData.value
                onClicked: choices.selected(modelData.value)
            }
        }
    }

    component KernelSizeBox: ComboBox {
        model: [
            { label: "3 × 3", size: 3 },
            { label: "5 × 5", size: 5 },
            { label: "7 × 7", size: 7 }
        ]
        textRole: "label"; valueRole: "size"
        Layout.fillWidth: true
    }

    component MaskRange: ColumnLayout {
        id: rangeRow
        required property string label
        required property string hint
        required property int maximum
        required property var bounds
        required property Gradient colors
        property alias crossingEnabled: slider.crossingEnabled
        signal edited(var bounds)
        Layout.fillWidth: true
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: rangeRow.label
                Layout.fillWidth: true
                HoverHandler {
                    onHoveredChanged: { if (!hovered) mainTooltip.text = "" }
                    onPointChanged: {
                        mainTooltip.position = parent.mapToGlobal(point.position)
                        mainTooltip.text = rangeRow.hint
                    }
                }
            }
            Label {
                text: slider.first.value + " – " + slider.second.value
            }
        }
        RangeSlider {
            id: slider
            Accessible.name: rangeRow.hint
            Layout.fillWidth: true
            to: rangeRow.maximum
            stepSize: 1
            snapMode: RangeSlider.SnapAlways
            first.value: rangeRow.bounds[0]
            second.value: rangeRow.bounds[1]
            first.onMoved: rangeRow.edited([first.value, second.value])
            second.onMoved: rangeRow.edited([first.value, second.value])

            background: Item {
                Rectangle {
                    id: track
                    x: slider.leftPadding + slider.first.implicitHandleWidth / 2
                    width: slider.availableWidth - slider.first.implicitHandleWidth
                    height: 6
                    anchors.verticalCenter: parent.verticalCenter
                    gradient: rangeRow.colors
                    transform: Scale { origin.x: track.width / 2; xScale: slider.mirrored ? -1 : 1 }
                    Rectangle {
                        x: slider.handlesCrossed ? track.width * slider.second.position : 0
                        width: track.width * slider.first.position - x
                        height: parent.height
                        color: "#80000000"
                    }
                    Rectangle {
                        anchors.right: parent.right
                        visible: !slider.handlesCrossed
                        width: track.width * (1 - slider.second.position)
                        height: parent.height
                        color: "#80000000"
                    }
                }
            }
        }
    }

    component VisionListView: ListView {
        id: view
        required property var entries
        required property Component rowDelegate
        // A missing source means append; a missing destination means delete.
        signal edited(var entries, int from, int to)

        anchors.fill: parent
        visible: count > 0
        clip: true
        focusPolicy: Qt.ClickFocus
        keyNavigationEnabled: true
        Keys.onDeletePressed: deleteEntry()
        model: DelegateModel {
            // Keep the selected row when its coordinates or parameters change.
            model: view.entries.length
            delegate: view.rowDelegate
        }

        moveDisplaced: Transition {
            NumberAnimation {
                property: "y"
                duration: AnimationStyle.reorder
                easing.type: Easing.OutCubic
            }
        }

        ScrollBar.vertical: ScrollBar {
            minimumSize: Math.min(1, 20 / Math.max(1, height))
            palette {
                mid: global.theme.general.stroke
                dark: global.theme.general.strokePressed
            }
        }

        function appendEntry(entry) {
            edited([...entries, entry], -1, entries.length)
            currentIndex = entries.length - 1
            positionViewAtIndex(currentIndex, ListView.Contain)
        }

        function deleteEntry() {
            const index = currentIndex
            if (index < 0) return
            const remaining = [...entries]
            remaining.splice(index, 1)
            edited(remaining, index, -1)
            currentIndex = Math.min(index, remaining.length - 1)
        }
    }

    component VisionRow: DropArea {
        id: row
        required property VisionListView view
        required property int index
        readonly property int visualIndex: DelegateModel.itemsIndex
        property alias controls: fields.data
        width: view.width
        height: 28
        onEntered: drag => {
            const from = drag.source.visualIndex
            if (from !== visualIndex) view.model.items.move(from, visualIndex)
        }

        ItemDelegate {
            id: entry
            anchors.left: parent.left; anchors.top: parent.top
            width: row.width; height: row.height
            leftPadding: 11; rightPadding: 6 + row.view.ScrollBar.vertical.width
            topPadding: 0; bottomPadding: 0
            highlighted: row.ListView.isCurrentItem
            focusPolicy: Qt.ClickFocus
            onClicked: row.view.currentIndex = row.visualIndex

            Drag.active: handle.drag.active
            Drag.source: row
            Drag.keys: row.keys
            Drag.hotSpot.x: leftPadding + handle.width / 2
            Drag.hotSpot.y: handle.height / 2 + 6

            contentItem: RowLayout {
                spacing: 4
                IconImage {
                    source: "qrc:/icon/drag.svg"
                    color: global.theme.general.fore
                    Layout.preferredWidth: 16; Layout.preferredHeight: 16
                    Layout.alignment: Qt.AlignTop
                    Layout.topMargin: 6
                    MouseArea {
                        id: handle
                        anchors.fill: parent
                        cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                        preventStealing: true
                        drag.target: entry
                        drag.axis: Drag.YAxis
                        onPressed: {
                            row.view.forceActiveFocus()
                            row.view.currentIndex = row.visualIndex
                        }
                        onReleased: {
                            const from = row.index
                            const to = row.visualIndex
                            if (from === to) return
                            const entries = [...row.view.entries]
                            entries.splice(to, 0, entries.splice(from, 1)[0])
                            // Rows read by index once the new order is committed.
                            row.view.model.items.move(to, from)
                            row.view.edited(entries, from, to)
                            row.view.currentIndex = to
                        }
                        onCanceled: {
                            if (row.index !== row.visualIndex) row.view.model.items.move(row.visualIndex, row.index)
                        }
                    }
                }
                ColumnLayout {
                    id: fields
                    spacing: 0
                    Layout.fillWidth: true
                }
            }
            states: State {
                when: handle.pressed
                ParentChange { target: entry; parent: row.view.contentItem }
                AnchorChanges { target: entry; anchors.top: undefined; anchors.left: undefined }
                PropertyChanges { entry.z: 2 }
            }
        }
    }

    // roi
    Menu {
        id: roiAddMenu
        parent: mainOverlay
        popupType: Popup.Item

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: qsTr("Rectangle")
            icon.source: "qrc:/icon/rectangle.svg"
            icon.width: 16; icon.height: 16
            onTriggered: roiSelection.roiStart(2)
        }

        MenuItem {
            text: qsTr("Quadrilateral")
            icon.source: "qrc:/icon/quadrilateral.svg"
            icon.width: 16; icon.height: 16
            onTriggered: roiSelection.roiStart(4)
        }
    }

    // pipeline
    Menu {
        id: pipelineAddMenu
        parent: mainOverlay
        popupType: Popup.Item

        onOpened: {
            global.mainWindow.overlayFlagSet(false, true)
            mainOverlay.widgetCount += 1
        }
        onClosed: mainOverlay.widgetCount -= 1

        MenuItem {
            text: qsTr("Scale")
            icon.source: "qrc:/icon/resize.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Scale, ratio: 1.0, interpolation: 1 })
        }

        MenuItem {
            text: qsTr("Rotate")
            icon.source: "qrc:/icon/arrowRotateClockwise.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Rotate, angle: 0.0 })
        }

        MenuItem {
            text: qsTr("Flip")
            icon.source: "qrc:/icon/flipHorizontal.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Flip, direction: 1 })
        }

        MenuItem {
            text: qsTr("Blur")
            icon.source: "qrc:/icon/blur.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Blur, method: 0, kernelSize: 3 })
        }

        MenuItem {
            text: qsTr("Threshold")
            icon.source: "qrc:/icon/contrast.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Threshold, thresh: 0, maxval: 255, mode: 0 })
        }

        MenuItem {
            text: qsTr("Color Mask")
            icon.source: "qrc:/icon/color.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.ColorMask, hue: [48, 72], saturation: [85, 255], value: [140, 255] })
        }

        MenuItem {
            text: qsTr("Morphology")
            icon.source: "qrc:/icon/shapeUnion.svg"
            icon.width: 16; icon.height: 16

            onTriggered: pipelineListView.appendEntry({ type: ImageOperation.Morphology, method: 2, kernelSize: 3 })
        }
    }

    // indicator
    component RectIndicator: Rectangle {
        id: indicatorRect
        color: roiView.currentIndex === index ? Qt.alpha(global.theme.general.brandBackSelected, 0.3) : "transparent"
        border.color: global.theme.general.brandStroke
        border.width: 1
        required property int index
        required property ListView roiView
        required property Item surface
        required property PortManageWindow portManageWindow

        Label {
            x: parent.width / 2 - implicitWidth / 2
            y: parent.height / 2 - implicitHeight / 2
            text: index.toString()
            font.bold: true
            font.pixelSize: 20
        }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton
            cursorShape: Qt.SizeAllCursor
            preventStealing: true
            property point lastPos: Qt.point(0, 0)

            onPressed: (mouse) => {
                roiView.currentIndex = index
                lastPos = mapToItem(surface, mouse.x, mouse.y)
            }

            onPositionChanged: (mouse) => {
                const pos = mapToItem(surface, mouse.x, mouse.y)
                indicatorRect.x += pos.x - lastPos.x
                indicatorRect.y += pos.y - lastPos.y
                lastPos = pos
            }

            onReleased: indicatorRect.roiSet()
        }

        Rectangle {
            id: topLeftHandle
            visible: roiView.currentIndex === index
            x: -width / 2
            y: -height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point lastPos: Qt.point(0, 0)

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    lastPos = mapToItem(surface, mouse.x, mouse.y)
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    const dx = pos.x - lastPos.x
                    const dy = pos.y - lastPos.y
                    indicatorRect.x += dx
                    indicatorRect.y += dy
                    indicatorRect.width -= dx
                    indicatorRect.height -= dy
                    lastPos = pos
                }

                onReleased: indicatorRect.roiSet()
            }
        }

        Rectangle {
            id: bottomRightHandle
            visible: roiView.currentIndex === index
            x: parent.width - width / 2
            y: parent.height - height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point lastPos: Qt.point(0, 0)

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    lastPos = mapToItem(surface, mouse.x, mouse.y)
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    indicatorRect.width += pos.x - lastPos.x
                    indicatorRect.height += pos.y - lastPos.y
                    lastPos = pos
                }

                onReleased: indicatorRect.roiSet()
            }
        }

        function roiSet() {
            const ix = Math.round(indicatorRect.x)
            const iy = Math.round(indicatorRect.y)
            const iw = Math.round(indicatorRect.width)
            const ih = Math.round(indicatorRect.height)
            portManageWindow.config.rois[index] = [ix, iy, iw, ih]
        }
    }

    component QuadIndicator: Shape {
        id: indicatorQuadShape
        property int x0
        property int y0
        property int x1
        property int y1
        property int x2
        property int y2
        property int x3
        property int y3
        required property int index
        required property ListView roiView
        required property Item surface
        required property PortManageWindow portManageWindow

        ShapePath {
            fillColor: roiView.currentIndex === index ? Qt.alpha(global.theme.general.brandBackSelected, 0.3) : "transparent"
            strokeColor: global.theme.general.brandStroke
            strokeWidth: 1
            startX: x0; startY: y0

            PathLine {
                x: x1; y: y1
            }
            PathLine {
                x: x2; y: y2
            }
            PathLine {
                x: x3; y: y3
            }
            PathLine {
                x: x0; y: y0
            }
        }

        Label {
            x: indicatorQuadShape.boundingRect.x + indicatorQuadShape.boundingRect.width / 2 - implicitWidth / 2
            y: indicatorQuadShape.boundingRect.y + indicatorQuadShape.boundingRect.height / 2 - implicitHeight / 2
            text: index.toString()
            font.bold: true
            font.pixelSize: 20
        }

        Item {
            x: indicatorQuadShape.boundingRect.x
            y: indicatorQuadShape.boundingRect.y
            width: indicatorQuadShape.boundingRect.width
            height: indicatorQuadShape.boundingRect.height

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeAllCursor
                preventStealing: true
                property point startPos: Qt.point(0, 0)
                property int startX0
                property int startY0
                property int startX1
                property int startY1
                property int startX2
                property int startY2
                property int startX3
                property int startY3

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    startPos = mapToItem(surface, mouse.x, mouse.y)
                    startX0 = indicatorQuadShape.x0
                    startY0 = indicatorQuadShape.y0
                    startX1 = indicatorQuadShape.x1
                    startY1 = indicatorQuadShape.y1
                    startX2 = indicatorQuadShape.x2
                    startY2 = indicatorQuadShape.y2
                    startX3 = indicatorQuadShape.x3
                    startY3 = indicatorQuadShape.y3
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    const dx = pos.x - startPos.x
                    const dy = pos.y - startPos.y
                    indicatorQuadShape.x0 = Math.round(startX0 + dx)
                    indicatorQuadShape.y0 = Math.round(startY0 + dy)
                    indicatorQuadShape.x1 = Math.round(startX1 + dx)
                    indicatorQuadShape.y1 = Math.round(startY1 + dy)
                    indicatorQuadShape.x2 = Math.round(startX2 + dx)
                    indicatorQuadShape.y2 = Math.round(startY2 + dy)
                    indicatorQuadShape.x3 = Math.round(startX3 + dx)
                    indicatorQuadShape.y3 = Math.round(startY3 + dy)
                }

                onReleased: indicatorQuadShape.roiSet()
            }
        }

        Rectangle {
            visible: roiView.currentIndex === index
            x: indicatorQuadShape.x0 - width / 2
            y: indicatorQuadShape.y0 - height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point startPos: Qt.point(0, 0)
                property int startX
                property int startY

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    startPos = mapToItem(surface, mouse.x, mouse.y)
                    startX = indicatorQuadShape.x0
                    startY = indicatorQuadShape.y0
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    indicatorQuadShape.x0 = Math.round(startX + pos.x - startPos.x)
                    indicatorQuadShape.y0 = Math.round(startY + pos.y - startPos.y)
                }

                onReleased: indicatorQuadShape.roiSet()
            }
        }

        Rectangle {
            visible: roiView.currentIndex === index
            x: indicatorQuadShape.x1 - width / 2
            y: indicatorQuadShape.y1 - height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point startPos: Qt.point(0, 0)
                property int startX
                property int startY

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    startPos = mapToItem(surface, mouse.x, mouse.y)
                    startX = indicatorQuadShape.x1
                    startY = indicatorQuadShape.y1
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    indicatorQuadShape.x1 = Math.round(startX + pos.x - startPos.x)
                    indicatorQuadShape.y1 = Math.round(startY + pos.y - startPos.y)
                }

                onReleased: indicatorQuadShape.roiSet()
            }
        }

        Rectangle {
            visible: roiView.currentIndex === index
            x: indicatorQuadShape.x2 - width / 2
            y: indicatorQuadShape.y2 - height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point startPos: Qt.point(0, 0)
                property int startX
                property int startY

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    startPos = mapToItem(surface, mouse.x, mouse.y)
                    startX = indicatorQuadShape.x2
                    startY = indicatorQuadShape.y2
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    indicatorQuadShape.x2 = Math.round(startX + pos.x - startPos.x)
                    indicatorQuadShape.y2 = Math.round(startY + pos.y - startPos.y)
                }

                onReleased: indicatorQuadShape.roiSet()
            }
        }

        Rectangle {
            visible: roiView.currentIndex === index
            x: indicatorQuadShape.x3 - width / 2
            y: indicatorQuadShape.y3 - height / 2
            width: 10
            height: 10
            radius: width / 2
            color: global.theme.general.brandBackSelected
            border.color: global.theme.general.brandStroke
            border.width: 1
            z: 1

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                cursorShape: Qt.SizeFDiagCursor
                preventStealing: true
                property point startPos: Qt.point(0, 0)
                property int startX
                property int startY

                onPressed: (mouse) => {
                    roiView.currentIndex = index
                    startPos = mapToItem(surface, mouse.x, mouse.y)
                    startX = indicatorQuadShape.x3
                    startY = indicatorQuadShape.y3
                }

                onPositionChanged: (mouse) => {
                    const pos = mapToItem(surface, mouse.x, mouse.y)
                    indicatorQuadShape.x3 = Math.round(startX + pos.x - startPos.x)
                    indicatorQuadShape.y3 = Math.round(startY + pos.y - startPos.y)
                }

                onReleased: indicatorQuadShape.roiSet()
            }
        }

        function roiSet() {
            portManageWindow.config.rois[index] = [
                indicatorQuadShape.x0, indicatorQuadShape.y0,
                indicatorQuadShape.x1, indicatorQuadShape.y1,
                indicatorQuadShape.x2, indicatorQuadShape.y2,
                indicatorQuadShape.x3, indicatorQuadShape.y3
            ]
        }
    }
}
