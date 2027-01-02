-- Standalone UniComm regression. Both endpoints are local; no external service is used.
local HOST, PORT = "127.0.0.1", 45679
local SERVER, CLIENT = "Modbus Server", "Modbus Client"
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

-- The same PDU vectors run over all three wire formats. RTU and ASCII use
-- transparent TCP transport, not a Modbus TCP gateway.
local function frame(mode, pdu, unit)
    local hex = ("%02X"):format(unit or 0x11) .. pdu
    local data = hex:gsub("..", function(pair) return string.char(tonumber(pair, 16)) end)
    if mode == "TCP" then
        return string.pack(">I2I2I2", 0x1234, 0, #data) .. data
    elseif mode == "ASCII" then
        local sum = 0
        for i = 1, #data do sum = sum + data:byte(i) end
        return (":%s%02X\r\n"):format(hex, (-sum) & 0xFF)
    end
    local crc = 0xFFFF
    for i = 1, #data do
        crc = crc ~ data:byte(i)
        for _ = 1, 8 do
            crc = (crc >> 1) ~ ((crc & 1) == 1 and 0xA001 or 0)
        end
    end
    return data .. string.pack("<I2", crc)
end

local function reply(peer, request, response, split)
    local port = Port.get(SERVER)
    local received = port:read(#request, TIMEOUT, peer)
    if split then
        port:write(response:sub(1, split), peer)
        Thread.sleep(30)
        port:write(response:sub(split + 1), peer)
    else
        port:write(response, peer)
    end
    return received
end

local function newClient(mode)
    if mode == "TCP" then return ModbusTcp.new(CLIENT, 0x1234, 0x11, TIMEOUT) end
    if mode == "RTU" then return ModbusRtu.new(CLIENT, 0x11, TIMEOUT) end
    return ModbusAscii.new(CLIENT, 0x11, TIMEOUT)
end

local function suite(worker, mode)
    log(36, "GROUP", "Modbus " .. mode)
    local function exchange(name, request, response, call, failure, split)
        test(mode .. " " .. name, function()
            local peer = connect()
            local api = newClient(mode)
            local tx = frame(mode, request)
            local task = worker:invoke(reply, peer, tx, response, split)
            local ok, err = pcall(call, api)
            expect(task:result(), tx)
            if failure then
                assert(not ok and tostring(err):find(failure, 1, true), "expected " .. failure .. ", got " .. tostring(err))
                client:clear()
            else
                assert(ok, err)
            end
            expect(server:info().peer1.used, 0)
        end)
    end

    local function normal(name, request, response, call)
        exchange(name, request, frame(mode, response), call)
    end

    local bits = {true, false, true, false, false, true, false, true, false, true}
    normal("01 readCoils", "010013000A", "0102A502", function(api)
        local values = api:readCoils(0x13, 10)
        expect(#values, #bits)
        for i, bit in ipairs(bits) do expect(values[i], bit) end
    end)
    normal("02 readDiscreteInputs", "0200210003", "020106", function(api)
        local values = api:readDiscreteInputs(0x21, 3)
        expect(#values, 3)
        expect(values[1], false)
        expect(values[2], true)
        expect(values[3], true)
    end)
    local request = "0301000002"
    local function read(api)
        return api:readHoldingRegisters(0x100, 2)
    end
    local function checkRegisters(api)
        expect(read(api), "\x12\x34\x00\xFF")
    end
    normal("03 readHoldingRegisters", request, "0304123400FF", checkRegisters)
    normal("04 readInputRegisters", "0400100001", "0402ABCD", function(api)
        expect(api:readInputRegisters(0x10, 1), "\xAB\xCD")
    end)
    normal("05 writeSingleCoil", "050011FF00", "050011FF00", function(api)
        api:writeSingleCoil(0x11, true)
    end)
    normal("06 writeSingleRegister", "060012ABCD", "060012ABCD", function(api)
        api:writeSingleRegister(0x12, "ABCD")
    end)
    normal("0F writeMultipleCoils", "0F0013000A02A502", "0F0013000A", function(api)
        api:writeMultipleCoils(0x13, bits)
    end)
    normal("10 writeMultipleRegisters", "100100000204123400FF", "1001000002", function(api)
        api:writeMultipleRegisters(0x100, "123400FF")
    end)

    local response = frame(mode, "0304123400FF")
    local split = mode == "TCP" and 6 or mode == "RTU" and 2 or #response - 1
    exchange("split response", request, response, checkRegisters, nil, split)
    exchange("exception response", request, frame(mode, "8302"), read, "modbus exception(2)")
    exchange("wrong unit", request, frame(mode, "0304123400FF", 0x12), read,
        mode == "TCP" and "unit id inconsistent" or "slave address inconsistent")
    exchange("wrong function", request, frame(mode, "0404123400FF"), read, "function code inconsistent")
    exchange("wrong register count", request, frame(mode, "03021234"), read, "byte count inconsistent")
    if mode == "TCP" then
        exchange("wrong transaction ID", request, "\0\1" .. response:sub(3), read, "transaction id inconsistent")
        exchange("invalid length", request, response:sub(1, 4) .. "\0\1", read, "invalid modbus tcp length")
    elseif mode == "RTU" then
        local bad = response:sub(1, -2) .. string.char(response:byte(-1) ~ 1)
        exchange("bad CRC", request, bad, read, "checksum error")
    else
        local bad = response:sub(1, -5) .. ("%02X\r\n"):format(tonumber(response:sub(-4, -3), 16) ~ 1)
        exchange("bad LRC", request, bad, read, "checksum error")
    end
    exchange("incomplete response times out", request, response:sub(1, -2), read, "read timeout")

    test(mode .. " simultaneous requests stay paired with their replies", function()
        local peer = connect()
        local other <close> = Thread.start()
        local ready, start = Channel.new(), Channel.new()
        -- Create both handles before contention so the test covers request(), not open().
        local second = other:invoke(function()
            local api = newClient(mode)
            ready:write(true)
            assert(start:read(TIMEOUT), "second request not started")
            ready:write(true)
            return api:readHoldingRegisters(0x102, 1)
        end)
        assert(ready:read(TIMEOUT), "second client not ready")
        local first = worker:invoke(function() return read(newClient(mode)) end)
        local tx = frame(mode, request)
        expect(server:read(#tx, TIMEOUT, peer), tx)
        start:write(true)
        assert(ready:read(TIMEOUT), "second client did not start")
        expect(server:peek(1, 100, peer), "")
        server:write(response, peer)
        expect(first:result(), "\x12\x34\x00\xFF")
        expect(server:read(#tx, TIMEOUT, peer), frame(mode, "0301020001"))
        server:write(frame(mode, "0302ABCD"), peer)
        expect(second:result(), "\xAB\xCD")
    end)
end

local function run()
    server = Port.create({
        portType = Port.Type.TcpServer, portName = SERVER,
        localHost = HOST, localPort = PORT, logFormat = "hex",
        bufferSize = 65536, overflowPolicy = 0,
    })
    server:open()
    client = Port.create({
        portType = Port.Type.TcpClient, portName = CLIENT,
        remoteHost = HOST, remotePort = PORT, logFormat = "hex",
        bufferSize = 65536, overflowPolicy = 0,
    })
    local worker <close> = Thread.start()
    for _, mode in ipairs({"TCP", "RTU", "ASCII"}) do suite(worker, mode) end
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
assert(failed == 0, "Modbus regression failed")
