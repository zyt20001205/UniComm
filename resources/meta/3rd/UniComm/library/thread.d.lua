---@meta

---@class Thread
Thread = {}

---Suspends the current thread for a specified amount of time.
---@param ms integer The number of milliseconds to sleep.
---@return nil
function Thread.sleep(ms) end

---
---Start an idle thread in the caller's execution mode. It accepts invoke calls
---until stopped or its creator exits. Discarding the handle does not stop it.
---Use local worker <close> to request a stop at scope exit. Omit <close> if
---the thread must remain available to UI callbacks after the script returns.
---
---[Thread demo](../demo/thread.lua)
---
---@return worker
function Thread.start() end

---@class worker
local worker = {}

---
---Get the full thread UUID. The Threadpool panel shows its first eight characters.
---
---@return string threadId
function worker:id() end

---
---Queue a function on this thread and return immediately. Calls run in order
---and share this thread's globals and loaded modules. Arguments and captured
---locals are copied at submission, just like Task.run.
---Return at most one value. An error fails only this task.
---
---@param fn function
---@param ... any Arguments passed to fn in order, including nil values.
---@return task
function worker:invoke(fn, ...) end

---
---Wrap a Lua function without queuing a task.
---Each call to the returned function queues worker:invoke(fn, ...) on this worker.
---Calls run in order and share the worker's globals and loaded modules.
---
---@param fn function
---@return fun(...: any): task
function worker:async(fn) end

---
---Request a stop without waiting for the thread to finish.
---Unfinished tasks fail when the thread stops.
---Calling this after the thread has finished has no effect.
---
function worker:stop() end
