-- Choose the deviceName of your serial device. The logical portName is independent.
for _, device in ipairs(Port.enumerate(Port.Type.SerialPort)) do
    print(device.deviceName, device.name)
end

-- Replace COM4 with the chosen deviceName.
local serial = Port.create({
    portType = Port.Type.SerialPort,
    portName = "Serial Port",
    deviceName = "COM4",
    baudRate = 115200,
    logFormat = "utf-8",
})

serial:open()
print(serial:info())

-- Replace the line with a request defined by your device's protocol.
serial:write("Hello from UniComm\r\n")
print(serial:readUntil("\r\n", 1000))
serial:close()

-- To reuse this saved configuration on a later run:
-- local serial = Port.get("Serial Port")
