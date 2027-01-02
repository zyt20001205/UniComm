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

local function testRingBuffer()
    log(36, "GROUP", "RingBuffer")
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
        local received = server:read(#data, TIMEOUT, peerIp)
        assert(type(received) == "string")
        server:write(received, peerIp)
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

local function testTransaction()
    log(36, "GROUP", "Transaction")
    test("nested transactions exclude a concurrent writer until outer scope exit", function()
        local ready = Channel.new()
        local worker <close> = Thread.start()
        local writer
        do
            local _ <close> = client:transaction()
            client:write("A")
            do
                local _ <close> = client:transaction()
                client:write("B")
            end
            writer = worker:invoke(function()
                local other = Port.get(CLIENT)
                ready:write(true)
                other:write("D")
            end)
            assert(ready:read(TIMEOUT), "writer did not start")
            expect(server:read(2, TIMEOUT, peerIp), "AB")
            expect(server:peek(1, 100, peerIp), "")
            assert(not writer:done(), "writer entered the transaction")
            client:write("C")
        end
        waitFor(function() return writer:done() end, "writer stayed blocked")
        writer:result()
        expect(server:read(2, TIMEOUT, peerIp), "CD")
    end)

    test("return and error release a shared transaction guard", function()
        local worker <close> = Thread.start()
        local function access(fail)
            local tx <close> = client:transaction()
            local _ <close> = tx
            if fail then error("transaction probe") end
            return true
        end
        for _, fail in ipairs({false, true}) do
            local ok, value = pcall(access, fail)
            expect(ok, not fail)
            if fail then assert(tostring(value):find("transaction probe", 1, true)) end
            local writer = worker:invoke(function() Port.get(CLIENT):write("x") end)
            waitFor(function() return writer:done() end, "transaction leaked")
            writer:result()
            expect(server:read(1, TIMEOUT, peerIp), "x")
        end
    end)

    test("nested access to a busy second port fails instead of waiting", function()
        local ready, release = Channel.new(), Channel.new()
        local worker <close> = Thread.start()
        local holder = worker:invoke(function()
            local _ <close> = Port.get(SERVER):transaction()
            ready:write(true)
            assert(release:read(TIMEOUT), "second port waited for the lock")
        end)
        assert(ready:read(TIMEOUT), "holder did not start")
        local _ <close> = client:transaction()
        local ok, err = pcall(function() server:clear() end)
        release:write(true)
        holder:result()
        assert(not ok and tostring(err):find("port is busy", 1, true), tostring(err))
    end)
end

local function testListen()
    log(36, "GROUP", "Listen")
    test("partial line stays buffered until the next notification", function()
        local events = Channel.new()
        local worker <close> = Thread.start()
        worker:invoke(function()
            local port = Port.get(CLIENT)
            port:listen(function()
                local line = port:readUntil("\n", 0)
                if line ~= "" then port:listen(nil) end
                events:write(line)
            end)
        end):result()
        server:write("a", peerIp)
        expect(events:read(TIMEOUT), "")
        expect(client:peek(), "a")
        expect(events:read(80), nil)
        server:write("\n", peerIp)
        expect(events:read(TIMEOUT), "a\n")
    end)

    test("server listener receives peer, replaces and removes itself", function()
        local events = Channel.new()
        local worker <close> = Thread.start()
        worker:invoke(function()
            local port = Port.get(SERVER)
            port:listen(function(peer)
                local data = port:read(1, 0, peer)
                assert(type(data) == "string")
                port:listen(function(nextPeer)
                    port:listen(nil)
                    local nextData = port:read(1, 0, nextPeer)
                    assert(type(nextData) == "string")
                    events:write(nextPeer .. ":second:" .. nextData)
                end)
                events:write(peer .. ":first:" .. data)
            end)
        end):result()
        client:write("a")
        expect(events:read(TIMEOUT), peerIp .. ":first:a")
        client:write("b")
        expect(events:read(TIMEOUT), peerIp .. ":second:b")
        client:write("c")
        expect(server:peek(1, TIMEOUT, peerIp), "c")
        expect(events:read(100), nil)
    end)

    test("listener survives close and reopen", function()
        local events = Channel.new()
        local worker <close> = Thread.start()
        worker:invoke(function()
            local port = Port.get(CLIENT)
            port:listen(function() events:write(port:read(1, 0)) end)
        end):result()
        server:write("1", peerIp)
        expect(events:read(TIMEOUT), "1")
        client:close()
        connect()
        server:write("2", peerIp)
        expect(events:read(TIMEOUT), "2")
    end)
end

local function run()
    testRingBuffer()
    testTransaction()
    testListen()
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
