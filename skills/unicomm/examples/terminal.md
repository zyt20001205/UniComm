# Try UniComm without hardware

> Make a terminal panel for a simulated temperature sensor. Let me switch units.

Use `api_get` for `io`. This example uses the Lua thread's own terminal. The `key` package sends keystrokes to the focused desktop control, so it is unsuitable for reading the user's choice.

Start with the finite preview below. Send the code as `run_script.script` without the Markdown fences. It needs no ports, files or keyboard input.

```lua
local interactive = false
local samples = {21.5, 22.0, 22.5}
local unit = "C"

for index, celsius in ipairs(samples) do
    local value = unit == "C" and celsius or celsius * 9 / 5 + 32
    print(string.format("[SIM] %d/%d  %.1f %s", index, #samples, value, unit))
    if interactive and index < #samples then
        io.write("Enter = next, u = switch units, q = quit\n")
        io.flush()
        local choice = io.read("l")
        if not choice or choice == "q" then break end
        if choice == "u" then unit = unit == "C" and "F" or "C" end
    end
end
```

Check for three lines from `[SIM] 1/3  21.5 C` through `[SIM] 3/3  22.5 C` and an empty error stream.

For interactive use, save the script in a new workspace file such as `panel.lua` with `interactive = true`. Check diagnostics. Have the user run it in the UniComm terminal and enter `u` followed by Enter. The second line should show `71.6 F`. Enter `q` to exit. An unattended MCP call would wait for terminal input.

To use a real sensor later, replace the sample source with a separately verified reader and remove the simulation label only when displaying actual readings.
