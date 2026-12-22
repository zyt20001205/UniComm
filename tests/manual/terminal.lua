-- Run in UniComm. Scroll up, drag across the top edge, and copy a wrapped line.
-- The copied line should not contain a newline at the viewport edge.
local esc = string.char(27)
local function sgr(code)
    return esc .. "[" .. code .. "m"
end

for i = 1, 250 do
    print(("History %03d"):format(i))
end
print(("soft-wrap-"):rep(20) .. "end")
print(sgr("1") .. "bold " .. sgr("0;2") .. "dim " .. sgr("0;3") .. "italic " ..
      sgr("0;4") .. "underline " .. sgr("0;7") .. "inverse" .. sgr("0"))
print(sgr("38;2;171;223;167;48;2;41;41;41") .. "     RGB     " .. sgr("0"))
print("CJK " .. utf8.char(0x4E2D, 0x6587) .. "  ZWJ " .. utf8.char(0x1F3F3, 0xFE0F, 0x200D, 0x1F308))
local link = esc .. "]8;;"
local st = esc .. "\\"
print(link .. "https://ghostty.org/" .. st .. "Ghostty" .. link .. st)
print("Double-click a word. Alt-drag a rectangle. Ctrl-click the link above.")
