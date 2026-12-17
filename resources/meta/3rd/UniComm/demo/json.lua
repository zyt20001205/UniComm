local document = json.decode([[
{
    "name": "UniComm",
    "enabled": true,
    "description": null,
    "ports": ["Serial", "TCP", "Vision"]
}
]])

-- A single value can also be sent as a JSON message.
local name = json.encode(document.name)
print(name)
print(json.decode(name))
print(document.enabled)
if document.description == json.null then
    print("No description")
end

-- JSON arrays use Lua's one-based integer keys.
for index, portType in ipairs(document.ports) do
    print(index, portType)
end

-- Named fields form an object. The numbered ports stay an array.
local text = json.encode({
    name = document.name,
    enabled = document.enabled,
    description = json.null,
    ports = document.ports
})

print(text)
