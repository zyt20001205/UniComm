-- Keep the calibration in one worker and reuse it across readings.
local worker <close> = Thread.start()
print("Calibration worker", worker:id())

worker:invoke(function(offset)
    TemperatureOffset = offset -- A global in the worker, not the main script.
end, -0.4):result()

-- Both calls run on the same worker and use the offset set above.
local calibrate = worker:async(function(value)
    return value + TemperatureOffset
end)

local first = calibrate(23.5)
local second = calibrate(24.0)
print("Calibrated", first:result(), second:result())
-- The <close> variable requests a stop when this script returns.
