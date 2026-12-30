# Verify a serial LED command

> Here is my ESP32 firmware protocol. Can you check the LED and turn it on if needed?

This **illustrative firmware** defines its own text commands. ESP32 boards have no universal LED command. Replace this contract with the user's documented bytes, timing and responses. Never probe an unknown board with these strings.

| Request | Expected response | Meaning |
| --- | --- | --- |
| `LED?\r\n` | `LED=0\r\n` or `LED=1\r\n` | Read the reported LED state |
| `LED=1\r\n` | `OK\r\n` | Accept a request to turn the LED on |

The example firmware is ready when the port opens, sends no unsolicited lines and supports immediate readback. If opening resets the board, follow its documented startup sequence instead.

1. Read `api_get` for `port` and `demo_get` for `port/common`. Match a dedicated, closed serial port named `Board` to the confirmed device. The example uses 115200 baud, 8N1 and `txSuffix = "null"` because Lua supplies CRLF. Confirm the suffix in the port settings.
2. For a status check, get approval to open the selected port and send one query. Leave `allowSet` false. To fulfill an approved request to turn it on, set it true only if authorization covers the initial query, at most one set command and a follow-up query. The LED may stay on.
3. Run the adapted Lua once. The one-second deadline applies to each line.

```lua
local allowSet = false
local port = Port.get("Board")
assert(port:info().status == "closed", "Board must be idle")

local function exchange(command)
    port:write(command .. "\r\n")
    local line = port:readUntil("\r\n", 1000)
    assert(line ~= "", "No complete reply to " .. command)
    print("Reply", string.format("%q", line))
    return line
end

local function readLed()
    local line = exchange("LED?")
    assert(line == "LED=0\r\n" or line == "LED=1\r\n", "Unexpected LED reply")
    return line == "LED=1\r\n"
end

port:open()
local ok, err = pcall(function()
    local on = readLed()
    print("Initial LED", on)
    if allowSet and not on then
        assert(exchange("LED=1") == "OK\r\n", "Set command not acknowledged")
        assert(readLed(), "Device still reports LED off")
        print("Device reports LED on after set")
    end
end)
port:close()
if not ok then error(err) end
```

For an initially off LED, an authorized change should produce `LED=0`, `OK`, then `LED=1`. If it is already on, skip the write. A missing final line leaves the result unverified even after `OK`. Do not resend the set command. Ask the owner to observe the LED if physical illumination matters.
