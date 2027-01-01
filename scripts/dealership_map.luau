--!strict
-- The showrooms on the pause map: a section of their own, "Dealerships", with the game's showroom icon and each one's name, and the
-- same icons on the map before any section is opened. One under the map's fog is not shown until the player opens it.
--
-- Goes with Dealership.asi, which writes what to show into lib/dealership_rooms.luau: while the mod is on, header is
-- "MD1|count|check|section name" and rooms holds "x|y|z|name" for each; off, both are empty. It then changes this
-- file's last line, and VISE runs the script anew. There is no switch here, it is the mod's own in F4.

local GameUI = require("game_ui")
local map = GameUI.map
local list = require("dealership_rooms") :: any

local NAME = "moddev_dealership"
local ICON = "media/dealership_map.png" -- the section's picture, from the scripts folder
local SHOWROOM = vise.joaat("blip_store_car_showroom") -- the game's own icon of a showroom, made for the style below
-- The game's style of its clothes, gun and car mod shops, a bubble with a tail. The car rentals' one (0xC8A4C90E) is for the
-- small "ambient" icons, and was not on the map from afar. Naming a style is also what keeps a marker on the map outside our
-- section: with a section and no style of the game's, VISE shows it in the section only.
local SHOPS = 0xB10E6543
local MAX_ROOMS = 40
local UNSEEN_TRIES = 3
local KEPT = "moddev_dealership_blips" -- in vise.storage: every marker made and not seen gone yet
local LEFT_WAIT = 15 -- seconds the new markers wait for the old ones to go
local MAIN_MAP = 0 -- which fog is asked about; the names of others, if there are any, aren't known
local FOG_TRIES = 10 -- how often the fog is asked about the player's own place before every showroom is shown
local FOG_REST = 30 -- and how many seconds apart it is asked after that
local CLOSED_TIMES = 3 -- a marker goes only when the fog is said to be back that many times in a row
local AT_ONCE = 10 -- VISE stops a tick that takes too long: the others come a second later

type Room = { name: string, x: number, y: number, z: number, blip: number?, seen: boolean, tries: number, closed: number }

local shown: string? = nil -- the text that what is on the map was made from
local title = ""
local rooms: { Room } = {}
local row: number? = nil
local style: number? = nil
local left: { Room } = {} -- markers to take away: from the last run of this script, or refused so far
local waited = 0
local kept = ""
local since = 1
local fog_known = false -- the game called the player's own place open once: its other answers can be believed
local fog_asked = 0
local fog_rest = 0
local open_before = -1
local told: { [string]: boolean } = {}

local function log(message: string)
    vise.log("dealership_map: " .. message)
end

-- The same trouble every second is one line
local function log_once(message: string)
    if not told[message] then
        told[message] = true
        log(message)
    end
end

local function parse(header: string)
    local count, name = string.match(header, "^MD1|(%d+)|%d+|(.+)$")
    title = (name or "") :: string
    rooms = {}
    for i = 1, math.min(tonumber(count) or 0, MAX_ROOMS) do
        local x, y, z, words = string.match(tostring(list.rooms[i]), "^([^|]+)|([^|]+)|([^|]+)|(.+)$")
        local nx, ny, nz = tonumber(x or ""), tonumber(y or ""), tonumber(z or "")
        if nx ~= nil and ny ~= nil and nz ~= nil and words ~= nil then
            table.insert(rooms, { name = words, x = nx, y = ny, z = nz, blip = nil, seen = false, tries = 0, closed = 0 })
        else
            log("showroom " .. i .. " could not be read")
        end
    end
end

-- Where the game has the marker of that number: at the showroom, nowhere, or somewhere else, which makes it the
-- game's own by now (a loaded save takes ours away). DOES_BLIP_EXIST only knows the calling script's.
local function look(room: Room): "ours" | "gone" | "other" | "unknown"
    local ok, x, y, z = pcall(vise.native.call, "MAP::GET_BLIP_COORDS", "i32->v3", room.blip)
    if not ok or type(x) ~= "number" or type(y) ~= "number" then
        return "unknown"
    end
    if x == 0 and y == 0 and z == 0 then
        return "gone"
    end
    return if math.abs(x - room.x) < 1 and math.abs(y - room.y) < 1 then "ours" else "other"
end

-- The game only removes a marker under the game script that made it, which may be some ticks later, and VISE may have
-- run this script anew by then. So the numbers and places are kept, and each is looked for until it is gone.
local function remember()
    local parts = {}
    for _, room in left do
        table.insert(parts, string.format("%d,%.1f,%.1f", room.blip :: number, room.x, room.y))
    end
    for _, room in rooms do
        if room.blip ~= nil then
            table.insert(parts, string.format("%d,%.1f,%.1f", room.blip :: number, room.x, room.y))
        end
    end
    local text = table.concat(parts, ";")
    if text ~= kept then
        kept = text
        if vise.storage.set(KEPT, text) == false then
            log_once("the markers' numbers could not be kept")
        end
    end
end

local function recall()
    local text = vise.storage.get(KEPT)
    if type(text) ~= "string" then
        return
    end
    kept = text
    for id, x, y in string.gmatch(text, "(%-?%d+),(%-?[%d%.]+),(%-?[%d%.]+)") do
        local blip, nx, ny = tonumber(id), tonumber(x), tonumber(y)
        if blip ~= nil and nx ~= nil and ny ~= nil then
            table.insert(left, { name = "", x = nx, y = ny, z = 0, blip = blip, seen = false, tries = 0, closed = 0 })
        end
    end
end

local function clean()
    local still = {}
    for _, room in left do
        local state = look(room)
        if state == "ours" then
            GameUI.remove_blip(room.blip :: number)
        end
        if state == "ours" or state == "unknown" then
            table.insert(still, room)
        end
    end
    left = still
    waited = if #left > 0 then waited + 1 else 0
end

-- On a reload the library may have taken its things away before us
local function already_gone(why: string?): boolean
    return string.find(why or "", "no map ", 1, true) ~= nil
end

local function take_down()
    for _, room in rooms do
        if room.blip ~= nil and look(room) ~= "other" then
            GameUI.remove_blip(room.blip :: number)
            table.insert(left, room)
        end
    end
    if style ~= nil then
        local ok, why = map.remove_style(NAME)
        if not ok and not already_gone(why) then
            log("the icon style stayed: " .. tostring(why))
        end
        style = nil
    end
    if row ~= nil then
        local ok, why = map.remove_row(NAME)
        if not ok and not already_gone(why) then
            log("the section stayed: " .. tostring(why))
        end
        row = nil
    end
    rooms = {}
end

local function make_section(): boolean
    local can = GameUI.capabilities
    if not (can.map_rows and can.map_styles and can.text_keys) then
        log_once("waiting for the game's map")
        return false
    end
    if row == nil then
        local id, why = map.row(NAME, { label = title, image = ICON, glyph = true })
        if id == nil then
            log_once("no picture for the section: " .. tostring(why))
            id, why = map.row(NAME, { label = title })
        end
        if id == nil then
            log_once("the section could not be made: " .. tostring(why))
            return false
        end
        row = id
    end
    if style == nil then
        local id, why = map.style(NAME, { parent = SHOPS, sprite = SHOWROOM, category = row })
        if id == nil then
            log_once("the icon style could not be made: " .. tostring(why))
            return false
        end
        style = id
    end
    return true
end

-- Whether the player has opened that place on the map; nil when the game doesn't say
local function is_open(x: number, y: number, z: number): boolean?
    local ok, answer = pcall(vise.native.call, "MAP::_IS_LOCATION_REVEALED_IN_FOW_AREA", "v3,u32->b", x, y, z, MAIN_MAP)
    if not ok or type(answer) ~= "boolean" then
        return nil
    end
    return answer
end

-- What the number for the fog means is not certain, so its answers count only after the place the player stands at, which
-- is always open, was called open. Until then "wait"; if that doesn't come, "none": every showroom is shown.
local function fog(): "ready" | "wait" | "none"
    if fog_known then
        return "ready"
    end
    local given_up = fog_asked >= FOG_TRIES
    if given_up then -- the game may still have been loading: asked again now and then
        fog_rest += 1
        if fog_rest < FOG_REST then
            return "none"
        end
        fog_rest = 0
    end
    local ok, ped = pcall(vise.native.call, "PLAYER::PLAYER_PED_ID", "->h")
    if not ok or not ped or ped == 0 then
        return if given_up then "none" else "wait"
    end
    local found, x, y, z = pcall(vise.native.call, "ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true)
    if not found or type(x) ~= "number" or type(y) ~= "number" or type(z) ~= "number" or (x == 0 and y == 0) then
        return if given_up then "none" else "wait"
    end
    fog_asked += 1
    fog_known = is_open(x, y, z) == true
    if fog_known then
        log("the map's fog can be asked about")
        return "ready"
    end
    if fog_asked < FOG_TRIES then
        return "wait"
    end
    if not given_up then
        log("the map's fog doesn't answer: every showroom is shown")
    end
    return "none"
end

-- Which showrooms may be on the map now. One the player hasn't opened yet has no marker, on the map or in the section.
local function look_at_fog(ready: boolean)
    local open = 0
    for _, room in rooms do
        if ready and is_open(room.x, room.y, room.z) == false then
            room.closed += 1
            if room.blip ~= nil and room.closed >= CLOSED_TIMES then -- another save, with less of the map open
                if look(room) ~= "other" then
                    GameUI.remove_blip(room.blip :: number)
                    table.insert(left, table.clone(room))
                end
                room.blip = nil
                room.seen = false
                room.tries = 0
            end
        else
            room.closed = 0
            open += 1
        end
    end
    if ready and open ~= open_before then
        open_before = open
        log(open .. " of " .. #rooms .. " showrooms are on the open part of the map")
    end
end

local function keep_up()
    if (row == nil or style == nil) and not make_section() then
        return
    end
    local state_of_fog = fog()
    if state_of_fog == "wait" then
        return
    end
    look_at_fog(state_of_fog == "ready")
    local made = 0
    for _, room in rooms do
        if room.blip ~= nil then
            local state = look(room)
            if state == "ours" then
                room.seen = true
                room.tries = 0
            elseif state ~= "unknown" and (room.seen or room.tries < UNSEEN_TRIES) then
                if state == "gone" then
                    GameUI.remove_blip(room.blip :: number) -- it only lets go of the name
                end
                room.blip = nil
                room.seen = false
            end
        end
        if room.blip == nil and room.closed == 0 and made < AT_ONCE then
            local id, why = map.blip({ x = room.x, y = room.y, z = room.z }, { style = style, text = room.name })
            if id ~= nil then
                room.blip = id
                room.tries += 1
                made += 1
            else
                log_once("a showroom could not be marked: " .. tostring(why))
            end
        end
    end
    if made > 0 then
        log(made .. " of " .. #rooms .. " showrooms marked")
    end
end

vise.on_tick(function(dt: number)
    if not vise.native.available() then
        return
    end
    GameUI.update()
    since += dt
    if since < 1 then
        return
    end
    since = 0
    clean()
    local header: string? = list.header
    if header ~= nil and string.match(header, "^MD1|%d+|%d+|.") == nil then
        header = nil
    end
    if header ~= shown then
        take_down()
        shown = header
        told = {}
        open_before = -1
        if header ~= nil then
            parse(header)
        end
        log(if header ~= nil then "on, " .. #rooms .. " showrooms" else "off")
    end
    if shown ~= nil and #rooms > 0 and (#left == 0 or waited > LEFT_WAIT) then
        keep_up()
    end
    remember()
end)

vise.on_unload(function(reason: string)
    if reason ~= "shutdown" then -- the game is closing: natives can't be called any more
        pcall(take_down)
    end
end)

recall()
log("loaded")
-- list: 0
