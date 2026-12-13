-- Stream new readings to a worker instead of copying a whole batch at launch.
local samples = Channel.new(4)
local monitor = Task.run(function()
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

-- Send a function to the thread that owns the reading.
local jobs = Channel.new()
local logger = Task.run(function()
    local temperature = 23
    jobs:listen(function(job)
        job(temperature)
    end)
end)

local offset = 2
local function showAdjusted(raw)
    print("Adjusted temperature", raw + offset)
end

jobs:write(showAdjusted) -- The logger supplies 23 and prints 25.
jobs:close()
logger:result()

---

-- Let the main script handle incoming temperatures without a blocking read loop.
local temperatures = Channel.new()
temperatures:listen(function(value)
    print("Temperature", value)
end)

Task.run(function()
    for _, value in ipairs({ 22.4, 23.0, 22.7 }) do
        Thread.sleep(500)
        temperatures:write(value)
    end
    temperatures:close() -- The listener ends after the last reading.
end)
