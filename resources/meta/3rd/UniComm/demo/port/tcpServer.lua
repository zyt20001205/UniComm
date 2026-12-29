-- List available addresses. This demo listens only on loopback.
for _, host in ipairs(Port.enumerate(Port.Type.TcpServer)) do
    print(host.localHost)
end

-- Run this script, then start port/tcpClient in another interpreter.
-- On later runs, use Port.get("TCP Server") to reuse the saved configuration.
local server = Port.create({
    portType = Port.Type.TcpServer,
    portName = "TCP Server",
    localHost = "127.0.0.1",
    localPort = 8000,
    logFormat = "utf-8",
})

-- Echo complete lines to the peer that sent them. Send "quit\r\n" to stop.
local count = 0
server:listen(function(peerIp)
    while true do
        local line = server:readUntil("\r\n", 0, peerIp)
        if line == "" then return end -- Leave a partial line in the buffer.
        if line == "quit\r\n" then
            Thread.quit()
            return
        end
        count = count + 1
        print(peerIp, line)
        server:write(line, peerIp)
    end
end)

server:open()
Thread.exec()
server:listen(nil)
server:close()
print("Lines echoed:", count)
