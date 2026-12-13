-- Pass the batch as an argument. The function also captures the sensor name.
local sensor = "Room"
local function summarize(batch)
    local total = 0
    for _, value in ipairs(batch) do
        total = total + value
    end
    return { name = sensor, count = #batch, average = total / #batch }
end

-- Run one batch immediately.
local first = Task.run(summarize, { 22.4, 23.0, 22.7 })

-- Prepare a reusable function. Each call starts a new thread.
local summarizeAsync = Task.async(summarize)
local second = summarizeAsync({ 23.1, 23.5 })
local third = summarizeAsync({ 23.8, 24.0 })

-- done() never waits. result() waits only if the task is still running.
for index, task in ipairs({ first, second, third }) do
    if not task:done() then print("Waiting for batch", index) end
    local summary = task:result()
    print(summary.name, index, summary.count, summary.average)
end
