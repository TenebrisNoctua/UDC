local udc = require("@Noctua/udc")
local Color = require("@Noctua/color")
local UDim2 = require("@Noctua/udim2")
local task = require("@Luwow/task")

local window = udc.createWindow({
  Title = "UDC Window",
  Size = vector.create(400, 300),
})

local numPresses = 0
udc.createTextButton({
  Parent = window,
  Text = "Click me",
  OnActivated = function()
    numPresses += 1
    local epicNumpress = numPresses
    print("Button pressed " .. numPresses .. " times")
    task.delay(1, function()
        print(epicNumpress)
    end)
  end,
  Position = UDim2.fromOffset(40, 40),
  Size = UDim2.fromOffset(100, 30),
  BackgroundColor = Color.fromRGB(0, 120, 215),
  TextColor = Color.new(1, 1, 1),
})
udc.createTextLabel({ Parent = window, Text = "Drawn in UDC's own window", Position = UDim2.fromOffset(40, 90), Size = UDim2.fromOffset(240, 30) })

window:Show()
