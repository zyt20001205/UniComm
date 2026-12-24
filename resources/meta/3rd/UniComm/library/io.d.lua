---@meta

---
---`print(...)` displays tables as indented key-value pairs, including nested
---tables. It separates arguments with tabs and ends each call with a newline.
---
---Each Lua thread reads `io.stdin` from its own terminal and writes both
---`io.stdout` and `io.stderr` to that terminal.
---
---`io.open`, `io.input`, `io.output`, `io.lines`, `os.remove`, and `os.rename`
---resolve relative paths from the workspace root, not the script's directory.
---
---[IO demo](../demo/io.lua)
---
io = {}

---Display an image at the terminal cursor. With no dimensions, use the original
---pixel size. Specify one dimension to preserve the aspect ratio.
---@param data string Encoded image bytes, e.g. a JPEG frame from a Vision port.
---@param cols? integer Display width in terminal columns (positive).
---@param rows? integer Display height in terminal rows (positive).
function io.image(data, cols, rows) end
