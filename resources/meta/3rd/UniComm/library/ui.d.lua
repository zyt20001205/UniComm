---@meta

---
---Open a page without waiting for it to close. After the script returns normally,
---its thread stays alive until all its pages close. Use a local `<close>` variable
---to close a page at scope exit instead.
---
---The page calls named Lua functions through `handlers`. Each call returns a
---JavaScript Promise. Pass booleans, numbers, strings or null as arguments.
---Return at most one value: a boolean, number, string, table, nil or task.
---A task resolves the Promise when it finishes. Errors reject the Promise.
---Tables become objects with string keys, not arrays. Nil becomes undefined.
---
ui = {}

---
---Open a QML page. The tab uses the root item's `title` at load time or the file name.
---QML can call Lua directly, e.g. `handlers.read().then(value => label.text = value)`.
---
---@param path string QML file, absolute or relative to the workspace root.
---@param handlers table<string, function> Named Lua callbacks. Pass {} for none.
---@return Qml page
function ui.qml(path, handlers) end

---@class Qml
---@field private __close fun(self: Qml, error: any)
local qml = {}

---Close the QML page. Calling close again has no effect.
function qml:close() end

---
---Open a local HTML page. The tab follows `document.title`.
---Include `<script src="/handlers.js"></script>` before calling Lua from JavaScript,
---e.g. `const value = await handlers.read()`. The editor preview has no Lua handlers.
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
