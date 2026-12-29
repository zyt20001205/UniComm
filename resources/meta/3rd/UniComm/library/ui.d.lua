---@meta

---
---Open a page without waiting for it to close. Call Thread.exec() after opening
---the pages to process callbacks. Closing the last tab returns from Thread.exec().
---Pages close when the script ends. Use a local `<close>` variable to close one at scope exit.
---
---The page calls named Lua functions through `backend`. Each call returns a
---JavaScript Promise. Pass JSON values as arguments. Objects become Lua tables
---with string keys, and arrays become tables with one-based integer keys.
---Explicit null and undefined arguments become json.null. Omitted parameters remain nil.
---Return at most one value: a boolean, number, string, table, nil or task.
---A task resolves the Promise when it finishes. Errors reject the Promise.
---Tables follow json.encode rules, including arrays and nested json.null values.
---Nil becomes undefined.
---
ui = {}

---
---Open a local HTML page. The tab follows `document.title`.
---[Web demo](../demo/ui.lua)
---Include `<script src="/bridge.js"></script>` before calling Lua from JavaScript,
---e.g. `const value = await backend.read()`. The editor preview has no Lua bridge.
---Calls wait for the WebSocket to open. Disconnecting rejects outstanding calls
---without replaying them. The next call opens a new connection.
---With `lan = true`, the desktop and other devices use the same printed URL.
---Any device that can reach it can read files under the HTML directory and call
---all handlers without authentication. Use only on a trusted network.
---Close the desktop tab to end sharing.
---
---@param path string HTML file, absolute or relative to the workspace root.
---@param handlers table<string, function> Named Lua callbacks. Pass {} for none.
---@param options? WebOptions
---@return Web page
function ui.web(path, handlers, options) end

---@class WebOptions
---@field lan? boolean Share on a private IPv4 interface (default: false).
---@field port? integer Listen port, 0 for automatic allocation (default: 0).

---@class Web
---@field private __close fun(self: Web, error: any)
local web = {}

---Close the web page. Calling close again has no effect.
function web:close() end

---
---Call `frontend[name](...)` on every connected client of this page, including LAN clients.
---Does not wait for a result. JavaScript errors are logged in the receiving browser.
---Notifications are not replayed. On load, register the function first, then
---read the current state through `backend`. See the [counter demo](../demo/ui.lua).
---
---@param name string Function name on frontend.
---@param ... any JSON-compatible arguments. Both nil and json.null become null.
function web:notify(name, ...) end
