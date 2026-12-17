---@meta

---
---JSON objects become tables with string keys, while JSON arrays become tables
---with one-based integer keys.
---JSON null becomes json.null, keeping object fields and array positions intact.
---When encoding, an empty table becomes a JSON object.
---
---[JSON demo](../demo/json.lua)
---
json = {}

---An explicit JSON null. Compare with json.null, not nil (a missing field).
---@type lightuserdata
json.null = nil

---Encode a Lua table as compact JSON. Keys must be strings or numbers.
---A non-empty table with exactly the integer keys 1 through n becomes an array.
---Other tables become objects with numeric keys converted to strings.
---These rules also apply to nested tables.
---@param value table Value to encode.
---@return string json Compact JSON text.
function json.encode(value) end

---Parse a JSON object or array into a Lua table.
---@param string string JSON document to parse.
---@return table value Parsed object or array.
function json.decode(string) end
