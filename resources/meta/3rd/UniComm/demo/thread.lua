local readings = { 22.4, 23.0, 22.7 }

-- Summarize the previous batch while the main script starts a new one.
local function summarize()
    local total = 0
    for _, value in ipairs(readings) do
        total = total + value
    end
    return { count = #readings, average = total / #readings }
end

local task = thread.start(summarize)
print("Started", task:id())
readings = { 23.1 }

-- done() never waits. result() waits only if the task is still running.
if not task:done() then print("Waiting for the summary...") end
local summary = task:result()
print("Previous batch", summary.count, summary.average)
print("New batch", #readings)

---

-- An inline function works too. Stop requests do not wait for completion.
local repeating = thread.start(function()
    for index = 1, 10 do
        print("Background tick", index)
        thread.sleep(250)
    end
end)
thread.sleep(500)
repeating:stop()
