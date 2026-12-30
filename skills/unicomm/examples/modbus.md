# Read one Modbus RTU temperature into a CSV file

> My simulator exposes a temperature register. Save one reading in the workspace.

Use this example map only with a matching simulator or confirmed instrument. The configured serial port `Meter` is dedicated to RTU and initially closed. Unit 1 exposes a holding register at **wire offset 0** (function 03). Its two bytes encode a big-endian signed integer in tenths of a degree Celsius.

1. Match the selected simulator endpoint and serial settings to `Port.get("Meter"):info()`. Verify the unit, register type, wire offset, scale and destination. A manual's printed register number may use a different base. Check the map before converting it.
2. Look up `modbusRtu` with `api_get` and `demo_get`. The full demo includes writes. Use only the read operation below. `ModbusRtu.new` opens the configured port. The RTU implementation handles the CRC.
3. Validate the decoder offline with `string.unpack(">i2", string.char(0x00, 0xEB))`. The first return value should be 235, or 23.5 degrees after scaling. Select a new CSV path in the workspace before polling. If the user requests an append, verify the existing header and adapt the export to add just the data row. Get approval for one query and the local export.

```lua
local name = "Meter"
local path = "temperature.csv"
local port = Port.get(name)
assert(port:info().status == "closed", "Meter must be idle")
local existing = io.open(path, "r")
if existing then
    existing:close()
    error("Choose a new CSV file before polling")
end

local meter = ModbusRtu.new(name, 1, 1000)
local ok, raw = pcall(function()
    return meter:readHoldingRegisters(0, 1)
end)
port:close()
if not ok then error(raw) end
assert(#raw == 2, "Expected exactly one register")

local counts = string.unpack(">i2", raw)
local row = string.format("%d,%.1f", counts, counts / 10)
print("Raw counts, Celsius", row)

local file <close> = assert(io.open(path, "a+"))
assert(file:seek("end") == 0, "Choose a new CSV file")
assert(file:write("raw_counts,temperature_c\n", row, "\n"))
assert(file:flush())
print("Saved", path)
```

Check the actual file in the UniComm workspace. For the example bytes, expect a header and one row `235,23.5`. A timeout or malformed register must not produce a fabricated zero. If a valid reading printed but the export failed, preserve that reading and fix the destination without polling again. Identify simulator results as simulated.
