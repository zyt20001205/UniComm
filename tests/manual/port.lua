-- Run in UniComm. Only the loopback address is used. Change PORT if it is busy.
local HOST, PORT = "127.0.0.1", 45678
local SERVER, CLIENT = "RingBuffer Server", "RingBuffer Client"
local CLOSE, DROP_NEWEST, DROP_OLDEST = 0, 1, 2
local FULL = "0123456789ABCDEF"
local SIZE, TIMEOUT = #FULL, 2000
local server, client, peerIp
local passed, failed = 0, 0

local function log(color, tag, message)
    print(("\27[%dm[%s]\27[0m %s"):format(color, tag, message))
end

local function expect(actual, expected)
    if actual ~= expected then
        error(("expected %q, got %q"):format(expected, actual), 2)
    end
end

local function waitFor(condition, message)
    for _ = 1, TIMEOUT / 10 do
        if condition() then return end
        Thread.sleep(10)
    end
    error(message, 2)
end

local function connect()
    client:open()
    local port = client:info().localPort
    waitFor(function()
        local peer = server:info().peer1
        if not peer or peer.peerPort ~= port then return false end
        peerIp = peer.peerIp
        return true
    end, "server did not accept the client")
end

local function test(name, fn)
    local ok, err = pcall(function()
        connect()
        server:clear()
        client:clear()
        fn()
    end)
    if ok then
        passed = passed + 1
        log(32, "PASS", name)
    else
        failed = failed + 1
        log(31, "FAIL", name .. ": " .. tostring(err))
        -- Do not let late bytes from a failed case enter the next one.
        client:close()
    end
end

-- Confirm arrival before testing nonblocking reads. TCP writes can split or coalesce.
local function fill(data)
    server:write(data, peerIp)
    expect(client:peek(#data, TIMEOUT), data)
    expect(client:info().bufferUsed, #data)
end

local function pendingRead(delimiter)
    local ready = Channel.new()
    local task = Task.run(function(name, signal, text)
        local port = Port.get(name)
        signal:write(true)
        return port:readUntil(text, 5000)
    end, CLIENT, ready, delimiter)
    assert(ready:read(TIMEOUT), "reader did not start")
    Thread.sleep(50)
    assert(not task:done(), "readUntil returned before the trigger")
    return task
end

local function run()
    server = Port.create({
        portType = Port.Type.TcpServer, portName = SERVER,
        localHost = HOST, localPort = PORT, logFormat = "hex",
        bufferSize = SIZE, overflowPolicy = CLOSE,
    })
    server:open()
    local config = {
        portType = Port.Type.TcpClient, portName = CLIENT,
        remoteHost = HOST, remotePort = PORT, logFormat = "hex",
        bufferSize = SIZE, overflowPolicy = DROP_OLDEST,
    }
    client = Port.create(config)

    test("binary and UTF-8 round trip", function()
        local data = "\0\1\255" .. utf8.char(0x4E2D, 0x6587) .. "\0"
        client:write(data)
        expect(server:peek(#data, TIMEOUT, peerIp), data)
        expect(server:info().peer1.used, #data)
        server:write(server:read(#data, TIMEOUT, peerIp), peerIp)
        expect(client:read(#data, TIMEOUT), data)
        expect(server:info().peer1.used, 0)
    end)

    test("peek, fixed length and drain", function()
        fill("abcdef")
        expect(client:peek(3), "abc")
        expect(client:peek(), "abcdef")
        expect(client:read(3), "abc")
        expect(client:info().bufferUsed, 3)
        expect(client:read(0), "def")
        expect(client:read(), "")
    end)

    test("short read times out without consuming", function()
        fill("abc")
        expect(client:read(4, 50), "")
        expect(client:peek(4, 0), "")
        server:write("d", peerIp)
        expect(client:read(4, TIMEOUT), "abcd")
    end)

    test("partial delimiter and consecutive lines", function()
        fill("one\r")
        expect(client:readUntil("\r\n", 50), "")
        expect(client:peekUntil("\r\n"), "")
        expect(client:peek(), "one\r")
        server:write("\ntwo\r\ntail", peerIp)
        expect(client:peek(14, TIMEOUT), "one\r\ntwo\r\ntail")
        expect(client:peekUntil(), "one\r\n")
        expect(client:readUntil(), "one\r\n")
        expect(client:readUntil(), "two\r\n")
        expect(client:read(), "tail")
    end)

    test("overlapping delimiter prefixes and null bytes", function()
        fill("aaab\0end")
        expect(client:peekUntil("aab\0"), "aaab\0")
        expect(client:readUntil("aab\0"), "aaab\0")
        expect(client:read(), "end")
    end)

    test("wrap at capacity without overflow", function()
        fill(FULL)
        expect(client:read(5), "01234")
        server:write("ghijk", peerIp)
        expect(client:read(SIZE, TIMEOUT), "56789ABCDEFghijk")
    end)

    test("CRLF across the physical end of the ring", function()
        fill(FULL:sub(1, -2) .. "\r")
        expect(client:read(SIZE - 2), FULL:sub(1, -3))
        server:write("\nnext", peerIp)
        expect(client:peekUntil("\r\n", TIMEOUT), "E\r\n")
        expect(client:readUntil(), "E\r\n")
        expect(client:read(4, TIMEOUT), "next")
    end)

    test("invalid arguments preserve buffered bytes", function()
        fill("abc")
        expect(client:read(-1), "")
        expect(client:read(SIZE + 1), "")
        expect(client:readUntil(""), "")
        expect(client:peekUntil(FULL .. "!"), "")
        expect(client:read(1, -2), "")
        expect(client:peek(1, -2), "")
        expect(client:readUntil("b", -2), "")
        expect(client:peekUntil("b", -2), "")
        expect(client:read(), "abc")
    end)

    test("clear and reuse both buffers", function()
        fill("old")
        client:write("old")
        expect(server:peek(3, TIMEOUT, peerIp), "old")
        client:clear()
        server:clear()
        expect(client:info().bufferUsed, 0)
        expect(server:info().peer1.used, 0)
        client:write("new")
        expect(server:read(3, TIMEOUT, peerIp), "new")
        fill("new")
    end)

    test("DropOldest keeps the latest bytes", function()
        fill(FULL)
        server:write("xyz", peerIp)
        expect(client:readUntil("xyz", TIMEOUT), FULL:sub(4) .. "xyz")
    end)

    test("overwrite wakes readUntil with unchanged buffer usage", function()
        fill(FULL:sub(1, -2) .. "\r")
        local task = pendingRead("\r\n")
        server:write("\n", peerIp)
        waitFor(function() return task:done() end, "overwrite did not wake the reader")
        expect(task:result(), FULL:sub(2, -2) .. "\r\n")
        expect(client:info().bufferUsed, 0)
    end)

    test("close wakes readUntil", function()
        fill("partial")
        local task = pendingRead("\r\n")
        client:close()
        waitFor(function() return task:done() end, "close did not wake the reader")
        expect(task:result(), "")
        expect(client:read(), "partial")
    end)

    test("close retains bytes and reopen discards them", function()
        fill("old\r\ntail")
        client:close()
        expect(client:peekUntil(), "old\r\n")
        expect(client:readUntil(), "old\r\n")
        expect(client:peek(), "tail")
        connect()
        expect(client:info().bufferUsed, 0)
        fill("new")
    end)

    test("Close drops the overflowing peer, not the listener", function()
        client:write(FULL)
        expect(server:peek(SIZE, TIMEOUT, peerIp), FULL)
        client:write("!")
        waitFor(function() return client:info().status == "unconnected" and not server:info().peer1 end,
            "overflow did not disconnect the peer")
        expect(server:info().status, "opened")
        connect()
        expect(server:info().peer1.used, 0)
    end)

    -- Overflow policy belongs to the port configuration, not to the connection.
    client:close()
    Port.remove(CLIENT)
    client = nil
    config.overflowPolicy = DROP_NEWEST
    client = Port.create(config)
    test("DropNewest preserves the full buffer and connection", function()
        fill(FULL)
        server:write("!", peerIp)
        expect(client:peekUntil("!", 100), "")
        expect(client:read(), FULL)
        server:write("ok", peerIp)
        expect(client:read(2, TIMEOUT), "ok")
    end)
end

local function cleanup(port, name)
    if not port then return end
    local closed, closeError = pcall(function() port:close() end)
    local removed, removeError = pcall(Port.remove, name)
    local ok, err = pcall(function()
        assert(closed, closeError)
        assert(removed, removeError)
        for _, existing in ipairs(Port.list()) do
            assert(existing ~= name, name .. " still exists")
        end
    end)
    if not ok then failed = failed + 1 end
    log(ok and 36 or 31, "CLEANUP", ok and name or tostring(err))
end

local ok, err = xpcall(run, debug.traceback)
if not ok then
    failed = failed + 1
    log(31, "FAIL", tostring(err))
end
cleanup(client, CLIENT)
cleanup(server, SERVER)
log(failed == 0 and 32 or 31, "SUMMARY", ("%d passed, %d failed"):format(passed, failed))
assert(failed == 0, "Port regression failed")
