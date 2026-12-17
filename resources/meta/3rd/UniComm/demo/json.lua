local document = json.decode([[
{
    "name": "UniComm",
    "enabled": true,
    "ports": ["Serial", "TCP", "Vision"]
}
]])

print(document.name)
print(document.enabled)

-- JSON arrays use Lua's one-based integer keys.
for index, portType in ipairs(document.ports) do
    print(index, portType)
end

-- Lua tables are encoded as JSON objects.
local text = json.encode({
    name = document.name,
    enabled = document.enabled
})

print(text)
