---@meta

---
---Access configured communication ports through a common I/O interface.
---
---[Common I/O demo](../demo/port/common.lua)
---
---@class Port
Port = {}

---@enum PortType
Port.Type = {
    SerialPort = 0,
    Vision = 1,
    TcpClient = 2,
    TcpServer = 3,
    SslClient = 4,
    SslServer = 5,
    WebSocketClient = 6,
    WebSocketServer = 7,
    UdpSocket = 8,
    BluetoothLe = 9,
    Hid = 10,
}

---@alias PortLogFormat
---| "raw"
---| "hex"
---| "ascii"
---| "utf-8"

---@alias OverflowPolicy
---| 0 # Close: reject the incoming chunk and close the port, affected server peer or BLE subscription.
---| 1 # Drop Newest: discard the entire incoming chunk and keep the buffered bytes.
---| 2 # Drop Oldest: keep the latest bufferSize bytes, even if this splits a message.

---@alias WebSocketMessageType
---| 1 # Text message. Data must be valid UTF-8.
---| 2 # Binary message. All byte values are preserved.

---@alias BluetoothLeMode
---| 1 # Write Request: waits for the GATT write response, not an application-level reply.
---| 2 # Write Command: does not request a GATT write response.
---| 3 # Notify: subscribes to characteristic updates without ATT confirmations.
---| 4 # Indicate: subscribes to characteristic updates with confirmations handled by the Bluetooth stack.

---@class PortConfig
---@field portType PortType Port type selected from `Port.Type`.
---@field portName string Unique name used to retrieve the configured port with `Port.get`.

---@class SerialPortDevice
---@field deviceName string System device name for `Port.create`.
---@field name string Device description, or an empty string if unavailable.

---@class VisionDevice
---@field source string Screen name or local camera description for `Port.create`.
---@field type "screen"|"camera"

---@class LocalHost
---@field localHost string Local IPv4 or IPv6 address for a server or UDP socket.

---@class BluetoothLeDevice
---@field adapterAddress string Local adapter that detected this peripheral.
---@field peripheralAddress string Address of the discovered peripheral.
---@field name string Advertised name, or an empty string if unavailable.

---@class HidDevice
---@field path string System path of this HID collection. Copy it unchanged into `Port.create`.
---@field containerId? string Windows container ID shared by collections of the same physical device.
---@field vendorId integer
---@field productId integer
---@field serialNumber string
---@field manufacturer string
---@field product string
---@field releaseNumber integer
---@field usagePage integer
---@field usage integer
---@field interfaceNumber integer
---@field busType integer HIDAPI bus type.
---@field inputReportByteLength? integer
---@field outputReportByteLength? integer
---@field featureReportByteLength? integer

---@class VisionRecognitionItem
---@field x integer Horizontal coordinate in the processed frame.
---@field y integer Vertical coordinate in the processed frame.
---@field width integer Recognition width. Zero with `height` zero represents a point.
---@field height integer Recognition height. Zero with `width` zero represents a point.
---@field text? string OCR text or detected object class.
---@field confidence? number Recognition confidence from 0 to 100.

---@class VisionResult
---@field width integer Processed frame width.
---@field height integer Processed frame height.
---@field text string Complete recognition text, or an empty string when nothing was recognized.
---@field items VisionRecognitionItem[] Structured recognition areas or points.

---[Serial port demo](../demo/port/serialPort.lua)
---@class SerialPortConfig : PortConfig
---@field deviceName string System serial device name, such as "COM4" or "ttyUSB0". Independent of the logical `portName`.
---@field baudRate? integer (default: 115200) Baud rate from 1 to 5000000.
---@field dataBits? 5|6|7|8 (default: 8)
---@field parity? 0|2|3|4|5 (default: 0) 0=none, 2=even, 3=odd, 4=space, 5=mark.
---@field stopBits? 1|2|3 (default: 1) 1=one, 2=two, 3=one and a half.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[Vision demo](../demo/port/vision.lua)
---@class VisionPortConfig : PortConfig
---@field source string Screen name, local camera description or HTTP(S) camera stream URL.

---[TCP client demo](../demo/port/tcpClient.lua)
---@class TcpClientPortConfig : PortConfig
---@field remoteHost string Remote hostname or IP address.
---@field remotePort integer Remote port from 1 to 65535.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[TCP server demo](../demo/port/tcpServer.lua)
---@class TcpServerPortConfig : PortConfig
---@field localHost string Local address on which the server listens.
---@field localPort integer Local listening port from 1 to 65535.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[SSL client demo](../demo/port/sslClient.lua)
---@class SslClientPortConfig : PortConfig
---@field remoteHost string Remote hostname or IP address.
---@field remotePort integer Remote port from 1 to 65535.
---@field secure? boolean (default: false) Verify the server certificate and enable the optional certificate settings. False skips verification and ignores those settings; SSL always uses TLS.
---@field caCertificate? string (default: "") File URL of a PEM CA bundle added to the default trust store when secure is true. Empty uses the default trust store.
---@field certificate? string (default: "") File URL of a PEM client certificate chain, leaf first. Requires privateKey and secure=true.
---@field privateKey? string (default: "") File URL of the matching PEM private key. Requires certificate and secure=true.
---@field privateKeyPassword? string (default: "") Private key passphrase, saved in plaintext. Used only when secure is true.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[SSL server demo](../demo/port/sslServer.lua)
---@class SslServerPortConfig : PortConfig
---@field localHost string Local address on which the server listens.
---@field localPort integer Local listening port from 1 to 65535.
---@field certificate string Required file URL of a PEM server certificate chain, leaf first. SSL Server always uses TLS.
---@field privateKey string Required file URL of the matching PEM private key.
---@field privateKeyPassword? string (default: "") Private key passphrase, saved in plaintext.
---@field caCertificate? string (default: "") File URL of a PEM CA bundle. Empty does not request client certificates; nonempty requires valid client certificates trusted by this bundle only, without the default trust store.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[WebSocket client demo](../demo/port/websocketClient.lua)
---@class WebSocketClientPortConfig : PortConfig
---@field remoteHost string Hostname or IP address, optionally followed by path and query, without a scheme. Example: "ws.postman-echo.com/raw". Enclose IPv6 addresses in brackets.
---@field remotePort integer Remote port from 1 to 65535. Usually 80 for WS or 443 for WSS; this field determines the port even if remoteHost contains one.
---@field secure? boolean (default: false) Use WSS and verify the server certificate. False uses plaintext WS and ignores certificate settings.
---@field caCertificate? string (default: "") File URL of a PEM CA bundle added to the default trust store when secure is true. Empty uses the default trust store.
---@field certificate? string (default: "") File URL of a PEM client certificate chain, leaf first. Requires privateKey and secure=true.
---@field privateKey? string (default: "") File URL of the matching PEM private key. Requires certificate and secure=true.
---@field privateKeyPassword? string (default: "") Private key passphrase, saved in plaintext. Used only when secure is true.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[WebSocket server demo](../demo/port/websocketServer.lua)
---@class WebSocketServerPortConfig : PortConfig
---@field localHost string Local IP address on which the server listens.
---@field localPort integer Local listening port from 1 to 65535.
---@field secure? boolean (default: false) Use WSS with the supplied server identity. False uses plaintext WS and ignores certificate settings.
---@field certificate? string (default: "") Required when secure=true: file:// URL of a PEM server certificate chain, leaf first.
---@field privateKey? string (default: "") Required when secure=true: file:// URL of the matching PEM private key.
---@field privateKeyPassword? string (default: "") Private key passphrase, saved in plaintext. Used only when secure is true.
---@field caCertificate? string (default: "") File URL of a PEM CA bundle. Empty does not request client certificates; nonempty requires valid client certificates trusted by this bundle only, without the default trust store. Used only when secure is true.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[UDP socket demo](../demo/port/udpSocket.lua)
---@class UdpSocketPortConfig : PortConfig
---@field localHost string Local IP address to bind.
---@field localPort integer Local port from 0 to 65535. Use 0 to let the system choose a port; `port:info().localPort` reports the actual port after opening.
---@field remoteHost string Remote hostname or IP address.
---@field remotePort integer Remote port from 1 to 65535.
---@field logFormat? PortLogFormat (default: "utf-8") Format used to render both transmitted and received data in the port log.
---@field bufferSize? integer (default: 65536) Receive buffer capacity in bytes, from 1 to 67108864.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---[Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---@class BluetoothLePortConfig : PortConfig
---@field adapterAddress string Local Bluetooth adapter address recorded by discovery.
---@field peripheralAddress string Device address shown by Bluetooth discovery. No Service or Characteristic UUID is required to open a connection.
---@field logFormat? PortLogFormat (default: "utf-8")
---@field bufferSize? integer (default: 65536) Capacity of each subscribed characteristic's receive buffer, from 1 to 67108864 bytes.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---@class HidPortConfig : PortConfig
---@field path string System path of one HID collection from `Port.enumerate(Port.Type.Hid)`.
---@field logFormat? PortLogFormat (default: "utf-8")
---@field bufferSize? integer (default: 65536) From 1 to 67108864 bytes.
---@field overflowPolicy? OverflowPolicy (default: 0) Receive buffer overflow policy.

---@alias PortCreateConfig
---| SerialPortConfig
---| VisionPortConfig
---| TcpClientPortConfig
---| TcpServerPortConfig
---| SslClientPortConfig
---| SslServerPortConfig
---| WebSocketClientPortConfig
---| WebSocketServerPortConfig
---| UdpSocketPortConfig
---| BluetoothLePortConfig
---| HidPortConfig

---
---Returns the names of all configured ports.
---
---The order is unspecified.
---
---@return portName[] names
function Port.list() end

---
---Discovers devices or local addresses without opening a port. Returns an empty array if none are found.
---
---For `Port.create`, copy `deviceName` for SerialPort, `source` for Vision, or both addresses
---from one BluetoothLe result. Choose a separate `portName`. Network camera URLs are not discovered.
---TcpServer, SslServer, WebSocketServer and UdpSocket return the same list of `localHost` addresses.
---BLE scans for about five seconds and returns one entry per adapter and peripheral pair.
---HID returns one entry per collection. A device can expose multiple collections with the same
---vendorId and productId. Check usagePage and usage before passing the selected path to `Port.create`.
---Other port types raise a Lua error.
---
---[Serial port demo](../demo/port/serialPort.lua) | [Vision demo](../demo/port/vision.lua) | [TCP server demo](../demo/port/tcpServer.lua) | [Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---@param portType PortType
---@return SerialPortDevice[]|VisionDevice[]|LocalHost[]|BluetoothLeDevice[]|HidDevice[] devices
function Port.enumerate(portType) end

---
---Creates a configured port.
---
---Select the type with `Port.Type`, provide the fields of its matching config
---class, then operate on the returned port instance. The same validation as the
---graphical port editor is applied; invalid or duplicate configurations raise a
---Lua error.
---@param config PortCreateConfig Port configuration matching the selected `Port.Type`.
---@return port instance
function Port.create(config) end

---
---Returns an instance bound to an existing configured port.
---
---@param name portName Target port name.
---@return port instance
function Port.get(name) end

---
---Removes a configured port.
---
---The port name must exist. Invalid removal requests raise a Lua error.
---@param name portName Target port name.
---@return nil
function Port.remove(name) end

---@class PortTransaction
---@field private __close fun(self: PortTransaction, error: any)

---@class port
port = {}

---
---Returns a current information snapshot for this port.
---
---Available fields depend on the port type and may include status, addresses,
---buffer usage, and connected server peers. All non-Vision ports return an integer `overflowPolicy`.
---Port numbers, `mtu`, `bufferSize`, `bufferUsed`, and peer `used` and `capacity` are integers.
---Serial ports report integer `baudRate` and `dataBits`. `stopBits` is the actual count (1, 1.5 or 2), not the configuration code.
---SSL and WebSocket clients also return secure, caCertificate, certificate, privateKey,
---hasPrivateKeyPassword, protocol, and cipher.
---Certificate fields describe configuration, not proof of mutual authentication.
---Protocol and cipher are empty when disconnected or using plaintext WS; WebSocket clients expose them after the WSS handshake completes.
---Passwords and key contents are never returned by info().
---WebSocket clients also return the Qt-reported `closeCode` and `closeReason`.
---SSL and WebSocket servers return caCertificate, certificate, privateKey, and hasPrivateKeyPassword.
---WebSocket servers also return secure. Their peers include peerIp, protocol, and cipher.
---WebSocket peers appear only after the WebSocket handshake completes; protocol and cipher are empty for plaintext WS.
---SSL server peers include peerIp, protocol, and cipher; only completed TLS handshakes appear as peers.
---Bluetooth LE ports return `adapterAddress`, `peripheralAddress`, `mtu` and `services[serviceUuid][characteristicUuid]` objects:
---`capabilities` is an array of `read`, `write_request`, `write_command`, `notify`, and `indicate` names.
---`descriptors` is an array of lowercase, full Descriptor UUID strings, empty when none are discovered.
---Descriptor values and access permissions are not read or inferred during discovery.
---Active subscriptions appear in `subscriptions[serviceUuid][characteristicUuid]`,
---with integer `mode`, `bufferSize`, and `bufferUsed` fields.
---Top-level `bufferUsed` is the sum across subscriptions; `bufferSize` is the capacity per characteristic.
---The UUID keys are lowercase; both tables are empty after disconnecting.
---HID ports return `status`, `portName`, `path`, `bufferSize` and `bufferUsed`. While open, device information
---includes `vendorId`, `productId`, `usagePage`, `usage`, `interfaceNumber`, and, when available,
---`inputReportByteLength`, `outputReportByteLength`, and `featureReportByteLength`.
---@return table<string, any> information
function port:info() end

---
---Opens or starts this port.
---
---Single-buffer byte ports clear old receive data before a fresh open.
---Calling open again on an already active port does not clear data.
---
---A Vision port waits up to 30 seconds for its first valid frame. Its `source`
---is a screen name, local camera name, or HTTP(S) media stream URL (such as an MJPEG camera).
---Recognition runs in the background and may finish after open returns.
---A Bluetooth LE port first matches existing scan results, paired devices, or connected devices.
---Otherwise, it scans for up to 5 seconds and stops as soon as the configured device is found.
---It then connects synchronously and caches the Service/Characteristic capabilities and Descriptor UUIDs for `info()`.
---It does not explicitly request pairing or subscribe to notifications.
---Use `subscribe` explicitly to start receiving Notify or Indicate updates.
---HID opens the configured collection by its exact path and buffers incoming Input Reports.
---
---@return nil
function port:open() end

---
---Closes or stops this port.
---
---Serial, HID, UDP, TCP/SSL clients and WebSocket clients preserve bytes already
---held in the receive buffer after closing or disconnecting. These bytes remain
---readable and peekable until consumed, explicitly cleared, or a fresh open.
---Server ports keep their existing behavior and discard disconnected peer buffers.
---Closing a Vision port stops capture and discards its cached frame and recognition results.
---Bluetooth LE releases its GATT connection without removing the system pairing.
---All Bluetooth LE subscriptions and their buffered data are discarded. Subscribe again after reconnecting.
---
---@return nil
function port:close() end

---
---Discards data currently held in this port's receive buffer.
---
---For a server port, the receive buffers of all connected peers are cleared.
---For Vision, discard cached recognition results without stopping capture.
---For Bluetooth LE, every subscribed characteristic's buffer is cleared without ending its subscription.
---
---@return nil
function port:clear() end

---
---Keep other threads from interleaving I/O on this port across multiple calls.
---Use `local tx <close> = port:transaction()` to release the lock on scope exit,
---including an early return or error. This does not undo writes or prevent closing the port.
---Do not yield or wait for another thread that needs the same port while holding the lock.
---
---[Common I/O demo](../demo/port/common.lua)
---
---@return PortTransaction
function port:transaction() end

---
---Register one receive callback on this handle. Pass another function to replace it
---or nil to stop listening. Closing and reopening the port keeps the listener.
---Callbacks run in this interpreter's event loop. Call Thread.exec() in a script;
---a worker already runs its own loop. Returning from a callback does not quit the loop.
---
---A notification does not consume data or guarantee a complete message. Read the
---buffer inside the callback; an earlier read may already have drained it.
---Servers pass peerIp. Bluetooth LE passes serviceUuid and characteristicUuid
---for subscribed updates. Other ports pass no arguments.
---
---[TCP server demo](../demo/port/tcpServer.lua)
---
---@param callback (fun())|(fun(peerIp: string))|(fun(serviceUuid: string, characteristicUuid: string))|nil
function port:listen(callback) end

---
---Writes binary-safe data as supplied. Include any line endings or checksums in the data.
---
---TCP and SSL servers use `write(data, peerIp?)`. Omitting `peerIp` broadcasts
---to all connected peers. Other byte-stream port types ignore `peerIp`.
---
---WebSocket writes default to binary. Use the messageType overload to send text.
---Bluetooth LE requires the characteristic or descriptor write overload instead.
---HID sends one Output Report per call. Include the Report ID as the first byte
---(zero for unnumbered reports). The total length must not exceed `info().outputReportByteLength`.
---A successful write does not confirm that the receiving application processed it.
---
---Vision ports are read-only. Use `read()` to obtain JPEG bytes.
---
---[Common I/O demo](../demo/port/common.lua)
---
---@param data string Data to write.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return nil
function port:write(data, peerIp) end

---
---Sends one WebSocket message with an explicit type.
---
---Use 1 for valid UTF-8 text or 2 for binary. Binary preserves arbitrary byte values.
---For servers, omitting peerIp broadcasts to all peers; clients ignore it.
---Received text and binary share a byte buffer: message types and boundaries are discarded.
---
---[Client demo](../demo/port/websocketClient.lua) | [Server demo](../demo/port/websocketServer.lua)
---
---@param data string Message data.
---@param messageType WebSocketMessageType Outgoing message type.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return nil
function port:write(data, messageType, peerIp) end

---
---Writes one Bluetooth LE characteristic value.
---
---Use mode 1 for Write Request or 2 for Write Command. The connected device must
---expose the characteristic under that service and support the selected capability.
---Data is sent unchanged, without automatic splitting.
---Write Request waits for a GATT acknowledgement, not an application reply.
---Write Command does not confirm receipt. UUIDs follow the explicit read overload's rules.
---Invalid arguments and device errors raise a Lua error.
---
---[Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---
---@param data string Raw value defined by the device's protocol.
---@param mode BluetoothLeMode Write mode: 1 for Request or 2 for Command.
---@param serviceUuid uuid Service containing the characteristic.
---@param characteristicUuid uuid Characteristic to write.
---@return nil
function port:write(data, mode, serviceUuid, characteristicUuid) end

---
---Writes one Bluetooth LE descriptor value without a mode argument.
---
---The descriptor must belong to the selected characteristic. Its write permission
---is checked by the device, independently of the characteristic's capabilities.
---Data is sent unchanged. Read-only descriptors reject writes.
---Use subscribe/unsubscribe rather than writing CCCD (2902) to manage subscriptions.
---Invalid UUIDs, disconnected or non-BLE ports, and device errors raise a Lua error.
---
---[Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---
---@param data string Raw descriptor value.
---@param serviceUuid uuid Service containing the characteristic.
---@param characteristicUuid uuid Characteristic containing the descriptor.
---@param descriptorUuid uuid Descriptor to write.
---@return nil
function port:write(data, serviceUuid, characteristicUuid, descriptorUuid) end

---
---Subscribes to updates from one Bluetooth LE characteristic.
---
---All three arguments are required. `mode` must be 3 (Notify) or 4 (Indicate),
---and the characteristic must support that capability. UUIDs use the same rules as `read`.
---A separate buffer is allocated for this Service/Characteristic pair using the configured `bufferSize`.
---Callbacks append binary-safe bytes; notification boundaries are discarded, but different characteristics never share a buffer.
---The subscription call does not wait for the first update. Some devices require a documented write command before reporting data.
---Repeating the same subscription preserves its buffer. To change modes, unsubscribe first.
---Indicate confirmations are handled below Lua and do not wait for `read`.
---A failed subscription discards its new buffer. Each subscription uses the port's `overflowPolicy`.
---Close (0) unsubscribes only the affected characteristic. Both drop policies keep the subscription active.
---Invalid modes, UUIDs, unsupported capabilities, and device errors raise a Lua error.
---
---@param mode BluetoothLeMode Subscription mode: 3 for Notify or 4 for Indicate.
---@param serviceUuid uuid Service containing the characteristic.
---@param characteristicUuid uuid Characteristic to subscribe to.
---@return nil
function port:subscribe(mode, serviceUuid, characteristicUuid) end

---
---Ends one Bluetooth LE characteristic's subscription and discards its buffer.
---
---Other characteristics are unaffected. Repeating this call for a known, unsubscribed
---characteristic while connected does nothing. A waiting buffer read returns an empty
---string when its subscription ends; late callbacks are ignored.
---The local buffer is discarded even if the device reports an unsubscribe error.
---Invalid UUIDs, unknown characteristics, disconnected ports, non-BLE ports, and device errors raise a Lua error.
---
---@param serviceUuid uuid Service containing the characteristic.
---@param characteristicUuid uuid Characteristic to unsubscribe from.
---@return nil
function port:unsubscribe(serviceUuid, characteristicUuid) end

---
---Reads data from this port's receive buffer.
---
---For byte-buffered ports, a positive `length` waits for exactly that many bytes.
---A zero or omitted `length` drains all currently buffered bytes. If the buffer
---is empty, it waits until any bytes arrive or the timeout expires. An expired
---timeout returns an empty string if the read cannot be satisfied. The default
---timeout is zero, so `read()` does not wait.
---
---On the single-buffer byte ports described by `close`, cached data remains
---readable after the transport closes. If the requested length cannot be satisfied,
---return an empty string immediately without consuming the tail. Use `read(0)`
---to retrieve a tail shorter than the requested length.
---
---For TCP, SSL, and WebSocket server ports, omitting `peerIp` selects one
---unspecified connected peer.
---HID concatenates Input Reports in arrival order. Numbered reports include the
---Report ID; unnumbered reports have no leading ID byte. Reads may split or combine reports.
---
---Vision ignores `length` and returns `results, frame`. Results contain one entry
---per ROI, or one for the full image if no ROIs are configured. With zero timeout,
---read the latest results without consuming them. Otherwise wait for the next
---recognition to finish. Before the first result or on timeout the array is empty.
---The JPEG always comes from the latest capture and may be newer than the results.
---
---Bluetooth LE requires either the explicit UUID read or subscription-buffer overload.
---
---[Common I/O demo](../demo/port/common.lua) | [Vision demo](../demo/port/vision.lua)
---
---@param length? integer (default: 0) Number of bytes to read.
---@param timeout? integer (default: 0) Wait timeout in milliseconds: `0` returns immediately, a positive value waits up to that duration, and `-1` waits indefinitely.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return string|VisionResult[] data
---@return string? frame Vision only: full-frame JPEG bytes, or an empty string if unavailable.
function port:read(length, timeout, peerIp) end

---
---Reads a Bluetooth LE characteristic or descriptor directly.
---
---UUIDs accept 4 or 8 hexadecimal digits, expanded using the Bluetooth Base UUID,
---or full 128-bit UUIDs. Uppercase and surrounding braces on full UUIDs are accepted;
---the all-zero 128-bit UUID is rejected. Do not include a 0x prefix.
---The device must be connected, and the characteristic must belong to the service.
---Without descriptorUuid, the characteristic must support Read. Passing a descriptor
---instead checks its membership; the device checks its independent read permission.
---Omitting descriptorUuid or passing nil selects the characteristic. An empty string is invalid.
---The result is binary-safe and does not consume or append to subscription buffers.
---The operation timeout is controlled by SimpleBLE and the operating system.
---Invalid UUIDs, unsupported operations, non-BLE ports and device errors raise a Lua error.
---
---[Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---
---@param serviceUuid uuid Service containing the characteristic.
---@param characteristicUuid uuid Characteristic to read, or containing the descriptor.
---@param descriptorUuid? uuid Descriptor to read; omit to read the characteristic.
---@return string data Raw characteristic or descriptor value.
function port:read(serviceUuid, characteristicUuid, descriptorUuid) end

---
---Reads one Bluetooth LE characteristic's subscription buffer.
---
---All four arguments are required. Positive length waits for exactly that many
---bytes; zero reads all available bytes, waiting for any bytes if empty.
---An unsatisfied read returns an empty string without consuming buffered bytes.
---Reads may split or combine updates; notification boundaries are not preserved.
---A known characteristic without a subscription returns an empty string immediately.
---Unsubscribe or disconnect interrupts a wait and discards that subscription's data.
---Unknown services/characteristics and reads started while disconnected raise a Lua error.
---
---[Bluetooth LE demo](../demo/port/bluetoothLe.lua)
---
---@param length integer Number of bytes to read, or 0 for available bytes.
---@param timeout integer Wait timeout in milliseconds: 0 is immediate, -1 waits indefinitely.
---@param serviceUuid uuid Service containing the subscribed characteristic.
---@param characteristicUuid uuid Subscribed characteristic to read.
---@return string data
function port:read(length, timeout, serviceUuid, characteristicUuid) end

---
---Peeks at data in this port's receive buffer without consuming it.
---
---The wait rules are the same as for `read`. A positive `length` waits for exactly
---that many bytes. A zero or omitted `length` returns all currently buffered bytes,
---waiting for any bytes only if the buffer is empty. An expired timeout returns
---an empty string if the peek cannot be satisfied. The default timeout is zero,
---so `peek()` does not wait. The returned string preserves all bytes, including null bytes.
---
---On single-buffer byte ports, cached data remains peekable after the transport
---closes. An incomplete request returns an empty string immediately without
---waiting or consuming buffered data.
---
---TCP, SSL, and WebSocket servers select one unspecified connected peer when
---`peerIp` is omitted. Use the same explicit `peerIp` for a peek and its later
---read. Other byte-buffered port types ignore `peerIp`. Vision ports do not
---support peeking and raise a Lua error.
---
---Peeking does not reserve data for a later read. Avoid independent consumers
---on the same connection.
---Bluetooth LE requires the subscription-buffer overload with both UUIDs.
---
---@param length? integer (default: 0) Number of bytes to peek at.
---@param timeout? integer (default: 0) Wait timeout in milliseconds: `0` returns immediately, a positive value waits up to that duration, and `-1` waits indefinitely.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return string data
function port:peek(length, timeout, peerIp) end

---
---Peeks at one Bluetooth LE subscription buffer without consuming data.
---
---Uses the same length, timeout and subscription rules as the UUID buffer read.
---This does not issue a direct GATT characteristic or descriptor read.
---
---@param length integer Number of bytes to peek at, or 0 for available bytes.
---@param timeout integer Wait timeout in milliseconds: 0 is immediate, -1 waits indefinitely.
---@param serviceUuid uuid Service containing the subscribed characteristic.
---@param characteristicUuid uuid Subscribed characteristic to peek at.
---@return string data
function port:peek(length, timeout, serviceUuid, characteristicUuid) end

---
---Reads through the first occurrence of a delimiter.
---
---The returned data includes the delimiter. If the delimiter is not found before
---the timeout expires, an empty string is returned.
---
---On single-buffer byte ports, complete buffered lines remain readable after
---the transport closes. If no delimiter is buffered, return an empty string
---immediately without consuming the tail. Use `read(0)` to retrieve that tail.
---
---For TCP, SSL, and WebSocket server ports, omitting `peerIp` selects one
---unspecified connected peer. Vision ports do not support delimiter reads.
---Bluetooth LE requires the subscription-buffer overload with both UUIDs.
---
---@param text? string (default: "\r\n") Delimiter to read through.
---@param timeout? integer (default: 0) Wait timeout in milliseconds: `0` returns immediately, a positive value waits up to that duration, and `-1` waits indefinitely.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return string data
function port:readUntil(text, timeout, peerIp) end

---
---Reads through a delimiter in one Bluetooth LE subscription buffer.
---
---Includes the delimiter. An unsatisfied read returns an empty string without
---consuming buffered bytes. Subscription requirements are the same as the UUID buffer read.
---
---@param text string Delimiter to read through.
---@param timeout integer Wait timeout in milliseconds: 0 is immediate, -1 waits indefinitely.
---@param serviceUuid uuid Service containing the subscribed characteristic.
---@param characteristicUuid uuid Subscribed characteristic to read.
---@return string data
function port:readUntil(text, timeout, serviceUuid, characteristicUuid) end

---
---Peeks through the first occurrence of a delimiter without consuming data.
---
---The returned string includes the delimiter and preserves all bytes, including
---null bytes. If the delimiter is not found before the timeout expires, an empty
---string is returned and the buffered data is preserved. An empty delimiter
---returns an empty string immediately.
---
---On single-buffer byte ports, complete buffered lines remain peekable after
---the transport closes. If no delimiter is buffered, return an empty string
---immediately without waiting or consuming the tail.
---
---TCP, SSL, and WebSocket servers select one unspecified connected peer when
---`peerIp` is omitted. Use the same explicit `peerIp` for a peek and its later
---read. Other byte-buffered port types ignore `peerIp`. Vision ports do not
---support peeking and raise a Lua error.
---
---Peeking does not reserve data for a later read.
---Avoid independent consumers on the same connection.
---Bluetooth LE requires the subscription-buffer overload with both UUIDs.
---
---@param text? string (default: "\r\n") Delimiter to peek through.
---@param timeout? integer (default: 0) Wait timeout in milliseconds: `0` returns immediately, a positive value waits up to that duration, and `-1` waits indefinitely.
---@param peerIp? string Server peer identifier in `address:port` form.
---@return string data
function port:peekUntil(text, timeout, peerIp) end

---
---Peeks through a delimiter in one Bluetooth LE subscription buffer.
---
---Follows the same subscription and timeout rules as the UUID readUntil overload,
---but never consumes bytes. An empty delimiter returns an empty string immediately.
---
---@param text string Delimiter to peek through.
---@param timeout integer Wait timeout in milliseconds: 0 is immediate, -1 waits indefinitely.
---@param serviceUuid uuid Service containing the subscribed characteristic.
---@param characteristicUuid uuid Subscribed characteristic to peek at.
---@return string data
function port:peekUntil(text, timeout, serviceUuid, characteristicUuid) end
