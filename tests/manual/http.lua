-- Standalone UniComm regression. Both endpoints are local; no external service is used.
local HOST, PORT = "127.0.0.1", 45680
local SERVER, CLIENT = "HTTP Server", "HTTP Client"
local TIMEOUT = 1500
local server, client
local passed, failed = 0, 0

local function log(color, tag, message)
    print(("\27[%dm[%s]\27[0m %s"):format(color, tag, message))
end

local function expect(actual, expected)
    if actual ~= expected then
        error(("expected %q, got %q"):format(expected, actual), 2)
    end
end

local function connect()
    client:open()
    local port = client:info().localPort
    for _ = 1, TIMEOUT / 10 do
        local peer = server:info().peer1
        if peer and peer.peerPort == port then return peer.peerIp end
        Thread.sleep(10)
    end
    error("server did not accept the client")
end

local function test(name, fn)
    local ok, err = pcall(fn)
    if ok then
        passed = passed + 1
        log(32, "PASS", name)
    else
        failed = failed + 1
        log(31, "FAIL", name .. ": " .. tostring(err))
        client:close()
    end
end

local function reply(peer, response, split)
    local port = Port.get(SERVER)
    local header = port:readUntil("\r\n\r\n", TIMEOUT, peer)
    local length = tonumber(header:match("\r\nContent%-Length: (%d+)\r\n")) or 0
    local body = ""
    if length > 0 then
        local data = port:read(length, TIMEOUT, peer)
        assert(type(data) == "string")
        body = data
    end
    if split then
        port:write(response:sub(1, split), peer)
        Thread.sleep(30)
        port:write(response:sub(split + 1), peer)
    else
        port:write(response, peer)
    end
    return header .. body
end

local function suite(worker)
    local host = " HTTP/1.1\r\nHost: " .. HOST .. "\r\n"
    local get = "GET /data" .. host .. "\r\n"
    local okLine = "HTTP/1.1 200 OK\r\n"
    local chunked = okLine .. "Transfer-Encoding: chunked\r\n\r\n"
    local chunks = "3;ext=1\r\nA\0B\r\n2\r\nCD\r\n0\r\nX-End: yes\r\n\r\n"

    local function exchange(request, response, call, split)
        local peer = connect()
        local http = Http.new(CLIENT, TIMEOUT)
        local task = worker:invoke(reply, peer, response, split)
        local ok, result = pcall(call, http)
        expect(task:result(), request)
        if not ok then error(result) end
        return result
    end

    local function fetch(http)
        return http:request("GET", "/data")
    end

    log(36, "GROUP", "HTTP request")
    test("GET query, split header and binary body", function()
        local header = okLine .. "X-Value: abc\r\nContent-Length: 4\r\n\r\n"
        local res = exchange("GET /a?q=1" .. host .. "\r\n", header .. "A\0\xFFB", function(http)
            return http:request("GET", "/a?q=1")
        end, #header - 1)
        expect(res.version, "HTTP/1.1")
        expect(res.statusCode, 200)
        expect(res.reason, "OK")
        expect(res.header["x-value"], "abc")
        expect(res.body, "A\0\xFFB")
    end)

    test("POST sends exact bytes and ignores overrides of reserved headers", function()
        local body = "\0" .. utf8.char(0x4E2D) .. "\xFF"
        local request = "POST /upload" .. host .. "Content-Length: 5\r\nX-Test: ok\r\n\r\n" .. body
        local res = exchange(request, "HTTP/1.1 201 Created\r\nContent-Length: 0\r\n\r\n", function(http)
            return http:request("POST", "/upload", {
                Host = "ignored", ["Content-Length"] = "0", ["Transfer-Encoding"] = "chunked", ["X-Test"] = "ok",
            }, body)
        end)
        expect(res.statusCode, 201)
        expect(res.body, "")
    end)

    test("interim 100 and final 404 with body", function()
        local res = exchange(get, "HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 404 Not Found\r\nContent-Length: 3\r\n\r\n404", fetch)
        expect(res.statusCode, 404)
        expect(res.body, "404")
    end)

    test("HEAD ignores nonzero Content-Length", function()
        local res = exchange("HEAD /data" .. host .. "\r\n", okLine .. "Content-Length: 42\r\n\r\n", function(http)
            return http:request("HEAD", "/data")
        end)
        expect(res.body, "")
        expect(res.header["content-length"], "42")
    end)
    for _, code in ipairs({204, 304}) do
        test(code .. " has no body", function()
            local res = exchange(get, "HTTP/1.1 " .. code .. "\r\n\r\n", fetch)
            expect(res.statusCode, code)
            expect(res.body, "")
        end)
    end

    test("chunk extensions and trailers leave the connection reusable", function()
        local res = exchange(get, chunked .. chunks, fetch, #chunked + 11)
        expect(res.body, "A\0BCD")
        expect(client:info().bufferUsed, 0)
        local port = client:info().localPort
        expect(exchange(get, okLine .. "Content-Length: 2\r\n\r\nok", fetch).body, "ok")
        expect(client:info().localPort, port)
    end)

    log(36, "GROUP", "HTTP stream")
    test("stream delivers decoded fragments and response metadata", function()
        local parts = {}
        local res = exchange(get, chunked .. chunks, function(http)
            return http:stream("GET", "/data", function(data, meta)
                expect(meta.statusCode, 200)
                expect(meta.header["transfer-encoding"], "chunked")
                assert(#data > 0)
                parts[#parts + 1] = data
            end)
        end)
        expect(table.concat(parts), "A\0BCD")
        expect(res.body, "")
        expect(res.stopped, false)
        expect(client:info().status, "connected")
    end)

    test("early stop closes connection and skips remaining chunks", function()
        local parts = {}
        local res = exchange(get, chunked .. "1\r\na\r\n1\r\nb\r\n0\r\n\r\n", function(http)
            return http:stream("GET", "/data", function(data)
                parts[#parts + 1] = data
                return false
            end)
        end)
        expect(table.concat(parts), "a")
        expect(res.stopped, true)
        expect(client:info().status, "unconnected")
    end)

    local function rejected(name, response, message, call)
        test(name, function()
            local ok, err = pcall(exchange, get, response, call or fetch)
            assert(not ok and tostring(err):find(message, 1, true), "expected " .. message .. ", got " .. tostring(err))
            expect(client:info().status, "unconnected")
        end)
    end

    rejected("callback error propagates and closes connection", okLine .. "Content-Length: 1\r\n\r\nx",
        "stream probe", function(http)
            return http:stream("GET", "/data", function() error("stream probe") end)
        end)

    log(36, "GROUP", "HTTP errors")
    rejected("invalid status line", "broken\r\n\r\n", "invalid HTTP status line")
    rejected("unsupported upgrade", "HTTP/1.1 101 Switching Protocols\r\n\r\n", "HTTP protocol upgrade is not supported")
    rejected("negative body length", okLine .. "Content-Length: -1\r\n\r\n", "invalid HTTP content length")
    rejected("bad chunk size", chunked .. "ZZ\r\n", "invalid HTTP chunk size")
    rejected("bad chunk delimiter", chunked .. "1\r\nx!!", "invalid HTTP chunk delimiter")
    rejected("short body times out", okLine .. "Content-Length: 4\r\n\r\nabc", "read timeout")
end

local function run()
    server = Port.create({
        portType = Port.Type.TcpServer, portName = SERVER,
        localHost = HOST, localPort = PORT, logFormat = "utf-8",
        bufferSize = 65536, overflowPolicy = 0,
    })
    server:open()
    client = Port.create({
        portType = Port.Type.TcpClient, portName = CLIENT,
        remoteHost = HOST, remotePort = PORT, logFormat = "utf-8",
        bufferSize = 65536, overflowPolicy = 0,
    })
    local worker <close> = Thread.start()
    suite(worker)
end

local function cleanup(port, name)
    if not port then return end
    local closed, closeError = pcall(function() port:close() end)
    local removed, removeError = pcall(Port.remove, name)
    if not closed or not removed then
        failed = failed + 1
        log(31, "CLEANUP", tostring(closeError or removeError))
    else
        log(36, "CLEANUP", name)
    end
end

local ok, err = xpcall(run, debug.traceback)
if not ok then
    failed = failed + 1
    log(31, "FAIL", tostring(err))
end
cleanup(client, CLIENT)
cleanup(server, SERVER)
log(failed == 0 and 32 or 31, "SUMMARY", ("%d passed, %d failed"):format(passed, failed))
assert(failed == 0, "HTTP regression failed")
