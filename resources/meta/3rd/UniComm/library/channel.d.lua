---@meta

---@class Channel
Channel = {}

---
---Create a FIFO queue. Passing it to another thread shares the same queue.
---Use Channel.new(1, true) with peek() to keep the latest sample.
---
---[Channel demo](../demo/channel.lua)
---
---@param capacity? integer Maximum number of messages (default: 64, minimum: 1).
---@param overwrite? boolean Replace the oldest message when full (default: false).
---@return channel
function Channel.new(capacity, overwrite) end

---@class channel
local channel = {}

---
---Queue one message. A full queue waits for space unless overwrite
---is enabled, in which case the oldest message is replaced immediately.
---A Lua function is sent with its captured values as of write time. The receiver decides when to run it.
---
---@param data boolean|number|string|table|function|channel Binary strings and plain acyclic tables are supported. A message cannot be nil.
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
