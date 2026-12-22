Script = {}

Script["begin"] = function()
    local textBox =
    {
        x = 240,
        y = 540,
        width = 800,
        fontSize = 48,
        priority = 100
    }
    MainTextBoxId = CreateRevealTextBox(textBox)
    RevealTextBoxReset(MainTextBoxId, "TestTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT")
    coroutine.yield()
    return "0"
end

Script["0"] = function()
    RevealTextBoxReset(MainTextBoxId, "Test00000000000000000000000000000000")
    coroutine.yield()
    return "1"
end

Script["1"] = function()
    RevealTextBoxReset(MainTextBoxId, "Test11111111111111111111111111111111")
    coroutine.yield()
    return "2"
end

Script["2"] = function()
    RevealTextBoxReset(MainTextBoxId, "Test22222222222222222222222222222222")
    coroutine.yield()
    return "2.1"
end

Script["2.1"] = function()
    RevealTextBoxAppend(MainTextBoxId, "Appended text")
    coroutine.yield()
    return "0"
end

PC = "begin"
while true do
    PC = Script[PC]()
end