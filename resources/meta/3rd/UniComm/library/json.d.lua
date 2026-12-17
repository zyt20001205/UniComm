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

---Encode a JSON value. Use json.null for explicit null, not nil.
---Unsupported values and non-finite numbers raise an error, even inside tables.
---Table keys must be strings or numbers.
---A non-empty table with exactly the integer keys 1 through n becomes an array.
---Other tables become objects with numeric keys converted to strings.
---These rules also apply to nested tables.
---@param value table|string|number|boolean|lightuserdata Only json.null is accepted as lightuserdata.
---@return string json Compact JSON text.
function json.encode(value) end

---Parse a JSON value, including a top-level scalar.
---@param string string JSON text to parse.
---@return table|string|number|boolean|lightuserdata value JSON null returns json.null.
function json.decode(string) end
