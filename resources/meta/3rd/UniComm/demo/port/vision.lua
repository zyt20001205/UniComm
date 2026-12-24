-- Configure a Vision port named "Vision" and its ROIs/pipeline in port settings.
-- For an MJPEG camera, choose Network Camera and enter its HTTP(S) stream URL.
-- The same script works for a screen, local camera, or network camera.
local vision = Port.get("Vision")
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
