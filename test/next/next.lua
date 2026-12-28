-- The probe of test/next.scn: types a list of keys in our program on the Next.
-- Each time the program waits for a key, the 24 rows of text go to MM_LOG.
local out = assert(io.open(os.getenv("MM_LOG"), "w"))
local list = {}
for l in io.lines(os.getenv("MM_KEYS")) do list[#list + 1] = l end
local map = {}
for l in io.lines(os.getenv("MM_MAP")) do
    local name, at = l:match("^_([%w_]+)%s+= %$(%x+)")
    if name then map[name] = tonumber(at, 16) end
end
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local rows = { [0] = {"CAPS","Z","X","C","V"}, {"A","S","D","F","G"}, {"Q","W","E","R","T"},
    {"1","2","3","4","5"}, {"0","9","8","7","6"}, {"P","O","I","U","Y"}, {"ENTER","L","K","J","H"},
    {"SPACE","SYM","M","N","B"} }
local keys = {}
for r = 0, 7 do
    for b = 0, 4 do keys[rows[r][b + 1]] = m.ioport.ports[":LINE" .. r]:field(1 << b) end
end
local two = { DELETE = {"CAPS", "0"}, ["?"] = {"SYM", "C"}, ["."] = {"SYM", "M"}, [","] = {"SYM", "N"},
    ["'"] = {"SYM", "7"}, ["*"] = {"SYM", "B"}, BREAK = {"CAPS", "SPACE"} }
local function wait(n) for _ = 1, n do coroutine.yield() end end
-- A variable of bank quiz. The bank is in place while the program waits for a
-- key, or after the shared code has put it back.
local function quiz(name) return map[name] end
local function dump(tag)
    local t = {}
    for row = 0, 23 do
        for col = 0, 31 do
            t[#t + 1] = string.format("%02x", mem:read_u8(0x4000 + ((row + 4) * 40 + col + 4) * 2))
        end
    end
    out:write(tag, " ", m.screens:at(1):frame_number(), " ", table.concat(t), "\n")
    out:flush()
end
local function clock(n) mem:write_u16(map.game_clock, (mem:read_u16(quiz("round_start")) + n) & 0xFFFF) end

-- With MM_SNAPS, a snapshot when a text shows in row 15 or row 17, and at the
-- keys with these numbers.
local snaps, shown = {}, {}
for n in (os.getenv("MM_SNAPS") or ""):gmatch("%d+") do snaps[tonumber(n)] = true end
local function look()
    for _, c in ipairs { {15, 6}, {15, 1}, {17, 7} } do
        local on = mem:read_u8(0x4000 + ((c[1] + 4) * 40 + c[2] + 4) * 2) > 32
        if on and not shown[c[1]] then shown[c[1]] = 6 end
        if shown[c[1]] == 1 then m.video:snapshot() end
        if shown[c[1]] and shown[c[1]] > 0 then shown[c[1]] = shown[c[1]] - 1 end
        if not on and shown[c[1]] == 0 then shown[c[1]] = nil end
    end
end

local co = coroutine.create(function()
    for number, l in ipairs(list) do
        local k, after = l:match("^(.-)\t(%d+)")
        local n = 0
        while n < 3 do
            wait(1)
            if mem:read_u8(map.waiting) == 1 then n = n + 1 else n = 0 end
        end
        dump("KEY " .. k)
        -- The quiz has its order at its first key: the questions then come as
        -- they are on the tape.
        if number == tonumber(os.getenv("MM_ORDER_AT")) then
            for i = 0, 99 do mem:write_u8(quiz("order") + i, i + 1) end
        end
        if snaps[number] then m.video:snapshot() end
        local p = two[k] or { k }
        for _, x in ipairs(p) do keys[x]:set_value(1) end
        if tonumber(after) > 0 then clock(tonumber(after)) end
        n = 0
        repeat wait(1); n = n + 1 until mem:read_u8(map.waiting) == 0 or n > 200
        wait(2)
        for _, x in ipairs(p) do keys[x]:clear_value() end
        wait(2)
    end
    wait(20)
    dump("END")
    out:close()
    m:exit()
end)
sub = emu.add_machine_frame_notifier(function()
    if m.time:as_double() < 8 or coroutine.status(co) == "dead" then return end
    if os.getenv("MM_SNAPS") then look() end
    local ok, e = coroutine.resume(co)
    if not ok then out:write("ERROR ", tostring(e), "\n"); out:close(); m:exit() end
end)
