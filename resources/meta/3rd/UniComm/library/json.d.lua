---@meta

---
---JSON objects become tables with string keys, while JSON arrays become tables
---with one-based integer keys.
---JSON null becomes nil and is therefore not retained as a table entry.
---When encoding, an empty table becomes a JSON object.
---
---[JSON demo](../demo/json.lua)
---
json = {}

---Encode a Lua table as a compact JSON object.
---Numeric table keys become JSON object property names.
---@param value table Value to encode.
---@return string json Compact JSON text.
function json.encode(value) end

---Parse a JSON object or array into a Lua table.
---@param string string JSON document to parse.
---@return table value Parsed object or array.
function json.decode(string) end
