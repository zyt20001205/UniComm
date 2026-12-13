-- Keep the calibration in one worker and reuse it across readings.
local worker <close> = Thread.start()
print("Calibration worker", worker:id())

worker:invoke(function(offset)
    TemperatureOffset = offset -- A global in the worker, not the main script.
end, -0.4):result()

local function calibrate(value)
    return value + TemperatureOffset
end

local first = worker:invoke(calibrate, 23.5)
local second = worker:invoke(calibrate, 24.0)
print("Calibrated", first:result(), second:result())
-- The <close> variable requests a stop when this script returns.
