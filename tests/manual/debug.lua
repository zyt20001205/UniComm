-- Set breakpoints on the two lines marked below, then run this file in Debug mode.
-- Both workers stop at the same source line with different call stacks.
-- Inspect name and depth in the worker frames to tell the two threads apart.

local function startWorker(name, depth)
    Task.run(function()
        local function readSample()
            local reading = 20
            return reading * 2  -- Breakpoint 1: inspect reading and count the collect frames.
        end

        local function collect(remaining)
            if remaining == 0 then
                local sample = readSample()
                return sample
            end

            -- Add after the recursive call so each level stays on the stack.
            local sample = collect(remaining - 1)
            return sample + 1
        end

        local result = collect(depth)
        print(name, result)
    end)
end

startWorker("shallow", 0)
startWorker("deep", 4)
print("Main finished")  -- Breakpoint 2: switch between all three threads before resuming.
