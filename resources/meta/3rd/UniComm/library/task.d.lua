---@meta

---@class Task
Task = {}

---
---Run a Lua function once in a new thread with the caller's execution mode.
---Arguments and captured locals are copied at launch. The function can return at most one value.
---Supported values: nil, booleans, numbers, strings, channels, Lua functions and plain tables
---with string or integer keys. C functions and cyclic references cannot be copied.
---The new thread has its own globals. Discarding the task does not stop it.
---Call Thread.exec() inside the function to process web callbacks before returning.
---
---[Task demo](../demo/task.lua)
---
---@param fn function The Lua function to run in the new thread.
---@param ... any Arguments passed to fn in order, including nil values.
---@return task
function Task.run(fn, ...) end

---
---Wrap a Lua function without starting a thread.
---Each call to the returned function runs Task.run(fn, ...) in a new thread.
---Arguments and captured locals are copied at each call.
---
---@param fn function
---@return fun(...: any): task
function Task.async(fn) end

---@class task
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
