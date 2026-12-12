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
---Get the full thread UUID. The Threadpool panel shows its first eight characters.
---
---@return string threadId
function task:id() end

---
---Request a stop without waiting for the thread to finish.
---Calling this after the thread has finished has no effect.
---
function task:stop() end

---
---Check without waiting whether the task has finished, failed or stopped.
---A stop request alone does not mean the task is done.
---
---@return boolean
function task:done() end

---
---Wait for the task to finish, including any open UI windows.
---Returns nil if the function returned nothing. Each call copies the result.
---Raises an error if the task failed, was stopped or returned an unsupported value.
---
---@return any
function task:result() end

---
---Starts a Lua function in a new thread with the caller's execution mode.
---Captured locals are copied at launch. The function can return at most one value.
---Captures and results support nil, booleans, numbers, strings and acyclic
---tables without metatables.
---Table keys must be strings or integers.
---The new thread has its own globals. Discarding the task does not stop it.
---
---@param fn function The Lua function to run without arguments.
---@return Task task
function thread.start(fn) end

---Suspends the current thread for a specified amount of time.
---@param ms integer The number of milliseconds to sleep.
---@return nil
function thread.sleep(ms) end
