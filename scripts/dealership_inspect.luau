--!strict
-- What the player sees while looking at a car for sale and buying it: the game's own buttons, and a card drawn in the game's
-- frame from the game's own layout, font and signs (bake/bake.py), over the game's own live blur. And the sign a showroom greets with at
-- the first visit (bake/signs.py).
--
-- Goes with Dealership.asi, which knows the cars and moves the camera. They talk through the places of a few cameras
-- nobody looks through (src/box.h): eight say what to show, two what the player pressed. The plugin writes their numbers
-- into lib/dealership_box.luau and changes this file's last line, and VISE runs the script anew. Only money in BuckMe is
-- moved here, because only a script can: once for each order of the plugin's.

local Draw = require("ui_kit_draw")
local look = require("dealership_look") :: any
local languages = require("dealership_words") :: any
local box = require("dealership_box") :: any
local names = require("dealership_names") :: any
local signs = require("dealership_signs") :: any

local MINE, THEIRS = 271829, 314161
local SENT, TOTAL = 8, 10
local NEAR, LOOK, PAY, DONE = 1, 2, 3, 4 -- modes
local HOLD_MS = 1000
-- Seconds, measured on a recording of the game's own card: how long it takes to come and go, how long its rows are away between two
-- pages, and how long a button that was pressed stays pale. Its buttons are there at once, before the card.
local FADE, TURN, PALE = 0.12, 0.06, 0.2
local LONGEST_WAIT = 0.5 -- seconds for the blur: then without it
local BLUR = { key = "0x5B1D7C0DEA1B10C6", name = "dealership_blur" } -- vise-validate: ignore; a picture set, as in src/blur.h
local FONT, PARTS, LOGOS, EDGE = "font", "parts", "logos", "edge"
local WHITE, GREY, LIGHT, OFF = { 249, 249, 249 }, { 169, 169, 173 }, { 230, 230, 230 }, { 103, 103, 103 }
local INK, DARK_INK = { 17, 17, 17 }, { 32, 32, 44 }
local NO_BLUR = { 32, 32, 44, 0.45 }
local X = 1470 -- the card's left edge
local BOTTOM, PROMPT = 990, 52 -- the card's lower edge over one button, and what each more takes
local MAP_TOP = 868 -- the panel of a finished purchase stays above the small map

-- The sign: its middle is where the game writes the name of a city. Seconds in all, how long it goes, and the longest wait for its picture
local SIGN_MIDDLE, SIGN_TIME, SIGN_GOES, SIGN_WAIT = 182.5, 5.5, 0.45, 0.5
local ONE, NONE = { 1 }, { 0 }
-- GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV and ::_IS_TEXTURE_IN_DICT, by number as the library calls them: a name may not be found in the game
local DRAW_TURNED, IS_THERE = "0x9F47B86CD5A28148", "0x42128CC45D5AE796"
local SIGN_STRIP = 6 -- a slanted edge is made of strips this high
local SIGN_LEANS = 3 -- a part that leans: this high at least, for the game draws only so many pieces
local SIGN_LETTER, SIGN_LOGO, SIGN_GAP, SIGN_LETTERS = 87.5, 80.5, 14, 40 -- its letters, the car before them, what is between, and how many at most

local LUCIA = 2
local KINDS = 12
local MONEY_SAMPLE = 0x0B99BFBE -- a text of the game's with "5,000" and the sign in it
local BUY, BACK, PAID, REFUSED = 2, 3, 6, 7 -- events
-- What the player can press in each mode. EVENT is what the plugin is told.
-- "Back" is drawn here, over the game's own buttons. Made as one of them it worked but often wasn't drawn until the pause menu was
-- opened and closed (seen in the game with 2.0 to 2.0.2, whatever was tried). The same was seen of "Buy" with 2.0.5, and of the two that
-- pay with 2.1.1: they came late.
-- DRAWN: by us; such a button is the game's only when we can't draw.
local PROMPTS: { [number]: { any } } = {
    [NEAR] = { { words = "look", action = "INPUT_CONTEXT_X", hold = true, event = 1 } },
    [LOOK] = { { words = "buy", action = "INPUT_CONTEXT_A", hold = false, event = BUY, needs = "priced", drawn = true }, { words = "back", action = "INPUT_CONTEXT_B", hold = false, event = BACK, drawn = true } },
    [PAY] = {
        { words = "by_bank", action = "INPUT_CONTEXT_A", hold = true, event = 4, needs = "can_bank", drawn = true },
        { words = "by_cash", action = "INPUT_CONTEXT_X", hold = true, event = 5, needs = "can_cash", drawn = true },
        { words = "back", action = "INPUT_CONTEXT_B", hold = false, event = BACK, drawn = true },
    },
}
local ROW = 1036 -- the middle of the lowest button on the screen
local BACK_RIGHT, BACK_KEY = 1845.5, 1852 -- where its words end, with the room for their outline, and where its key begins
local RINGS, RINGS_IN_ROW = 64, 13 -- the pictures of the ring around a held button, from empty (0) to full
local KEYS = { "W", "A", "S", "D", "E", "F", "R", "C", "Q", "X", "ENTER", "SPACE", "SHIFT", "LSHIFT" }
local BUTTONS = { "A", "B", "X", "Y", "LB", "RB", "RS", "DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT" }

local ids: { number } = box.ids
local lang = if languages[box.lang] ~= nil then box.lang else "en"
local tongue: any = languages[lang] -- what the card says, and its picture (bake/words.json)
local money_style: any = nil -- the game's own, once it was read
local metric = true
local measured = 0.0 -- seconds since the screen's size was asked for
local seen = -1
local mode = 0
local beat = 0
local events = 0
local last_event = 0
local last_order: number? = nil -- nil: no message was read yet
local car: any = nil -- what the last message said
local broken = false -- an error stopped us: silent until the plugin has ended the view
local prompts: { any } = {} -- the buttons that are up
local prompt_owner: any = nil -- who was playing when they were made
local prompt_wait = 0.0
local can_draw = true
local told_after: number? = nil -- when to look whether the game keeps the buttons on
local released = false -- every button was let go since the mode changed
local pressed = false -- one press for each mode: the plugin answers with another
local silent_for = 0.0
local page = 1
local page_down = true
local shown: any = nil -- the card drawn last, to fade it out
local light = 0.0
local buttons_light = 0.0
local turning = 0.0 -- what is left of a turn of the page: the old card without its rows
local pale: { [string]: number } = {} -- the buttons just pressed
local holding: { [string]: number } = {} -- seconds a button that pays has been held
local waited = 0.0 -- for the blur
local turns, cards = 0, 0 -- pages turned and cards shown, 0 to 99: the plugin plays the game's sound at each
local bought: any = nil
local bought_light = 0.0
local greeting: any = nil -- the sign that is shown: which, its letters, since when, and for how long it has been ending
local keys: { [string]: number } = {} -- labels of our own words, made once each
local keyboard = true -- or the pad
local since_key = 0.0
local told: { [string]: boolean } = {}

local function log(message: string)
    if not told[message] then
        told[message] = true
        vise.log("dealership_inspect: " .. message)
    end
end

local function call(name: string, shape: string, ...: any): (boolean, any, any, any)
    return pcall(vise.native.call, name, shape, ...)
end

local function label(words: string): number?
    if keys[words] == nil then
        local ok, hash, why = pcall(vise.gameui.text_key, words)
        if not ok or type(hash) ~= "number" or hash == 0 then
            log("no label: " .. tostring(if ok then why else hash))
            return nil
        end
        keys[words] = hash
    end
    return keys[words]
end

-- The game's own words for a label, "" when it has none
local function words_of(hash: number): string
    if hash == 0 then
        return ""
    end
    local out = buffer.create(256)
    local ok, n = call("VISE::_GET_TEXT_LABEL", "u32,buf,i32->i32", hash, out, 256)
    if not ok or type(n) ~= "number" or n <= 0 then
        return ""
    end
    return buffer.readstring(out, 0, math.min(n, 255))
end

-- What parts the thousands, what stands before and after: as the game writes it, else as the language does
local function read_money()
    local text = string.gsub(string.gsub(words_of(MONEY_SAMPLE), "\194\160", " "), "\226\128\175", " ")
    local before, gap, space, after = string.match(text, "(%$?)5([%.,' ]?)000( ?)(%$?)")
    if before == "$" then
        money_style = { gap, "$", "" }
    elseif after == "$" then
        money_style = { gap, "", space .. "$" }
    end
end

local function grouped(n: number): string
    local text = string.format("%.0f", n)
    local gap = (money_style or tongue.money)[1]
    local out = ""
    while #text > 3 do
        out = gap .. string.sub(text, -3) .. out
        text = string.sub(text, 1, -4)
    end
    return text .. out
end

local function money(n: number): string
    local style = money_style or tongue.money
    return style[2] .. grouped(n) .. style[3]
end

-- Letters ---------------------------------------------------------------------

local function letters(words: string): { string }
    local out = {}
    for ch in string.gmatch(words, "[%z\1-\127\194-\244][\128-\191]*") do
        table.insert(out, ch)
    end
    return out
end

-- Those whose capital is not found by a rule
local CAPITALS: { [string]: string } = {
    ["ß"] = "SS", ["ą"] = "Ą", ["ć"] = "Ć", ["ę"] = "Ę", ["ł"] = "Ł", ["ń"] = "Ń", ["ś"] = "Ś", ["ź"] = "Ź", ["ż"] = "Ż", ["œ"] = "Œ", ["ÿ"] = "Ÿ",
}
-- Capitals of the letters the font has: Latin and Russian
local function capital(ch: string): string
    local a, b = string.byte(ch, 1, 2)
    if #ch == 1 then
        return string.upper(ch)
    elseif #ch ~= 2 then
        return ch
    elseif CAPITALS[ch] ~= nil then
        return CAPITALS[ch]
    elseif a == 0xD0 and b >= 0xB0 then
        return string.char(0xD0, b - 0x20)
    elseif a == 0xD1 and b <= 0x8F then
        return string.char(0xD0, b + 0x20)
    elseif a == 0xD1 and b == 0x91 then
        return string.char(0xD0, 0x81)
    elseif a == 0xC3 and b >= 0xA0 and b ~= 0xB7 then
        return string.char(0xC3, b - 0x20)
    end
    return ch
end

local function capitals(words: string): string
    local out = {}
    for _, ch in ipairs(letters(words)) do
        table.insert(out, capital(ch))
    end
    return table.concat(out)
end

-- A letter of the set, or one of this language's own: how much larger that is drawn than its picture, else nil
local function glyph_of(ch: string, set: string): (any, number?)
    local g = look.glyphs[set .. ch]
    if g ~= nil then
        return g, nil
    end
    local own = tongue.glyphs
    if own ~= nil and own[ch] ~= nil then
        return own[ch], look.sets[set].size / look.sets.a.size
    end
    return nil, nil
end

-- Calls draw(glyph, x, larger) for each letter and returns the width. Sizes in the picture are twice those on the screen.
local function lay(words: string, set: string, spacing: number, x: number, draw: any): number
    local s = look.sets[set]
    local at = 0.0
    local before = ""
    for _, ch in ipairs(letters(words)) do
        local g, larger = glyph_of(ch, set)
        if ch == " " then
            at += s.space / 2 + spacing
        elseif g ~= nil then
            if set == "a" or set == "n" then
                at += (look.kern[before .. ch] or 0) * s.size / 104 -- the pairs were measured at 52
            end
            if draw ~= nil then
                draw(g, x + at, larger)
            end
            at += g[1] / 2 * (larger or 1) + spacing
        else
            log("no letter " .. ch)
        end
        before = ch
    end
    return at
end

local function picture(which: string): any
    return Draw.picture("media/dealership_" .. which .. ".png", "dealership_" .. which)
end

local function all_there(words: string, set: string): boolean
    for _, ch in ipairs(letters(words)) do
        if ch ~= " " and glyph_of(ch, set) == nil then
            return false
        end
    end
    return true
end

-- How wide the words are, whoever draws them
local function width_of(words: string, set: string, spacing: number): number
    if not all_there(words, set) then
        local ok, wide = pcall(Draw.measure, words, look.sets[set].size / 2, "condensed", spacing)
        if ok and type(wide) == "number" then
            return wide
        end
    end
    return lay(words, set, spacing, 0, nil)
end

-- A name with letters we have no picture of, as a translated one of the game's could be: VISE's own letters, else what we have of it
local function write_theirs(words: string, set: string, x: number, y: number, color: any, spacing: number, right: boolean, most: number?): boolean
    local size = look.sets[set].size / 2
    return pcall(function()
        Draw.need_text(words)
        Draw.text(words, x, y - size * 0.7, { size = size, face = "condensed", color = color, capline = true, tracking = spacing, align = if right then "right" else "left", max_width = most })
    end)
end

-- RIGHT: x is where the words end. MOST: words wider than this are made narrower.
local function write(words: string, set: string, x: number, y: number, color: any, outline: any, more: any?)
    local font = picture(FONT)
    local s, f = look.sets[set], look.font
    local spacing = if more ~= nil and more.spacing ~= nil then more.spacing else look.at.spacing
    local wide = width_of(words, set, spacing)
    if not all_there(words, set) then
        if write_theirs(words, set, x, y, color, spacing, more ~= nil and more.right == true, if more ~= nil then more.most else nil) then
            return if more ~= nil and more.most ~= nil then math.min(wide, more.most) else wide
        end
        wide = lay(words, set, spacing, 0, nil)
    end
    local k = if more ~= nil and more.most ~= nil and wide > more.most then more.most / wide else 1
    local from = if more ~= nil and more.right then x - wide * k else x
    local function layer(first: number, c: any)
        lay(words, set, spacing, 0, function(g: any, at: number, larger: any)
            local u, v, w = g[first], g[first + 1], g[first + 2]
            if larger ~= nil then
                local a, tw, th = look.sets.a, tongue.w * 2, tongue.h * 2
                Draw.image(picture("words_" .. lang), from + (at - f.pad / 2 * larger) * k, y - a.up / 2 * larger, w / 2 * larger * k, a.cell / 2 * larger, c, { u / tw, v / th, (u + w) / tw, (v + a.cell) / th })
            else
                Draw.image(font, from + (at - f.pad / 2) * k, y - s.up / 2, w / 2 * k, s.cell / 2, c, { u / f.w, v / f.h, (u + w) / f.w, (v + s.cell) / f.h })
            end
        end)
    end
    if outline ~= nil then
        layer(5, outline)
    end
    layer(2, color)
    return wide * k
end

-- A piece of PARTS, or some of its height: from Y1 to Y2 of it, H high on the screen
local function part(name: string, x: number, y: number, y1: number?, y2: number?, h: number?, tint: any?)
    local p, size = look.part[name], look.parts
    local a, b = y1 or 0, y2 or p[4]
    Draw.image(picture(PARTS), x, y, p[3], h or (b - a), tint, { p[1] / size.w, (p[2] + a) / size.h, (p[1] + p[3]) / size.w, (p[2] + b) / size.h })
end

-- Words that are a picture: their size
local function sign_size(name: string): (number, number)
    local p = if tongue.part ~= nil then tongue.part[name] else look.part[name .. tongue.old]
    return p[3], p[4]
end

local function sign_words(name: string, x: number, y: number, tint: any?)
    if tongue.part == nil then
        part(name .. tongue.old, x, y, nil, nil, nil, tint)
        return
    end
    local p = tongue.part[name]
    Draw.image(picture("words_" .. lang), x, y, p[3], p[4], tint, { p[1] / tongue.w, p[2] / tongue.h, (p[1] + p[3]) / tongue.w, (p[2] + p[4]) / tongue.h })
end

local function input(name: string, ...: any): any
    local f = (vise.input :: any)[name]
    if type(f) ~= "function" then
        return nil
    end
    local ok, value = pcall(f, ...)
    return if ok then value else nil
end

-- Which of the two was used last. The game's own question for it (PAD::IS_USING_KEYBOARD_AND_MOUSE) always says no in this
-- build. A key may also reach us as a button of the pad, so the pad counts only when no key was down a moment ago.
local function notice_device(dt: number)
    since_key += dt
    for _, key in ipairs(KEYS) do
        if input("is_down", key) == true then
            keyboard, since_key = true, 0
            return
        end
    end
    if since_key > 0.5 then
        for _, button in ipairs(BUTTONS) do
            if input("pad_is_down", button) == true then
                keyboard = false
                return
            end
        end
    end
end

-- The car ---------------------------------------------------------------------

local function get(i: number): (number?, number, number)
    local asked, there = call("CAMERA::DOES_CAM_EXIST", "i32->b", ids[i])
    if not asked or there ~= true then
        return nil, 0, 0
    end
    local ok, x, y, z = call("CAMERA::GET_CAM_COORD", "i32->v3", ids[i])
    if not ok or type(x) ~= "number" then
        return nil, 0, 0
    end
    return x, y, z
end

local LOGO_OF = { ["Ü"] = "u", ["Ö"] = "o", ["Ä"] = "a", ["É"] = "e", ["È"] = "e", ["Ç"] = "c", ["Ñ"] = "n" }
local function logo_of(make: string): string?
    local key = ""
    for _, ch in ipairs(letters(capitals(make))) do
        local plain = LOGO_OF[ch] or string.lower(ch)
        if string.match(plain, "^%w$") then
            key ..= plain
        end
    end
    if look.logo[key] ~= nil then
        return key
    end
    for name in pairs(look.logo) do
        if #name >= 5 and string.sub(key, 1, #name) == name then -- "Western Motorcycle Company"
            return name
        end
    end
    if key ~= "" then
        log("no sign of " .. make)
    end
    return nil
end

-- The message as src/box.h sends it, in halves of 16 bits; nil when a camera is gone
local function read(): any
    local v: { number } = {}
    for i = 2, SENT do
        local x, y, z = get(i)
        if x == nil then
            return nil
        end
        for _, n in ipairs({ x, y, z }) do
            table.insert(v, math.floor(n + 0.5))
        end
    end
    local function both(i: number): number
        return v[i] + v[i + 1] * 65536
    end
    local flags = v[6]
    if money_style == nil then
        read_money()
    end
    local asked, kilometres = call("MISC::SHOULD_USE_METRIC_MEASUREMENTS", "->b")
    metric = not (asked and kilometres == false)
    log("the game counts in kilometres: " .. tostring(kilometres))
    local make, own = words_of(both(10)), words_of(both(13))
    if own == "" then
        own = names[both(13)] or ""
    end
    if make == "" and own == "" then
        own = tongue.say.car
    end
    return {
        price = both(1), order = v[3], bank = both(4), cash = both(7), buyer = v[9], kind = v[12], seats = v[15],
        speed = v[16], pull = v[17], top = v[18], mass = v[19], sign = v[20],
        priced = both(1) > 0, can_bank = flags % 2 == 1, can_cash = math.floor(flags / 2) % 2 == 1, paid_by_bank = math.floor(flags / 4) % 2 == 1,
        make = make, name = own, logo = logo_of(make),
    }
end

local function rows_of(c: any, which: number): { any }
    local out: { any } = {}
    local function text(words: string, value: string, poor: boolean?)
        table.insert(out, { words = tongue.say[words], value = value, poor = poor == true })
    end
    local function meter(words: string, value: number)
        if value > 0 then
            table.insert(out, { words = tongue.say[words], meter = math.min(value, 100) })
        end
    end
    local price = if c.priced then money(c.price) else tongue.say.unknown
    if which == PAY then
        text("price", price)
        text("bank", money(c.bank), not c.can_bank)
        text("cash", money(c.cash), not c.can_cash)
    elseif page == 1 then
        text("price", price)
        if c.buyer == 1 or c.buyer == LUCIA then -- the plugin registers it for either of them
            text("papers", tongue.say.included)
        end
        if c.kind >= 1 and c.kind <= KINDS then
            text("kind", tongue.say["k" .. c.kind])
        end
        if c.seats > 0 then
            text("seats", tostring(c.seats))
        end
    else
        meter("speed", c.speed)
        meter("pull", c.pull)
        if c.top > 0 then
            text("top", if metric then grouped(c.top) .. tongue.say.kmh else grouped(c.top * 0.621371) .. tongue.say.mph)
        end
        if c.mass > 0 then
            text("mass", if metric then grouped(c.mass) .. tongue.say.kg else grouped(c.mass * 2.20462) .. tongue.say.lb)
        end
        return out
    end
    if c.buyer == 1 or c.buyer == LUCIA then
        text("buyer", if c.buyer == LUCIA then tongue.say.lucia else tongue.say.jason)
    end
    return out
end

local function has_pages(c: any): boolean
    return c.speed > 0 or c.pull > 0 or c.top > 0 or c.mass > 0
end

-- Drawing ---------------------------------------------------------------------

-- The screen's shape, so that the card keeps its own on a wide one.
local function measure()
    measured = 0
    local ok, w, h = pcall(function()
        local bw, bh = buffer.create(8), buffer.create(8)
        vise.native.call("GRAPHICS::GET_ACTUAL_SCREEN_RESOLUTION", "buf,buf->", bw, bh)
        return buffer.readi32(bw, 0), buffer.readi32(bh, 0)
    end)
    if ok and w >= 640 and h >= 360 and w <= 16384 and h <= 16384 then
        Draw.set_screen(w, h)
        log("screen " .. w .. " x " .. h)
    else
        log("the screen's size isn't known: " .. tostring(w))
    end
end

-- Asking is what makes the game make the blur, so it is asked for on every tick the card is there.
local function blur_there(): boolean
    local ok, there = call("GRAPHICS::_IS_TEXTURE_IN_DICT", "u64,u32->b", BLUR.key, vise.joaat(BLUR.name))
    return ok and there == true
end

-- The dark back of a meter's figure, as wide as it needs: the slanted left end, then the rest
local function badge(words: string, right: number, y: number)
    local p, size = look.part.badge, look.parts
    local wide = lay(words, "m", look.at.spacing, 0, nil) + 7
    local function piece(x: number, w: number, from: number, to: number)
        Draw.image(picture(PARTS), x, y, w, p[4], nil, { (p[1] + from) / size.w, p[2] / size.h, (p[1] + to) / size.w, (p[2] + p[4]) / size.h })
    end
    piece(right - wide, 10, 0, 10)
    piece(right - wide + 10, wide - 10, 10, p[3] - 0.5)
end

local function draw_card(card: any, blurred: boolean)
    local at, dx = look.at, Draw.width() - 1920 -- it keeps to the right edge
    local x = X + dx
    local high = at.rows
    for _, r in ipairs(card.rows) do
        high += if r.meter ~= nil then at.meter.h else at.text.h
    end
    local top = card.bottom - high
    if blurred then -- the piece of the screen that is behind the card
        Draw.image(BLUR, x, top, 418, high, nil, { x / Draw.width(), top / 1080, (x + 418) / Draw.width(), card.bottom / 1080 })
    else
        Draw.rect(x, top, 418, high, NO_BLUR)
    end
    local head = look.part.head[4]
    part("head", x, top)
    local body = look.part.body[4]
    part("body", x, top + head, 0, 4)
    part("body", x, top + head + 4, 4, body - 4, high - head - 8)
    part("body", x, card.bottom - 4, body - 4, body)
    if card.logo ~= nil then
        local l = look.logo[card.logo]
        local cut = l[2] - at.logo[2] -- higher than the head: only what is inside of it is seen
        Draw.image(picture(LOGOS), dx + at.logo[1], top, l[3], head, { 255, 255, 255, 0.1 },
            { l[1] / look.logos.w, cut / look.logos.h, (l[1] + l[3]) / look.logos.w, (cut + head) / look.logos.h })
    end
    local left, right = dx + at.left, dx + at.right
    local first, second = card.make, card.name
    if first == "" then
        first, second = second, ""
    end
    write(capitals(first), "a", left, top + at.head[1], if second == "" then WHITE else GREY, nil, { most = right - left })
    write(capitals(second), "a", left, top + at.head[2], WHITE, nil, { most = right - left })
    if card.page ~= nil then
        part("dots" .. card.page, dx + at.dots[1], top + at.dots[2])
        part(if keyboard then "keyC" else "keyR3", dx + at.key[1], top + at.key[2])
    end
    if turning > 0 then
        return
    end
    local y = top + at.rows
    for i, r in ipairs(card.rows) do
        if r.meter ~= nil then
            write(capitals(r.words), "a", left, y + at.meter.base, LIGHT, DARK_INK, { most = right - left - 60 })
            badge(tostring(r.meter), right + 1, y + at.meter.badge)
            write(tostring(r.meter), "m", right, y + at.meter.base, LIGHT, DARK_INK, { right = true })
            Draw.rect(left - 1, y + at.meter.track, at.meter.w, at.meter.thick, { 249, 249, 249, 0.3 })
            Draw.rect(left - 1, y + at.meter.track, at.meter.w * r.meter / 100, at.meter.thick, WHITE)
            y += at.meter.h
        else
            local first_words, value = capitals(r.words), capitals(r.value)
            local wide, wide_value, room = width_of(first_words, "a", at.spacing), width_of(value, "a", at.spacing), right - left - 12
            local k = math.min(1, room / (wide + wide_value)) -- both are made narrower when they would meet
            write(first_words, "a", left, y + at.text.base, LIGHT, INK, { most = wide * k })
            write(value, "a", right, y + at.text.base, if r.poor then OFF else LIGHT, INK, { right = true, most = wide_value * k })
            if i < #card.rows then
                Draw.rect(left - 1, y + at.text.line, 394, 1.5, { 249, 249, 249, 0.2 })
            end
            y += at.text.h
        end
    end
end

-- HELD: nil for a button that is only pressed, or how much of the hold is done, 0 to 1
local function draw_button(name: string, sign: string, middle: number, tint: any?, held: number?)
    local dx, wide, high = Draw.width() - 1920, sign_size(name)
    sign_words(name, dx + BACK_RIGHT - wide, middle - high / 2, tint)
    if held ~= nil then
        local r, size, n = look.part.ring, look.parts, math.floor(math.clamp(held, 0, 1) * RINGS)
        local u, v = r[1] + n % RINGS_IN_ROW * r[3], r[2] + math.floor(n / RINGS_IN_ROW) * r[4]
        Draw.image(picture(PARTS), dx + BACK_KEY + 14 - r[3] / 2, middle - r[4] / 2, r[3], r[4], nil, { u / size.w, v / size.h, (u + r[3]) / size.w, (v + r[4]) / size.h })
    end
    if (pale[name] or 0) > 0 then
        sign ..= "Down"
    end
    part(sign, dx + BACK_KEY, middle - look.part[sign][4] / 2, nil, nil, nil, tint)
end

local function draw_bought(c: any)
    local b, x = look.at.bought, 32
    local top = MAP_TOP - b.h
    local edge = picture(EDGE)
    if edge ~= nil then
        -- Half a dot in from each side: at the very border the game mixes in the opposite one, which left a light line at the left
        Draw.image(edge, 0, 0, Draw.width(), 1080, nil, { 0.5 / 480, 0.5 / 270, 1 - 0.5 / 480, 1 - 0.5 / 270 })
    end
    sign_words("sticker", x, top + b.sticker)
    part(if c.paid_by_bank then "bank" else "cash", x, top + b.icon + (if c.paid_by_bank then 0 else 2))
    write(money(c.price), "p", x + 48, top + b.price, WHITE, INK, { spacing = 0 })
    write(capitals(if c.make ~= "" and c.name ~= "" then c.make .. " " .. c.name else c.make .. c.name), "n", x + 1, top + b.name, WHITE, INK, { spacing = b.spacing, most = 700 })
    sign_words("tip", x - 2, top + b.tip)
end

-- KEYS: one value, or time, value, time, value...
local function moment(keys: any, ms: number): number
    local last = #keys
    if last == 1 then
        return keys[1]
    elseif ms <= keys[1] then
        return keys[2]
    end
    for i = 3, last, 2 do
        if ms < keys[i] then
            return keys[i - 1] + (keys[i + 1] - keys[i - 1]) * (ms - keys[i - 2]) / (keys[i] - keys[i - 2])
        end
    end
    return keys[last]
end

-- A turned picture: the library has no call for it, so this is its own, as it makes it. X and Y are its middle.
local function turned(p: any, x: number, y: number, w: number, h: number, degrees: number, c: any, seen: number, uv: any)
    local a = math.floor(seen * 255 + 0.5)
    if Draw.state ~= nil and Draw.state.skipped then -- the second tick of one frame of the game: the library draws nothing either
        return
    end
    if a > 0 and w > 0 and h > 0 then
        local ok, why = call(DRAW_TURNED, "u64,u32,f32,f32,f32,f32,f32,i32,i32,i32,i32,f32,f32,f32,f32->", p.key, vise.joaat(p.name), x / Draw.width(), y / 1080, w / Draw.width(), h / 1080, math.rad(degrees), c[1], c[2], c[3], a, uv[1], uv[2], uv[3], uv[4])
        if not ok then
            log("a turned picture is not drawn: " .. tostring(why))
        end
    end
end

-- One picture of a part: M says where its middle is, how large, turned, seen and light it is now. COME: how well the whole sign is seen
local function put(sheet: any, s: any, pic: any, m: any, clip: any, ms: number, come: number, dark: any)
    local w, h = pic[7] * m.sx, pic[8] * m.sy
    if w < 0.05 or h < 0.05 or m.a <= 0.003 then
        return
    end
    local light = math.floor(255 * m.b + 0.5)
    local dx, dy = pic[5] * m.sx, pic[6] * m.sy
    local u, v, uw, vh = pic[1] / s.w, pic[2] / s.h, pic[3] / s.w, pic[4] / s.h
    dark = dark and m.a < 0.99 -- half seen: its own shadow shows through it
    if math.abs(m.turn) > 0.05 then
        local cos, sin = math.cos(math.rad(m.turn)), math.sin(math.rad(m.turn))
        for i = if dark then 1 else 2, 2 do
            local c = if i == 1 then { 17, 17, 17 } else { light, light, light }
            turned(sheet, m.x + dx * cos - dy * sin, m.y + dx * sin + dy * cos, w, h, m.turn, c, m.a * come, { u, v, u + uw, v + vh })
        end
        return
    end
    local tint = { light, light, light, m.a }
    local x, y = m.x + dx - w / 2, m.y + dy - h / 2
    if clip == nil then
        -- a part that leans: strips, each a little further to the side
        local function lay(c: any, least: number)
            if math.abs(m.lean) * h < 0.5 then
                Draw.image(sheet, x, y, w, h, c, { u, v, u + uw, v + vh })
                return
            end
            -- counted from the part's middle, so that its strips and those of its face without the shadow lie alike
            local step = math.max(0.6 / math.abs(m.lean), least) * (if greeting.ending > 0 then 3 else 1) -- going, for the card comes: fewer pieces
            local i, top = math.floor((y - m.y) / step), y
            while top < y + h - 0.01 do
                local low = math.min(y + h, m.y + (i + 1) * step)
                if low - top > 0.01 then
                    Draw.image(sheet, x + m.lean * (i + 0.5) * step, top, w, low - top, c, { u, v + vh * (top - y) / h, u + uw, v + vh * (low - y) / h })
                end
                i += 1
                top = low
            end
        end
        if dark then
            lay({ 17, 17, 17, m.a }, SIGN_LEANS * 6)
        end
        lay(tint, SIGN_LEANS)
        return
    end
    local middle = Draw.width() / 2
    local left, right = middle + moment(clip.l, ms), middle + moment(clip.r, ms)
    local top, low = math.max(y, clip.top), math.min(y + h, clip.low)
    -- where the edges are at the height Y; an edge that is past the part all the way down needs no strips
    local lean = math.abs(clip.slant) * (clip.low - clip.top)
    local whole = clip.slant == 0 or (left + lean <= x or left - lean >= x + w) and (right - lean >= x + w or right + lean <= x)
    local step = if whole then low - top else SIGN_STRIP
    while top < low - 0.01 do
        local bottom = math.min(low, top + step)
        local shift = clip.slant * ((top + bottom) / 2 - clip.top)
        local from, to = math.max(x, left + shift), math.min(x + w, right + shift)
        if to - from > 0.05 then
            Draw.image(sheet, from, top, to - from, bottom - top, tint, { u + uw * (from - x) / w, v + vh * (top - y) / h, u + uw * (to - x) / w, v + vh * (bottom - y) / h })
        end
        top = bottom
    end
end

-- The sign of a showroom with one of its own, MS after it began
local function draw_own(s: any, sheet: any, ms: number, come: number)
    local middle = Draw.width() / 2
    local function at(p: any): any
        return { x = middle + moment(p.x, ms), y = moment(p.y, ms), sx = moment(p.sx or ONE, ms), sy = moment(p.sy or ONE, ms), turn = moment(p.turn or NONE, ms), lean = moment(p.lean or NONE, ms), a = moment(p.a or ONE, ms), b = moment(p.b or ONE, ms) }
    end
    local calm = ms >= s.calm
    local there = false
    for i, p in ipairs(s.parts) do
        if p.kind ~= "own" then
            if ms < s.gone then
                put(sheet, s, p.pic, at(p), p.clip, ms, come)
            end
        elseif not calm then
            put(sheet, s, p.pic, at(p), p.clip, ms, come, p.dark)
            local after = s.parts[i + 1]
            if p.over ~= nil and (after == nil or after.over == nil) then -- the last of a row: now all of it without the shadows
                local from = i
                while from > 1 and s.parts[from - 1].over ~= nil do
                    from -= 1
                end
                for k = from, i do
                    local m = at(s.parts[k])
                    if m.a >= 0.99 then -- twice half seen would be more than half
                        put(sheet, s, s.parts[k].over, m, nil, ms, come)
                    end
                end
            end
        elseif not there then
            there = true
            put(sheet, s, s.whole, { x = middle, y = 0, sx = 1, sy = 1, turn = 0, lean = 0, a = 1, b = 1 }, nil, ms, come)
        end
    end
end

-- Calls draw(glyph, x, which) for each letter of the sign, K times as large as in the picture, and returns the width; nil when a letter isn't there
local function lay_sign(words: any, k: number, x: number, draw: any): number?
    local s = signs.sun
    local at = 0.0
    local before = ""
    for i, ch in ipairs(words) do
        local g = s.glyphs[ch]
        if ch == " " then
            at += s.space * k
        elseif g == nil then
            return nil
        else
            at += (s.kern[before .. ch] or 0) * k
            if draw ~= nil then
                draw(g, x + at, i)
            end
            at += g[1] * k
        end
        before = ch
    end
    return at
end

-- The name of a showroom the user added, in the colours of a sunset: the car drives past from the right, and the letters light up behind it
local function draw_letters(words: any, ms: number)
    local s = signs.sun
    local size = math.min(SIGN_LETTER, 1295 / math.max(1, #words))
    local wide = lay_sign(words, size / s.size, 0, nil)
    local most = Draw.width() * 0.9 - SIGN_LOGO - SIGN_GAP
    if wide == nil then -- letters of a language the picture hasn't
        local name = table.concat(words)
        pcall(function()
            Draw.need_text(name)
            Draw.text(name, Draw.width() / 2 - math.min(Draw.measure(name, size, "condensed"), most) / 2, SIGN_MIDDLE - size * 0.35, { size = size, face = "condensed", color = { 249, 249, 249, math.min(1, ms / 300) }, capline = true, max_width = most })
        end)
        return
    end
    if wide > most then
        size = size * most / wide
        wide = most
    end
    local sheet, k = picture("sunset"), size / s.size
    local all = SIGN_LOGO + SIGN_GAP + wide
    local left, top = (Draw.width() - all) / 2, SIGN_MIDDLE - size / 2
    local from = left + SIGN_LOGO + SIGN_GAP
    local larger, logo_top = SIGN_LOGO / s.logo, SIGN_MIDDLE - SIGN_LOGO / 2
    -- the car: 1.35 s, slowly off and slowly to its place
    local way = math.clamp(ms / 1350, 0, 1)
    way = way * way * (3 - 2 * way)
    local car_x = left + moment({ 0, all + 105, 0.15, all - 35, 0.9, -6.3, 1, 0 }, way)
    local car_seen = math.min(1, way / 0.15)
    local step = math.min(85, 1000 / #words)
    local function lit(i: number): number -- 0 to 1: how far a letter has come, the last one first
        return math.clamp((ms - 330 - (#words - i) * step) / 500, 0, 1)
    end
    local function soft(c: any, down: number, seen: any)
        lay_sign(words, k, from, function(g: any, x: number, i: number)
            local a = seen(lit(i))
            if a > 0 then
                Draw.image(sheet, x - (s.edge + s.soft) * k, top - (s.up + s.soft) * k + down, g[7] * 2 * k, s.low * 2 * k, { c[1], c[2], c[3], c[4] * a }, { g[5] / s.w, g[6] / s.h, (g[5] + g[7]) / s.w, (g[6] + s.low) / s.h })
            end
        end)
    end
    local function seen_of(u: number): number
        return math.min(1, u / 0.4)
    end
    local m = s.mark
    if car_seen > 0 then
        Draw.image(sheet, car_x - s.soft * larger, logo_top - s.soft * larger + 2, m[7] * 2 * larger, s.low * 2 * larger, { 17, 17, 17, 0.85 * car_seen }, { m[5] / s.w, m[6] / s.h, (m[5] + m[7]) / s.w, (m[6] + s.low) / s.h })
    end
    soft({ 17, 17, 17, 0.85 }, 2, seen_of)
    lay_sign(words, k, from, function(g: any, x: number, i: number)
        local a = seen_of(lit(i))
        if a > 0 then
            Draw.image(sheet, x - s.edge * k, top - s.up * k, g[4] * k, s.high * k, { 255, 255, 255, a }, { g[2] / s.w, g[3] / s.h, (g[2] + g[4]) / s.w, (g[3] + s.high) / s.h })
        end
    end)
    soft({ 255, 255, 255, 0.6 }, 0, function(u: number)
        return if u > 0 and u < 1 then seen_of(u) * (1 - u) else 0
    end)
    if car_seen > 0 then
        Draw.image(sheet, car_x, logo_top, SIGN_LOGO, SIGN_LOGO, { 255, 255, 255, car_seen }, { m[2] / s.w, m[3] / s.h, (m[2] + m[4]) / s.w, (m[3] + m[4]) / s.h })
    end
end

local function sign_picture(): any
    return picture(if signs.signs[greeting.sign] ~= nil then "sign_" .. greeting.sign else "sunset")
end

-- Whether the sign may begin: the game takes a moment to have a new picture
local function sign_ready(): boolean
    if greeting.waited >= SIGN_WAIT then
        return true
    end
    local p = sign_picture()
    if p == nil then
        return true
    end
    local ok, there = call(IS_THERE, "u64,u32->b", p.key, vise.joaat(p.name))
    return ok and there == true
end

local function draw_sign()
    local come = math.min(1, (SIGN_TIME - greeting.at) / SIGN_GOES) * (1 - greeting.ending / PALE)
    local sheet = sign_picture()
    if come <= 0 or sheet == nil or greeting.at <= 0 then
        return
    end
    Draw.set_alpha(come)
    local own = signs.signs[greeting.sign]
    if own ~= nil then
        draw_own(own, sheet, greeting.at * 1000, come)
    elseif #greeting.words > 0 then
        draw_letters(greeting.words, greeting.at * 1000)
    end
    log("sign " .. greeting.sign .. " is drawn")
end

-- SIGN: what the plugin says now, 0 for none
local function greet(sign: number)
    if sign == 0 then
        if greeting ~= nil then
            greeting.over = true
        end
    elseif greeting == nil or greeting.over or greeting.sign ~= sign then
        local words: any = {}
        local own = #signs.signs
        if sign > own then -- of a showroom the user added: the plugin has written its name into dealership_box
            for i, ch in ipairs(letters(capitals((box.signs or {})[sign - own] or ""))) do
                if i <= SIGN_LETTERS then
                    table.insert(words, ch)
                end
            end
        end
        greeting = { sign = sign, words = words, at = 0.0, waited = 0.0, ending = 0.0, over = false }
        measure()
    end
end

local function draw(dt: number)
    local viewing = (mode == LOOK or mode == PAY) and car ~= nil
    turning = math.max(0, turning - dt)
    for name, left in pairs(pale) do
        pale[name] = math.max(0, left - dt)
    end
    if viewing and (turning <= 0 or shown == nil) then
        local paged = mode == LOOK and has_pages(car)
        if not paged then
            page = 1
        end
        shown = { rows = rows_of(car, mode), bottom = BOTTOM - PROMPT * (#PROMPTS[mode] - 1), make = car.make, name = car.name, logo = car.logo, page = if paged then page else nil, back = ROW - PROMPT * (#PROMPTS[mode] - 1), buy = mode == LOOK, priced = car.priced == true, can_bank = car.can_bank == true, can_cash = car.can_cash == true }
    end
    if mode == DONE and car ~= nil then
        bought = car
    end
    local blurred = false
    if viewing or light > 0 then
        blurred = blur_there()
        waited += dt
    else
        waited = 0
    end
    if viewing then
        if light <= 0 and buttons_light <= 0 then
            measure()
        end
        buttons_light = if car.order == 0 then 1 else 0 -- none during an order, nor in the fade after it
    else
        buttons_light = math.max(0, buttons_light - dt / FADE)
    end
    if viewing and (blurred or waited > LONGEST_WAIT) then
        if light <= 0 then
            log(if blurred then "over the game's blur" else "no blur: over a dark back")
            cards = (cards + 1) % 100
        end
        light = math.min(1, light + dt / FADE)
    elseif not viewing then
        light = math.max(0, light - dt / FADE)
    end
    if mode == DONE and light <= 0 then
        if bought_light <= 0 then
            measure()
        end
        bought_light = math.min(1, bought_light + dt / FADE / 2)
    elseif mode ~= DONE then
        bought_light = math.max(0, bought_light - dt / FADE / 2)
    end
    if greeting ~= nil then
        local ok, ready = pcall(sign_ready)
        if greeting.at > 0 or not ok or ready then
            greeting.at = greeting.at + math.min(dt, 0.1) -- a long tick: a pause
        else
            greeting.waited = greeting.waited + dt
        end
        if greeting.over or mode >= LOOK then
            greeting.ending = greeting.ending + dt
        end
        if greeting.at >= SIGN_TIME or greeting.ending >= PALE then
            greeting = nil
        end
    end
    if ((light <= 0 and buttons_light <= 0) or shown == nil) and (bought_light <= 0 or bought == nil) and greeting == nil then
        return
    end
    measured += dt
    if measured >= 1 then -- the window may have changed its size meanwhile
        measure()
    end
    if tongue.part ~= nil and picture("words_" .. lang) == nil then
        log("no picture of the words in " .. lang .. ": in English")
        lang, tongue = "en", languages.en
    end
    Draw.begin_frame(dt)
    can_draw = false
    if Draw.backend() ~= "game" then
        log("not drawn: the game's own drawing isn't there (" .. tostring(Draw.backend()) .. ")")
    elseif picture(FONT) == nil or picture(PARTS) == nil or picture(LOGOS) == nil then
        log("not drawn: no pictures")
    else
        can_draw = true
        if light > 0 and shown ~= nil then
            Draw.set_alpha(light)
            draw_card(shown, blurred)
        end
        if buttons_light > 0 and shown ~= nil then
            Draw.set_alpha(buttons_light)
            if car == nil or car.order == 0 then
                draw_button("back", if keyboard then "keyR" else "keyB", shown.back)
                if shown.buy then
                    draw_button("buy", if keyboard then "keyShift" else "keyA", ROW, if shown.priced then nil else OFF)
                else
                    local whole = HOLD_MS / 1000
                    draw_button("by_cash", if keyboard then "keySpace" else "keyX", ROW - PROMPT, if shown.can_cash then nil else OFF, (holding.by_cash or 0) / whole)
                    draw_button("by_bank", if keyboard then "keyShift" else "keyA", ROW, if shown.can_bank then nil else OFF, (holding.by_bank or 0) / whole)
                end
            end
        end
        if bought_light > 0 and bought ~= nil then
            Draw.set_alpha(bought_light)
            draw_bought(bought)
        end
        if greeting ~= nil then
            local ok, why = pcall(draw_sign) -- the card and the buttons go on without it
            if not ok then
                log("no sign: " .. tostring(why))
                greeting = nil
            end
            Draw.set_alpha(1)
        end
        if light >= 1 or bought_light >= 1 then
            log((if light >= 1 then "a card" else "the purchase") .. " is drawn, pieces " .. math.ceil(Draw.count() / 50) * 50 .. " at most")
        end
        Draw.set_alpha(1)
    end
    Draw.end_frame()
end

-- Buttons ---------------------------------------------------------------------

local function player(): any
    local ok, ped = call("PLAYER::PLAYER_PED_ID", "->h")
    return if ok then ped else nil
end

-- BOX_GONE: the plugin's cameras are not there. With another player too a save was loaded: the buttons went with it, and their
-- numbers may be the game's by now. Another player alone is only a switch of character, and the buttons are still ours.
local function drop_prompts(box_gone: boolean?)
    if #prompts > 0 and not (box_gone and player() ~= prompt_owner) then
        for _, p in ipairs(prompts) do
            local ok, valid = call("HUD::_UI_PROMPT_IS_VALID", "i32->b", p.id)
            if ok and valid == true then
                call("HUD::_UI_PROMPT_DELETE", "i32->", p.id)
            end
        end
    end
    prompts = {}
end

local function control(action: string): boolean
    local ok, down = call("PAD::IS_CONTROL_PRESSED", "i32,u32->b", 0, vise.joaat(action))
    return ok and down == true
end

local function back_down(): boolean
    return control("INPUT_CONTEXT_B") or input("is_down", "R") == true or input("pad_is_down", "B") == true
end

-- Read by itself too: whether the game tells of its control with no button of its own on it isn't known. A key of the keyboard can come as a button of the pad too
local function buy_down(): boolean
    return control("INPUT_CONTEXT_A") or input("is_down", "SHIFT") == true or input("is_down", "LSHIFT") == true or (not keyboard and input("pad_is_down", "A") == true)
end

local function cash_down(): boolean
    return control("INPUT_CONTEXT_X") or input("is_down", "SPACE") == true or (not keyboard and input("pad_is_down", "X") == true)
end

-- The buttons the game shows for us in this mode
local function game_prompts(): { any }
    local out: { any } = {}
    for _, w in ipairs(PROMPTS[mode]) do
        if not (w.drawn and can_draw) then
            table.insert(out, w)
        end
    end
    return out
end

local function make_prompts()
    prompt_owner = player()
    for _, w in ipairs(game_prompts()) do
        local words = label(tongue.say[w.words])
        local ok, id = false, nil :: any
        if words ~= nil then
            ok, id = call("HUD::_UI_PROMPT_REGISTER_BEGIN", "->i32")
        end
        if not ok or type(id) ~= "number" or id == 0 then
            log("the game made no button")
            drop_prompts()
            prompt_wait = 1
            return
        end
        call("HUD::_UI_PROMPT_SET_CONTROL_ACTION", "i32,u32->i32", id, vise.joaat(w.action))
        call("HUD::UI_PROMPT_SET_TEXT", "i32,u32->", id, words)
        if w.hold then
            call("HUD::UI_PROMPT_SET_HOLD_MODE", "i32,i32->", id, HOLD_MS)
        else
            call("HUD::_UI_PROMPT_SET_STANDARD_MODE", "i32,i32->", id, 0)
        end
        call("HUD::_UI_PROMPT_END_REGISTRATION", "i32->", id)
        local enabled = w.needs == nil or (car ~= nil and car[w.needs] == true)
        call("HUD::_UI_PROMPT_SET_ENABLED", "i32,b->", id, enabled)
        call("HUD::_UI_PROMPT_SET_VISIBLE", "i32,b->", id, true)
        table.insert(prompts, { id = id, what = w, enabled = enabled, held = 0.0 })
    end
    log("buttons made for step " .. mode)
    told_after = 1
end

local function say(event: number)
    events += 1
    last_event = event
end

-- A button still down from the step before must not press one of the next: none is made until all are up.
local function keep_prompts(dt: number)
    if PROMPTS[mode] == nil then
        return
    end
    if dt >= 0.5 then -- a pause: what closed its menu must be let go before it counts here
        released, holding = false, {}
    end
    if pressed then -- the plugin answers with another step; if it doesn't, the buttons come back
        silent_for += dt
        if silent_for < 1.5 then
            return
        end
        pressed, released, holding = false, false, {}
    end
    if not released then
        released = not (cash_down() or buy_down() or back_down())
        if not released then
            return
        end
    end
    if can_draw and mode ~= NEAR and dt < 0.5 and back_down() then -- first: it must work though the game makes no buttons
        vise.log("dealership_inspect: back, the plugin is told")
        say(BACK)
        pale.back = PALE
        drop_prompts()
        pressed, silent_for = true, 0
        return
    end
    if can_draw and mode == LOOK and buttons_light > 0 and dt < 0.5 and car ~= nil and car.priced == true and buy_down() then
        vise.log("dealership_inspect: buy, the plugin is told")
        say(BUY)
        pale.buy = PALE
        drop_prompts()
        pressed, silent_for = true, 0
        return
    end
    if can_draw and mode == PAY and buttons_light > 0 and car ~= nil then -- only what was held all the time pays, and not two at once
        local bank_held, cash_held = buy_down(), cash_down()
        for _, w in ipairs(PROMPTS[PAY]) do
            if w.hold then
                local mine, other = bank_held, cash_held
                if w.words == "by_cash" then
                    mine, other = cash_held, bank_held
                end
                local held = if mine and not other and car[w.needs] == true then (holding[w.words] or 0) + math.min(dt, 0.1) else 0
                holding[w.words] = held
                if held >= HOLD_MS / 1000 then
                    vise.log("dealership_inspect: " .. w.words .. ", the plugin is told")
                    say(w.event)
                    pale[w.words] = PALE
                    drop_prompts()
                    pressed, silent_for = true, 0
                    return
                end
            end
        end
    else
        holding = {} -- a part of a hold from before doesn't count
    end
    for _, p in ipairs(prompts) do
        local ok, valid = call("HUD::_UI_PROMPT_IS_VALID", "i32->b", p.id)
        if ok and valid ~= true then -- the game took it: all are made anew, and only those still ours are deleted
            drop_prompts()
            prompt_wait = 1
            break
        end
    end
    if #prompts > 0 and told_after ~= nil then
        told_after -= dt
        if told_after <= 0 then
            told_after = nil
            local list = {}
            for _, p in ipairs(prompts) do
                local _, on = call("HUD::_UI_PROMPT_IS_PROMPT_ENABLED", "i32->b", p.id)
                table.insert(list, p.what.words .. (if on == true then " on" else " off"))
            end
            log("buttons a second later: " .. table.concat(list, ", "))
        end
    end
    prompt_wait -= dt
    if #prompts ~= #game_prompts() then
        if prompt_wait <= 0 then
            local again = #prompts > 0
            drop_prompts()
            if again then -- we can draw no more, or again: not on every tick
                prompt_wait = 1
                return
            end
            make_prompts()
        end
        return
    end
    for _, p in ipairs(prompts) do
        local enabled = p.what.needs == nil or (car ~= nil and car[p.what.needs] == true)
        if enabled ~= p.enabled then
            p.enabled = enabled
            call("HUD::_UI_PROMPT_SET_ENABLED", "i32,b->", p.id, enabled)
        end
        local _, down = call("HUD::_UI_PROMPT_IS_PRESSED", "i32->b", p.id)
        local held = down == true or control(p.what.action)
        p.held = if held and enabled and dt < 0.5 then p.held + math.min(dt, 0.1) else 0 -- a long tick: a pause, held anew
        local done = p.held > 0
        if p.what.hold then -- only a button that was really held all the time counts, never a ring alone
            local _, full = call("HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED", "i32->b", p.id)
            local hold = HOLD_MS / 1000
            done = p.held >= hold + 0.2 or (full == true and p.held >= hold * 0.9)
        end
        if done then
            vise.log("dealership_inspect: " .. p.what.words .. ", the plugin is told")
            say(p.what.event)
            drop_prompts()
            pressed, silent_for = true, 0
            return
        end
    end
end

local function turn_page()
    local down = input("is_down", "C") == true or input("pad_is_down", "RS") == true
    if down and not page_down and mode == LOOK and car ~= nil and has_pages(car) then
        page = 3 - page
        turning = TURN
        turns = (turns + 1) % 100
    end
    page_down = down
end

local function axis(name: string): number
    local v = input("pad_axis", name)
    return if type(v) == "number" and v == v then math.clamp(v, -1, 1) else 0
end

-- Money -----------------------------------------------------------------------

-- Once for each order. A script that was run anew can't know whether it did this one: it leaves it, and the plugin sees by
-- the account itself what became of it.
local function pay(order: number, price: number)
    if last_order == nil then
        last_order = order
        if order ~= 0 then
            log("run anew in the middle of an order: left alone")
        end
        return
    end
    if order == last_order then
        return
    end
    last_order = order
    if order == 0 or price <= 0 then
        return
    end
    local ok, taken = call("VISE::_BANK_DEBIT", "i64->i64", price)
    vise.log("dealership_inspect: order " .. order .. " for " .. string.format("%.0f", price) .. ": " .. tostring(taken))
    if ok and type(taken) == "number" then
        if taken == price then
            return say(order * 10 + PAID)
        elseif taken > 0 then -- it takes all or nothing, as far as is known
            call("VISE::_BANK_CREDIT", "i64->i64", taken)
        end
    end
    say(order * 10 + REFUSED)
end

--------------------------------------------------------------------------------

local function enter(wanted: number)
    if mode ~= wanted then
        drop_prompts()
        released, pressed, prompt_wait, holding = false, false, 0, {}
        if mode ~= PAY then
            page = 1
        end
        turning = 0
        mode = wanted
    end
end

local function step(dt: number)
    if #ids ~= TOTAL or not vise.native.available() then
        return
    end
    -- Only cameras that hold the plugin's mark are ours: after a loaded save a number may be the game's own camera
    local sequence, wanted, mark = get(1)
    local _, _, theirs = get(TOTAL)
    if sequence == nil or mark ~= MINE or theirs ~= THEIRS then
        mode = 0
        greet(0)
        drop_prompts(true)
        return
    end
    if broken then
        if wanted ~= 0 then
            return
        end
        broken = false
    end
    if sequence ~= seen then
        seen = sequence
        local now = read()
        if now ~= nil then
            if wanted >= LOOK then
                car = now
            end
            enter(wanted)
            greet(now.sign)
            pay(now.order, now.price)
        end
    end
    notice_device(dt)
    turn_page()
    if car == nil or car.order == 0 or mode < LOOK then
        keep_prompts(dt)
    end
    beat = (beat + 1) % 100000
    call("CAMERA::SET_CAM_COORD", "i32,v3,b->", ids[TOTAL], axis("RX") + turns * 10, axis("RY") + cards * 10, THEIRS, false)
    call("CAMERA::SET_CAM_COORD", "i32,v3,b->", ids[TOTAL - 1], beat, events, last_event, false)
end

-- An error must not leave the player in the view: the plugin ends it when it hears no beat.
vise.on_tick(function(dt: number)
    local ok, why = pcall(step, dt)
    if ok then
        ok, why = pcall(draw, dt)
        if not ok then
            pcall(Draw.set_alpha, 1)
            pcall(Draw.end_frame)
        end
    end
    if not ok then
        log("stopped by an error: " .. tostring(why))
        mode, light, buttons_light, bought_light, turning, greeting = 0, 0, 0, 0, 0, nil
        broken = true
        pcall(drop_prompts)
    end
end)

vise.on_unload(function(reason: string)
    if reason ~= "shutdown" then
        pcall(drop_prompts)
        for _, hash in pairs(keys) do
            pcall(vise.gameui.text_key_release, hash)
        end
    end
end)

log("loaded")
-- box: 0
