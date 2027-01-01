// Dealership: buy the very cars that stand in the showrooms. Hold "Inspect" beside one, turn the camera around it, pay from
// BuckMe or in cash, and that car is yours. The showrooms have their own section on the map, and the WAiNK scan card shows
// the price of a new car. See PLAN.md and MOD.md.
//   shop.h, aim.h, orbit.h, box.h, files.h, map.h, card.h, disguise.h, game_blur.h: no game in them, tested on their own
//   host.h: the game's functions   deal.h: the purchase   look.h: the camera and the buttons   blur.h: the blur behind the card
//   greet.h: the sign at the entrance   waink.h: the scan card   papers.h, registrar.h, story.h: registering the bought car
#include "greet.h"
#include "look.h"
#include "registrar.h"
#include "waink.h"
#include "rooms.h"

#define MOD_NAME "Dealership"
#define MOD_VERSION "2.9.0"

static const char* const PRICES_TEXT =
    "# Свои цены автосалонов: модель | цена. Например: cypher | 80000\n"
    "# Без строки здесь машина стоит столько же, сколько в самой игре.\n";

static Greeter g_greeter;

// The file's text; the one we ship when there is none yet, which is then written for the user to edit.
static std::string fileOr(const wchar_t* name, const std::string& ours) {
    std::string text;
    if (readFile(name, text) && !trim(text).empty()) return text;  // empty: an editor may be writing it just now
    if (GetFileAttributesW((folder() + L"\\" + name).c_str()) == INVALID_FILE_ATTRIBUTES && !writeFile(name, ours)) log("a file could not be written");
    return ours;
}
static void loadFiles() {
    g_settings = readSettings(fileOr(L"settings.txt", writeSettings(Settings{})));
    const std::string had = fileOr(L"showrooms.txt", shippedRooms()), rooms = renewRooms(had);
    if (rooms != had) {
        const std::wstring file = folder() + L"\\showrooms.txt";
        const std::wstring copy = file + L".before-2.6.0";  // the first copy is the user's own list: never written over
        const bool kept = GetFileAttributesW(copy.c_str()) != INVALID_FILE_ATTRIBUTES || CopyFileW(file.c_str(), copy.c_str(), TRUE);
        log(kept && writeFile(L"showrooms.txt", rooms) ? "the showrooms' places are put right" : "the showrooms' new places could not be written");
    }
    g_rooms = readShowrooms(rooms);
    g_prices.clear();
    for (const auto& p : readPrices(fileOr(L"own-prices.txt", PRICES_TEXT))) g_prices.emplace(modelKey(p.first), p.second);
    const std::string marked = fileOr(L"podiums.txt", writePodiums({})), marks = renewPodiums(marked);
    if (marks != marked) {
        const std::wstring file = folder() + L"\\podiums.txt";
        const std::wstring copy = file + L".before-2.5.2";
        const bool kept = GetFileAttributesW(copy.c_str()) != INVALID_FILE_ATTRIBUTES || CopyFileW(file.c_str(), copy.c_str(), TRUE);
        log(kept && writeFile(L"podiums.txt", marks) ? "podiums: each car of Status Auto Imports is looked at by itself now" : "podiums.txt could not be renewed");
    }
    g_podiums = readPodiums(marks);
    std::string learned;
    if (readFile(L"learned.txt", learned)) g_learned = readLearned(learned);
    log(std::to_string(g_rooms.size()) + " showrooms, " + std::to_string(g_prices.size()) + " own prices, " + std::to_string(g_learned.size()) + " learned");
}

class RealMap : public MapGame {
public:
    // The list goes into a module of the script's; the script's own last line changes with it, so that VISE runs it anew.
    bool publish(const std::string& module, uint32_t mark) override { return handOver(L"dealership_map.luau", L"lib\\dealership_rooms.luau", module, "\n-- list: ", mark); }
    int add(const Point& at, uint32_t style) override {
        Vector3 v;
        v.x = at.x;
        v.y = at.y;
        v.z = at.z;
        return addMarker(v, style);
    }
    void remove(int id) override { mapMarkerRemove(id); }
    void icon(int id, uint32_t sprite) override { mapMarkerSprite(id, sprite); }
    void name(int id, uint32_t label) override { mapMarkerName(id, label); }
    bool filter(int id, uint32_t& category) override { return markerFilter(id, category); }
    bool there(int id, const Point& at) override {
        const Vector3 v = HUD::GET_BLIP_COORDS(id);
        return flat(point(v), at) < 1;
    }
    std::string text(uint32_t label) override { return labelText(label); }
    bool setText(uint32_t label, const std::string& words) override { return setLabel(label, words); }
    void clearText(uint32_t label) override { clearLabel(label); }
    std::string nameOf(const Showroom& room) override { return ::say(Words::room, room.name); }
    void note(const std::string& line) override { log(line); }
};
static RealMap g_mapGame;
static MapMarks g_map(g_mapGame);
static MapLink g_mapLink(g_mapGame);
static bool g_mapScript = false;  // dealership_map.luau is in VISE's scripts folder, and puts the showrooms on the map
static bool scriptThere() { return GetFileAttributesW((scriptsFolder() + L"dealership_map.luau").c_str()) != INVALID_FILE_ATTRIBUTES; }

// ---------- The sign at the entrance ----------
static constexpr float HIGH = 15;  // metres above the ground: who flies over a showroom doesn't visit it
// Every loop, before the message to the script goes out
static void greet(bool on) {
    static uint64_t looked = 0;
    static std::string in;
    static bool may = false;
    const uint64_t now = ticks();
    if (now >= looked + LOOK_MS) {
        looked = now;
        in.clear();
        may = false;
        const Ped me = on ? playerPed() : Ped{};
        if (me.valid() && !ENTITY::IS_ENTITY_DEAD(me)) {
            const Showroom* room = roomAt(g_rooms, point(whereIs(me)));
            if (room && !(ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(me, FALSE) > HIGH)) in = room->name;
            may = (g_greeter.sign() || (!in.empty() && !g_greeter.greeted(in))) && !CAM::IS_SCREEN_FADED_OUT() && !g_game.inMission();  // the mission last: asking costs the most
        }
    }
    const int before = g_greeter.sign();
    const std::string& name = before ? g_greeter.name() : in;
    const int number = name.empty() ? 0 : g_look.signFor(name);
    g_greeter.step(now, in.empty() ? nullptr : &in, on && may && g_look.idle(), number != 0);
    const int sign = g_greeter.sign();
    if (sign == before) return;
    if (sign) log("sign " + std::to_string(number) + ": " + g_greeter.name());
    g_look.sign(sign ? number : 0);
}

static void onUnload();
static void scriptMain() {
    loadFiles();
    g_on = g_settings.enabled;
    waink::g_seen = [] { g_game.scanned(); };
    waink::g_cost = [](long long cost) { return g_game.costs(cost); };
    log(g_on ? "loaded, on" : "loaded, off");
    bool on = false;
    g_mapScript = scriptThere();
    g_papers.recall(g_papersGame.kept());
    for (;;) {
        if (g_on != on) {
            on = !on;
            if (on) {
                g_mapScript = scriptThere();
                log(g_mapScript ? "map: the script makes the section" : "map: no script, plain markers");
            }
            if (on && !nativesThere()) {
                g_on = on = false;
                g_state = "off: the game lacks something it needs";
                notice(::say(Words::wrongGame));
            } else {
                if (!on) g_look.end("turned off", true);
                g_state = on ? "on" : "off";
                log(on ? "on" : "off");
            }
        }
        g_map.step(on && !g_mapScript, g_rooms, ticks());
        // Not before the game has its texts: the language isn't known yet, and the list from last time is on the map already
        if (g_mapScript && textsThere()) g_mapLink.step(on, g_rooms, ::say(Words::onMap), ticks());
        greet(on && g_settings.signs);
        g_look.step(on);
        waink::step(on && g_settings.waink);
        g_game.tidy();
        g_game.curtain();
        g_papers.step(on, ticks());
#ifdef DEALER_SELFTEST
        playScript();
        g_time += 33;
        if (fakeCase() == 10 && g_time > 5000) {  // the simulator writes nothing down once it unloads for real
            onUnload();
            for (;;) WAIT(0);
        }
#endif
        WAIT(0);
    }
}

// Before a reload takes the .asi away: on the script thread. A car already paid for stays.
static void onUnload() {
    if (g_papers.holding()) {  // the game's saves wait until the new copy of this plugin holds them itself
        g_papersGame.holdSaves();
        holdGameSaves(120000);
    }
    g_on = false;
    g_look.end("unloaded", false);
    g_look.close();
    waink::leave();
    g_game.leave();
    g_map.clear();  // what the script shows stays: the mod is back in a moment
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        scriptRegister(module, scriptMain);
        unloadHandlerRegister(module, onUnload);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_on = false;
        scriptUnregister(module);
    }
    return TRUE;
}
