local readings = { 22.4, 23.0, 22.7 }

-- Pass the batch as an argument. The function also captures the sensor name.
local sensor = "Room"
local function summarize(batch)
    local total = 0
    for _, value in ipairs(batch) do
        total = total + value
    end
    return { name = sensor, count = #batch, average = total / #batch }
end

local task = Task.run(summarize, readings)
readings = { 23.1 }

-- done() never waits. result() waits only if the task is still running.
if not task:done() then print("Waiting for the summary...") end
local summary = task:result()
print(summary.name, "previous batch", summary.count, summary.average)
print("New batch", #readings)
