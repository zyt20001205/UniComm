---@meta

---
---Runs Lua functions in independent interpreter threads.
---Values are copied between threads. Channels always share the same queue.
---
---[Thread demo](../demo/thread.lua)
---
thread = {}

---@class Channel
local channel = {}

---
---Queue one message. A full queue waits for space unless overwrite
---is enabled, in which case the oldest message is replaced immediately.
---A Lua function is sent with its captured values as of write time. The receiver decides when to run it.
---
---@param data boolean|number|string|table|function|Channel Binary strings and plain acyclic tables are supported. A message cannot be nil.
---@param timeout? integer Milliseconds: 0 (default) returns immediately, -1 waits indefinitely.
---@return boolean written False on timeout or if the channel is closed.
function channel:write(data, timeout) end

---
---Remove and return the oldest message. Only nil means no message; false is valid data.
---Raises an error while a listener is registered. Use peek() to inspect without consuming.
---
---@param timeout? integer Milliseconds: 0 (default) returns immediately, -1 waits indefinitely.
---@return any data Nil on timeout or once a closed channel is drained.
function channel:read(timeout) end

---
---Return a copy of the oldest message without removing it.
---
---@param timeout? integer Milliseconds: 0 (default) returns immediately, -1 waits indefinitely.
---@return any data Nil on timeout or once a closed channel is drained.
function channel:peek(timeout) end

---
---Consume messages in order on the interpreter that registered the callback.
---Delivery starts when the interpreter returns to its event loop, including messages
---already in the queue. The listener keeps the script alive even without a UI.
---Only one listener is allowed per channel. Call listen(nil) on the same interpreter
---to detach it without closing the channel. A callback error also detaches it.
---
---@param fn (fun(data: any))|nil
function channel:listen(fn) end

---@return integer count Number of messages currently queued.
function channel:used() end

---Discard all queued messages and wake waiting writers.
function channel:clear() end

---Stop accepting writes and wake all waiters. Queued messages can still be read.
---An active listener detaches after the last message is delivered.
function channel:close() end

---@class Task
local task = {}

---
---Check without waiting whether the task has finished, failed or stopped.
---
---@return boolean
function task:done() end

---
---Wait for the task to finish. Each call copies the result.
---Returns nil if the function returned nothing.
---Raises an error if the task failed, was stopped or returned an unsupported value.
---
---@return any
function task:result() end

---@class Thread: Task
local worker = {}

---
---Get the full thread UUID. The Threadpool panel shows its first eight characters.
---
---@return string threadId
function worker:id() end

---
---Request a stop without waiting for the thread to finish.
---A stop request alone does not mean the thread is done.
---Calling this after the thread has finished has no effect.
---
function worker:stop() end

---
---Create a FIFO queue.
---Use thread.channel(1, true) with peek() to keep the latest sample.
---
---@param capacity? integer Maximum number of messages (default: 64, minimum: 1).
---@param overwrite? boolean Replace the oldest message when full (default: false).
---@return Channel
function thread.channel(capacity, overwrite) end

---
---Starts a Lua function in a new thread with the caller's execution mode.
---Arguments and captured locals are copied at launch. The function can return at most one value.
---Supported values: nil, booleans, numbers, strings, channels, Lua functions and plain tables
---with string or integer keys. C functions and cyclic references cannot be copied.
---The new thread has its own globals. Discarding the handle does not stop it.
---Open UI windows and active listeners keep the thread alive after the function returns.
---
---@param fn function The Lua function to run in the new thread.
---@param ... any Arguments passed to fn in order, including nil values.
---@return Thread worker
function thread.start(fn, ...) end

---Suspends the current thread for a specified amount of time.
---@param ms integer The number of milliseconds to sleep.
---@return nil
function thread.sleep(ms) end
