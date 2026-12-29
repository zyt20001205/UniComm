-- Save this HTML as counter.html in the workspace root:
-- <title>Counter</title>
-- <script src="/bridge.js"></script>
-- <button id="count" onclick="backend.increment()">0</button>
-- <button onclick="backend.finish()">Finish</button>
-- <script type="module">
--     frontend.setCount = n => document.getElementById("count").textContent = n
--     frontend.setCount(await backend.getCount())
-- </script>

local count = 0
local page
page = ui.web("counter.html", {
    getCount = function()
        return count
    end,
    increment = function()
        count = count + 1
        page:notify("setCount", count)
    end,
    finish = function() Thread.quit() end
})

-- Open the same URL in another browser. Clicking either counter updates both.
-- Click Finish or close the tab to continue here.
Thread.exec()
print("Final count", count)
