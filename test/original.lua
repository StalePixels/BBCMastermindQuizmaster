-- Runs an original on a 48K Spectrum in MAME with a list of keys. The list has
-- one key to a line. Each time the BASIC program waits for a key, the screen
-- goes to MM_LOG with the line of the program and the frame. test/original.py
-- starts it.
local out = assert(io.open(os.getenv("MM_LOG"), "w"))
local list = {}
for l in io.lines(os.getenv("MM_KEYS")) do list[#list + 1] = l end
local waits = {}
for n in os.getenv("MM_WAITS"):gmatch("%d+") do waits[tonumber(n)] = true end
local stops = {}
for n in os.getenv("MM_STOPS"):gmatch("%d+") do stops[tonumber(n)] = true end
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local rows = { [0] = {"CAPS","Z","X","C","V"}, {"A","S","D","F","G"}, {"Q","W","E","R","T"},
    {"1","2","3","4","5"}, {"0","9","8","7","6"}, {"P","O","I","U","Y"}, {"ENTER","L","K","J","H"},
    {"SPACE","SYM","M","N","B"} }
local keys = {}
for r = 0, 7 do
    for b = 0, 4 do keys[rows[r][b + 1]] = m.ioport.ports[":LINE" .. r]:field(1 << b) end
end
local pairs2 = { DELETE = {"CAPS", "0"}, ["?"] = {"SYM", "C"}, ["."] = {"SYM", "M"}, [","] = {"SYM", "N"},
    ["-"] = {"SYM", "J"}, ["'"] = {"SYM", "7"}, ["&"] = {"SYM", "6"}, ["!"] = {"SYM", "1"}, ["/"] = {"SYM", "V"}, ["*"] = {"SYM", "B"}, [" "] = {"SPACE"} }
local held = {}
local function down(...)
    for _, k in ipairs {...} do keys[k]:set_value(1); held[#held + 1] = k end
end
local function up()
    for _, k in ipairs(held) do keys[k]:clear_value() end
    held = {}
end
local frame = 0
local at_frames, dump
local motor                             -- nil until the program is in memory
local function step()
    coroutine.yield()
    frame = frame + 1
    if motor ~= nil then
        -- the tape runs only while the program loads a quiz
        local at = mem:read_u16(23621)
        local on = at == 7020 or at == 4060
        if on ~= motor then
            local tape = m.cassettes[":cassette"]
            if on then tape:play() else tape:stop() end
            motor = on
        end
    end
    if at_frames[frame] then dump("AT") end
end
at_frames = {}
for n in (os.getenv("MM_AT") or ""):gmatch("%d+") do at_frames[tonumber(n)] = true end
local function wait(n) for _ = 1, n do step() end end
local function line() return mem:read_u16(23621) end
local function hex(a, n)
    local t = {}
    for i = 0, n - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(a + i)) end
    return table.concat(t)
end
function dump(tag)
    out:write(tag, " ", line(), " ", frame, " ", hex(16384, 6912), "\n")
    out:flush()
end
-- The place of a BASIC variable by the first byte of its name, and by the
-- second for a number with a longer name. BASIC moves its variables at each LET
-- of a string, so a frame can end with them half moved: nil then.
local function find(code, second)
    local a, e = mem:read_u16(23627), mem:read_u16(23641)
    while a < e do
        local c = mem:read_u8(a)
        local kind = c >> 5
        if c == code and (not second or mem:read_u8(a + 1) == second) then return a end
        if kind == 3 then a = a + 6
        elseif kind == 5 then
            repeat a = a + 1 until mem:read_u8(a) >= 128
            a = a + 6
        elseif kind == 7 then a = a + 19
        else a = a + 3 + mem:read_u16(a + 1) end
    end
end
-- o() becomes 1, 2, 3 ...: the questions come in the order of the tape.
local function order()
    local a = find(0x8f)
    while not a do step(); a = find(0x8f) end
    a = a + 6
    for i = 1, 100 do
        for n, v in ipairs { 0, 0, i, 0, 0 } do mem:write_u8(a + (i - 1) * 5 + n - 1, v) end
    end
end
-- What a player types for the question on the screen: right, only the keyword,
-- wrong or nothing, by turns.
local turn = 0
local function reply(how)
    local function text(from)
        local t = {}
        for i = 0, 29 do t[#t + 1] = string.char(mem:read_u8(from + i)) end
        return (table.concat(t):gsub(" +$", ""))
    end
    local function look()
        local n, a = find(0xb1, 0xee), find(0xc1)
        if not n or not a then return end
        a = a + 10 + (mem:read_u8(n + 4) - 1) * 60
        return text(a), text(a + 30)
    end
    local full, word = look()
    local same = 0
    while same < 3 do
        step()
        local f, w = look()
        if f and f == full and w == word then same = same + 1 else same = 0 end
        full, word = f, w
    end
    turn = turn + 1
    local kind = how == "mix" and turn % 5 or how == "right" and 1 or how == "pass" and 4 or 3
    if kind == 1 or kind == 0 then return full end
    if kind == 2 then
        return word == "NULL" and "ZZ" or "A " .. word .. " B"
    end
    return kind == 3 and "NO IDEA" or ""
end
local co = coroutine.create(function()
    wait(150)
    down("J"); wait(8); up(); wait(8)
    for _ = 1, 2 do down("SYM", "P"); wait(8); up(); wait(8) end
    down("ENTER"); wait(8); up()
    m.cassettes[":cassette"]:play()
    local first = true
    -- Waits until the program waits for a key. Returns its line, or nothing.
    local function ready()
        local n = 0
        while n < 4 do
            step()
            if waits[line()] then n = n + 1 else n = 0 end
            if stops[line()] and mem:read_u8(23610) ~= 255 then dump("STOP"); return end
            if frame > 150000 then dump("LOST"); return end
        end
        return line()
    end
    local function press(k)
        local at = ready()
        if not at then return false end
        if first and os.getenv("MM_ORDER") then order() end
        first = false
        if motor == nil then m.cassettes[":cassette"]:stop(); motor = false end
        dump("KEY " .. (k == " " and "SPACE" or k))
        -- a shift key goes down first and up last
        local two = pairs2[k]
        if two and two[2] then down(two[1]); step(); down(two[2]) else down(two and two[1] or k) end
        local t = 0
        repeat step(); t = t + 1 until line() ~= at or t > 300
        if two and two[2] then keys[two[2]]:clear_value(); step() end
        up()
        return true
    end
    for _, k in ipairs(list) do
        local how = k:match("^@(%a+)")
        if how then
            -- a round: until the program asks for SPACE
            while true do
                local at = ready()
                if not at then return end
                if at == 9810 then break end
                for c in reply(how):gmatch(".") do if not press(c) then return end end
                if not press("ENTER") then return end
            end
        elseif not press(k) then return end
    end
    for _ = 1, 400 do step() end
    dump("END")
end)
sub = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) == "dead" then out:close(); m:exit(); sub = nil; return end
    local ok, err = coroutine.resume(co)
    if not ok then out:write("ERROR ", err, "\n"); out:flush(); m:exit() end
end)
