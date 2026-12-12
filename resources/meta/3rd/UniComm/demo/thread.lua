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

-- Stream new readings to a worker instead of copying a whole batch at launch.
local samples = thread.channel(4)
local monitor = thread.start(function()
    local peak = -math.huge
    while true do
        local sample = samples:read(-1) -- Wait for a sample or the end of the stream.
        if sample == nil then break end
        peak = math.max(peak, sample)
    end
    return peak
end)

for _, sample in ipairs({ 23.1, 23.6, 23.2 }) do
    samples:write(sample, -1) -- Wait for space rather than dropping a reading.
end
samples:close() -- The worker drains the queue before returning.
print("Peak temperature", monitor:result())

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

---

-- Let the main script handle incoming temperatures without a blocking read loop.
local temperatures = thread.channel()
temperatures:listen(function(value)
    print("Temperature", value)
end)

thread.start(function()
    for _, value in ipairs({ 22.4, 23.0, 22.7 }) do
        thread.sleep(500)
        temperatures:write(value)
    end
    temperatures:close() -- The listener ends after the last reading.
end)
