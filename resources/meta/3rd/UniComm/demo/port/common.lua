-- Configure an echo-capable serial, UDP, TCP/SSL client or WebSocket client
-- named "Echo" before running.
print("Configured ports:", Port.list())
local port = Port.get("Echo")
port:open()
print(port:info())

-- Keep the request and its echo together while sharing the port with other threads.
do
    local _ <close> = port:transaction()
    port:clear()
    port:write("Hello from UniComm\r\n")

    -- Peek leaves the line in the buffer. Read consumes it, including the delimiter.
    print("Preview:", port:peekUntil("\r\n", 1000))
    print("Received:", port:readUntil("\r\n", 1000))
end

-- A positive length waits for that many bytes; zero reads whatever is available.
-- An unsatisfied read returns an empty string after the timeout.
-- local data = port:read(8, 1000)
-- local available = port:read(0, 1000)
-- local preview = port:peek(0, 1000)

port:close()

-- Closing keeps the configuration. Remove only ports you no longer need:
-- Port.remove("Echo")
