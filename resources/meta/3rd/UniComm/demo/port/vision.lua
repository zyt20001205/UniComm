-- List local sources. For an MJPEG camera, use its HTTP(S) stream URL instead.
for _, device in ipairs(Port.enumerate(Port.Type.Vision)) do
    print(device.type, device.source)
end

-- Use a configured port to reuse its ROIs, pipeline and recognition settings.
local vision = Port.get("Vision")

-- Alternatively, create a port with a source from the list above:
-- local vision = Port.create({portType = Port.Type.Vision, portName = "Vision", source = "USB Camera"})
vision:open()

-- Wait for the next recognition. With no ROIs, one result covers the full image.
local results, frame = vision:read(0, 20000)
---@cast results VisionResult[]
---@cast frame string
print("Latest JPEG:", #frame, "bytes")
for index, result in ipairs(results) do
    print("ROI:", index, result.width, result.height)
    print("Text:", result.text)
    for _, item in ipairs(result.items) do
        print(item.x, item.y, item.width, item.height, item.text, item.confidence)
    end
end

-- Poll without waiting. The preview can advance while recognition is still busy.
-- local latestResults, latestFrame = vision:read()

-- Preview and save the same JPEG without capturing another frame.
if #frame > 0 then
    io.image(frame, 60)
    local file <close> = assert(io.open("preview.jpg", "wb"))
    file:write(frame)
end

vision:close()
