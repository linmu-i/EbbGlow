-- YUI script-layer step test.
-- Baseline elements are created at startup; after that, each click performs exactly one operation.
-- The tracked copy lives in Test/testScript/main.lua; this working copy is for local testing.

local world = ebbglow.world
local log = ebbglow.log
local yui = ebbglow.yui
local reveal = ebbglow.revealTextBox

local stepIndex = 0
local function step(label)
    coroutine.yield()
    stepIndex = stepIndex + 1
    log.Info("=== step " .. stepIndex .. ": " .. label .. " ===")
end

local function expectError(fn, name)
    local thread = coroutine.create(fn)
    local ok, err = coroutine.resume(thread)
    if ok then
        log.Warning("ERROR TEST FAILED (no error): " .. name)
    else
        log.Info("expected error caught: " .. name .. " -> " .. err)
    end
end

log.Info("=== YUI test setup: baseline elements ===")

-- Low-level path: create a parent root, then a child and attach it.
local parent = world.GetNewId()
yui.CreateTransformCom(parent, { x = 100, y = 100 })
yui.CreateControlCom(parent, { isActive = true, isVisible = true })
yui.CreateViewPortCom(parent)

local lowId = world.GetNewId()
yui.CreateTransformCom(lowId, { x = 20, y = 20, pivotX = 0, pivotY = 0, rotation = 0, scale = 1 })
yui.CreateControlCom(lowId, { interactiveArea = { x = 0, y = 0, width = 400, height = 60 }, isVisible = true, isActive = false })
yui.CreateViewPortCom(lowId)
yui.CreateLayerCom(lowId, 90)
yui.CreateTextBoxCom(lowId, { text = "low-level text + attach", textSize = 28, spacing = 2, textColor = { r = 255, g = 255, b = 0, a = 255 } })
yui.TransformAttachTo(lowId, parent)
yui.ControlAttachTo(lowId, parent)
yui.ViewPortAttachTo(lowId, parent)

-- Packaged path.
local tb1 = yui.CreateTextBox({
    x = 100, y = 220,
    priority = 80,
    text = "packaged TextBox",
    textSize = 40,
    textColor = 0xffffffff,
    interactiveArea = { x = 0, y = 0, width = 500, height = 60 }
})
log.Info("yui.CreateTextBox -> " .. tb1)

local tb2 = yui.CreateTextBox({
    x = 100, y = 300,
    priority = 81,
    text = "alias fields / color table",
    fontSize = 36,
    spacing = 1,
    color = { r = 255, g = 128, b = 0, a = 255 }
})

-- Scroll containers need panels with TransformCom + ControlCom. Panels are hidden.
local panel = world.GetNewId()
yui.CreateTransformCom(panel, { x = 600, y = 400 })
yui.CreateControlCom(panel, { isVisible = false, isActive = true })

local scroll = yui.CreateScrollContainer({
    x = 600, y = 400,
    priority = 50,
    panelId = panel,
    direction = "vertical",
    minOffsetY = -50,
    maxOffsetY = 50,
    speed = 10
})
log.Info("yui.CreateScrollContainer -> " .. scroll)

local panel2 = world.GetNewId()
yui.CreateTransformCom(panel2, { x = 600, y = 500 })
yui.CreateControlCom(panel2, { isVisible = false, isActive = true })

local sc2 = world.GetNewId()
yui.CreateScrollContainerCom(sc2, { panelId = panel2, direction = "horizontal", minOffsetX = -30, maxOffsetX = 30, speed = 5 })
yui.CreateLayerCom(sc2, { layer = "ui", priority = 55 })
log.Info("yui.CreateScrollContainerCom -> " .. sc2)

-- Existing RevealTextBox path.
local MainTextBoxId = reveal.Create({ x = 100, y = 620, width = 1000, fontSize = 32, priority = 70 })
reveal.Reset(MainTextBoxId, "RevealTextBox still works")
log.Info("reveal.Create -> " .. MainTextBoxId)

-- An id with no components, for error-path tests.
local empty = world.GetNewId()

log.Info("setup ready; click to run one operation per click")

step("yui.SetTransform tb1 { x = 140 } (tb1 moves right)")
yui.SetTransform(tb1, { x = 140 })

step("yui.SetTransform tb1 { y = 240 } (tb1 moves down)")
yui.SetTransform(tb1, { y = 240 })

step("yui.SetPosition tb1 160,260")
yui.SetPosition(tb1, 160, 260)

step("yui.SetText tb1 (text changes)")
yui.SetText(tb1, "after yui.SetText")

step("yui.SetTextBox tb1 { textSize = 42, spacing = 2 } (text gets bigger)")
yui.SetTextBox(tb1, { textSize = 42, spacing = 2 })

step("yui.SetTextBox tb1 { textColor = {255,128,0,255} } (text becomes orange)")
yui.SetTextBox(tb1, { textColor = { r = 255, g = 128, b = 0, a = 255 } })

step("yui.SetControl tb1 { interactiveArea, isVisible, isActive } (no visible change)")
yui.SetControl(tb1, { interactiveArea = { x = 0, y = 0, width = 500, height = 80 }, isVisible = true, isActive = true })

step("yui.SetViewPort tb1 { rect = {0,0,200,50} } (tb1 gets clipped)")
yui.SetViewPort(tb1, { rect = { x = 0, y = 0, width = 200, height = 50 } })

step("yui.SetLayer tb1 { priority = 82 } (no visible change)")
yui.SetLayer(tb1, { priority = 82, layer = "ui" })

step("yui.SetText tb2 (text changes)")
yui.SetText(tb2, "after yui.SetText")

step("yui.SetVisible tb2 false (tb2 disappears)")
yui.SetVisible(tb2, false)

step("yui.SetActive tb2 false (no visible change; tb2 hidden)")
yui.SetActive(tb2, false)

step("yui.SetControl tb2 { interactiveArea = false } (clears area; no visible change)")
yui.SetControl(tb2, { interactiveArea = false })

step("yui.SetViewPort tb2 { rect = false } (clears rect; no visible change)")
yui.SetViewPort(tb2, { rect = false })

step("yui.SetLayer tb2 { priority = 120 } (no visible change)")
yui.SetLayer(tb2, { priority = 120, layer = "ui" })

step("yui.SetPosition parent 300,100 (low-level child follows the parent)")
yui.SetPosition(parent, 300, 100)

step("yui.SetPosition lowId 50,50 (low-level child moves again)")
yui.SetPosition(lowId, 50, 50)

step("yui.SetTextBox lowId { text, textSize, textColor = white }")
yui.SetTextBox(lowId, { text = "low-level + setters", textSize = 28, spacing = 2, textColor = 0xffffffff })

step("yui.SetScrollContainer scroll { direction = horizontal, ... } (no visible change)")
yui.SetScrollContainer(scroll, { direction = "horizontal", speed = 2, minOffsetX = -40, maxOffsetX = 40 })

step("yui.SetScrollContainer sc2 { panelId, ... } (no visible change)")
yui.SetScrollContainer(sc2, { panelId = panel2, direction = "vertical", speed = 3 })

step("reveal.Append (reveal text appends)")
reveal.Append(MainTextBoxId, " + append")

step("yui.SetPosition tb2 100,380 (tb2 is hidden during this step)")
yui.SetPosition(tb2, 100, 380)

step("yui.SetVisible tb2 true (tb2 reappears at the new position)")
yui.SetVisible(tb2, true)

step("yui.SetActive tb2 true (no visible change)")
yui.SetActive(tb2, true)

step("yui.SetViewPort tb1 { rect = false } (tb1 is unclipped)")
yui.SetViewPort(tb1, { rect = false })

step("yui.SetPosition tb1 180,280")
yui.SetPosition(tb1, 180, 280)

step("yui.SetTextBox tb1 { text, fontSize, color } (aliases; yellow text)")
yui.SetTextBox(tb1, { text = "viewport cleared", fontSize = 40, color = 0xffff00ff })

step("expected-error tests (logs only)")
log.Info("--- expected errors follow ---")
expectError(function() yui.SetTransform(empty, { x = 1 }) end, "missing TransformCom")
expectError(function() yui.SetVisible(empty, true) end, "missing ControlCom")
expectError(function() yui.SetText(empty, "x") end, "missing TextBox")
expectError(function() yui.CreateLayerCom(empty, { layer = "bad" }) end, "invalid layer")
expectError(function() yui.CreateScrollContainer({}) end, "ScrollContainer without panelId")
expectError(function() yui.CreateControlCom(empty, "not a table") end, "options not a table")
log.Info("--- expected errors done ---")

while true do
    coroutine.yield()
end
