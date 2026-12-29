-- Save this HTML as counter.html in the workspace root:
-- <title>Counter</title>
-- <script src="/bridge.js"></script>
-- <button onclick="backend.increment().then(n => this.textContent = n)">0</button>
-- <button onclick="backend.finish()">Finish</button>

local count = 0
ui.web("counter.html", {
    increment = function()
        count = count + 1
        return count
    end,
    finish = Thread.quit
})

-- Click Finish or close the tab to continue here.
Thread.exec()
print("Final count", count)
