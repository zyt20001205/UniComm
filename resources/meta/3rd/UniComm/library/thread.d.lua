---@meta

---
---Runs Lua functions in independent interpreter threads.
---
---[Thread demo](../demo/thread.lua)
---
thread = {}

---@class Task
local task = {}

---
---Get the thread identifier shown in the Threadpool panel.
---
---@return string threadId
function task:id() end

---
---Request a stop without waiting for the thread to finish.
---Calling this after the thread has finished has no effect.
---
function task:stop() end

---
---Starts a Lua function in a new thread with the caller's execution mode.
---Captured local variables are copied at launch. Captures can contain nil,
---booleans, numbers, strings, and acyclic tables without metatables.
---Table keys must be strings or integers.
---The new thread has its own globals. The function's results are not returned.
---Discarding the task does not stop the thread.
---
---@param fn function The Lua function to run without arguments.
---@return Task task
function thread.start(fn) end

---Suspends the current thread for a specified amount of time.
---@param ms integer The number of milliseconds to sleep.
---@return nil
function thread.sleep(ms) end
