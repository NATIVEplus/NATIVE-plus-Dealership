// What every part of the mod uses: the log, the game's own message, its texts, the files, and the things the simulator can't
// play, which are made up under DEALER_SELFTEST and the game's own otherwise.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include "natives.h"
#include "files.h"
#include "map.h"
#include "orbit.h"
#include "words.h"

static HMODULE g_module;
static std::atomic<bool> g_on{false};
static std::atomic<const char*> g_state{"off"};

static void log(const std::string& text) { logLine(("[Dealership] " + text).c_str()); }

static constexpr uint32_t SELL_LABEL = 0x11F329CB;  // "Sell value" in the scan card: tells the game's language
static constexpr uint64_t MODEL_OF = 0x6DEF2C9A2589560Cull, ROAD_NEAR = 0x34DBCCABDC3002B3ull, ROAD_SIDE = 0x737FF61BE90B904Eull;  // no right wrapper in natives.h
// The keys and the engine's lock (names from the game's table of functions; not proven here), and what an account holds
static constexpr uint64_t NEEDS_KEYS = 0xE0EF4FFB6A7C23C7ull, NEVER_UNLOCKS = 0xEF7185CF3B34C7C6ull, NEEDS_HOTWIRE = 0xE645C63385285F13ull,
                          LOCKED_FOR_PED = 0x88EA2F09E464074Eull, INVENTORY_OF = 0x5C09919CEC2DCB5Dull, HELD_IN = 0xF130826A5222E183ull;
// The part in a slot of a car (VEHICLE::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE), and taking one off. getVehicleParts leaves out
// the ones the showroom put on: the sticker on the windscreen was in its slot (Kerosene, 2026-12-28) and not in the list.
static constexpr uint64_t PART_IN_SLOT = 0x5F92584040AFFA8Bull, PART_OFF = 0xBAF45734DD937C4Eull;
static constexpr uint32_t ITEM_CASH = 0x7C407083, IN_BUCKME = 0x545AA73A;  // currency_cash; pathset_player_currency_bank, where VISE::_BANK_DEBIT takes from

static Entity entity(Id id) { return {id.a, id.b}; }
static Id idOf(Entity e) { return {e.a, e.b}; }
static Point point(const Vector3& v) { return {v.x, v.y, v.z}; }
static Vector3 vec(float x, float y, float z) {
    Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

#ifdef DEALER_SELFTEST
static uint64_t g_time = 1000;
static int64_t g_fakeCash = 100000, g_fakeBank = 200000;
static int fakeCase() {
    char s[8] = {};
    GetEnvironmentVariableA("SHOP_CASE", s, sizeof s);
    return atoi(s);
}
static uint64_t ticks() { return g_time; }
static Ped playerPed() { return {fakeCase() == 9 && g_time > 6000 ? 8ull : 7ull, 1}; }  // case 9: a save is loaded
static int64_t moneyNow(int which) { return which == VH_MONEY_WALLET ? g_fakeCash : g_fakeBank; }
static bool moneyMove(int which, int64_t n) {
    if (fakeCase() == 2 && n < 0) return false;
    (which == VH_MONEY_WALLET ? g_fakeCash : g_fakeBank) += n;
    log(std::string("SELFTEST ") + (n < 0 ? "paid " : "given back ") + std::to_string(n < 0 ? -n : n));
    return true;
}
static std::vector<uint32_t> g_fakeParts = {0x11111111, 0x010B0AE0, 0x02ADE544, 0x8A8479F2, 0x964A9DD9};  // two of them are stickers, the last two only by their slots
static int partsOf(Entity, uint32_t* out, int) {
    std::copy(g_fakeParts.begin(), g_fakeParts.end(), out);
    return static_cast<int>(g_fakeParts.size());
}
static bool partOff(Entity, uint32_t part) {
    log("SELFTEST part off " + std::to_string(part));
    g_fakeParts.erase(std::remove(g_fakeParts.begin(), g_fakeParts.end(), part), g_fakeParts.end());
    return true;
}
static uint32_t partIn(Entity, uint32_t slot) {
    const uint32_t part = slot == 0x0E13A5CB ? 0x8A8479F2u : slot == 0xD1588A4A ? 0x964A9DD9u : 0;
    return part && std::count(g_fakeParts.begin(), g_fakeParts.end(), part) ? part : 0;
}
static int allCars(Entity* out, int) {
    for (int i = 0; i < 3; i++) out[i] = {55ull + i, 1};
    return 3;
}
static Entity g_movedCar;
static Vector3 g_movedTo;
static Vector3 whereIs(Entity e) {  // a row across the player's view, the others to the right
    if (g_movedCar.valid() && e == g_movedCar) return g_movedTo;
    if (fakeCase() == 16 && e.a == 7 && g_time > 6000) return vec(-560.0f, 1456.0f, 2.0f);  // he walks off
    if (fakeCase() == 14 && e.a == 7 && g_time > 11000 && g_time < 18000) return vec(-900.0f, 1456.0f, 2.0f);  // he drives off and comes back
    const bool shown = e.a >= 55 && e.a < 60;
    const float before = e.a == 56 && (fakeCase() == 5 || fakeCase() == 10) ? 1.8f : 0.0f;  // between the camera and car 55
    return vec(-583.5f + (shown ? 2.0f : 0.0f) + before, 1456.0f - (shown ? 6.0f * static_cast<float>(e.a - 55) : 0.0f), 2.0f);
}
static bool exists(Entity e) { return !(fakeCase() == 6 && e.a >= 55 && e.a < 60 && g_time > 8400); }  // case 6: a car goes while it is looked at
static uint64_t modelOf(Entity) { return modelKey(fakeCase() == 8 ? "notlisted" : "cypher"); }
static int hallOf(Entity) { return fakeCase() == 11 || fakeCase() == 26 || fakeCase() == 27 ? 5 : 0; }  // 26, 27: it would not move at first, or never
// 23: a hall the game has no interior for; 24: an awning by a building
static bool blocked(const Point& from, const Point& to, Entity) { return fakeCase() == 23 || (fakeCase() == 24 && (to.z > from.z || to.y > from.y + 1)); }
static bool roadNear(Vector3 from, Vector3& at, float& heading) {
    at = from;
    at.x += 15;
    heading = 1.5f;
    return true;
}
static bool roadSide(Vector3 from, Vector3& at) {
    at = from;
    at.y += 4;
    return true;
}
static std::map<uint32_t, std::string> g_labels = {{SELL_LABEL, "Цена продажи"}, {0xA120C5F, "Дубликатор ключей"}, {joaat("INTERACT_THREATEN"), "Угрожать"}};
static int languageNumber() { return 7; }
static std::string labelText(uint32_t label) { return g_labels.count(label) ? g_labels[label] : ""; }
static bool setLabel(uint32_t label, const std::string& text) {
    g_labels[label] = text;
    return true;
}
static void clearLabel(uint32_t label) {
    if (label == joaat("INTERACT_THREATEN")) g_labels[label] = "Угрожать";
    else g_labels.erase(label);
}
static bool storyTicks(bool& ticking) {
    ticking = fakeCase() != 4;
    return true;
}
static int addMarker(Vector3, uint32_t style) {
    static int last = 0;
    log("SELFTEST marker of style " + std::to_string(style));
    return ++last;
}
static bool markerFilter(int, uint32_t& category) {
    category = 9;
    return true;
}
static bool nativesThere() { return true; }
static bool hasNative(uint64_t) { return true; }
static Pose eyeNow() { return {{-590.0f, 1456.0f, 3.0f}, 0, -1.5707963f}; }  // looks east, at car 55
#else
static uint64_t ticks() { return GetTickCount64(); }
static Ped playerPed() { return PLAYER::PLAYER_PED_ID(); }
// ViceHook's own answer for BuckMe is always 0 on VODKA Continued: the account the payment is taken from is asked itself.
static int64_t moneyNow(int which) {
    if (which != VH_MONEY_CHECKING) return moneyGet(which);
    static const bool there = nativeExists(INVENTORY_OF) && nativeExists(HELD_IN);
    if (!there) return moneyGet(which);
    const Ped me = playerPed();
    const int inventory = me.valid() ? vh::invoke<int>(INVENTORY_OF, me) : 0;
    if (inventory == 0 || inventory == -1) return -1;  // not known: a 0 would look like a payment
    const int64_t held = vh::invoke<int64_t>(HELD_IN, inventory, ITEM_CASH, IN_BUCKME);
    static bool said = false;
    if (!said) {
        said = true;
        log("BuckMe holds " + std::to_string(held) + ", ViceHook says " + std::to_string(moneyGet(which)));
    }
    return held >= 0 && held <= 999999999 ? held : -1;
}
static int partsOf(Entity e, uint32_t* out, int cap) { return getVehicleParts(e, out, cap); }
static bool partOff(Entity e, uint32_t part) {
    if (removeVehiclePart(e, part)) return true;
    if (!nativeExists(PART_OFF)) return false;
    vh::invoke<void>(PART_OFF, e, part);
    return true;
}
static uint32_t partIn(Entity e, uint32_t slot) {
    static const bool there = nativeExists(PART_IN_SLOT) != FALSE;
    return there ? vh::invoke<uint32_t>(PART_IN_SLOT, e, slot) : 0;
}
static bool moneyMove(int which, int64_t n) { return moneyAdd(which, n) != FALSE; }  // out of BuckMe it can't
static int allCars(Entity* out, int cap) { return worldGetAll(VH_WORLD_VEHICLES, out, cap); }
static Vector3 whereIs(Entity e) { return ENTITY::GET_ENTITY_COORDS(e, FALSE); }
static bool exists(Entity e) { return ENTITY::DOES_ENTITY_EXIST(e) != FALSE; }
static uint64_t modelOf(Entity e) { return vh::invoke<uint64_t>(MODEL_OF, e); }  // the wrapper cuts it to 32 bits
static int hallOf(Entity e) { return INTERIOR::GET_INTERIOR_FROM_ENTITY(e); }
// Whether the map or an object stands between the two places. The same line test as the camera's (look.h).
static bool blocked(const Point& from, const Point& to, Entity without) {
    const int test = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(vec(from.x, from.y, from.z), vec(to.x, to.y, to.z), 1 + 16, without, 4);
    if (!test) return false;
    alignas(16) uint32_t hit[16] = {};
    alignas(16) float end[16] = {}, normal[16] = {};
    alignas(16) uint64_t what[8] = {};
    const Hash state = SHAPETEST::GET_SHAPE_TEST_RESULT(test, reinterpret_cast<Any>(hit), reinterpret_cast<Any>(end), reinterpret_cast<Any>(normal), reinterpret_cast<Any>(what), FALSE);
    if (state != 2 || !hit[0]) return false;
    const Entity thing{what[0], what[1]};
    return !(thing.valid() && exists(thing) && ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(thing, without));
}
static bool roadNear(Vector3 from, Vector3& at, float& heading) {
    alignas(16) Vector3 found;
    alignas(16) float angle[4] = {};
    if (!vh::invoke<BOOL>(ROAD_NEAR, from, reinterpret_cast<Any>(&found), reinterpret_cast<Any>(angle), 1)) return false;
    at = found;
    heading = angle[0];
    return true;
}
// PATH::GET_POSITION_BY_SIDE_OF_ROAD: named in VISE's profile, not proven here; the caller checks what comes back.
static bool roadSide(Vector3 from, Vector3& at) {
    alignas(16) Vector3 found[2];
    if (!nativeExists(ROAD_SIDE) || !vh::invoke<BOOL>(ROAD_SIDE, from, 0, reinterpret_cast<Any>(found))) return false;
    at = found[0];
    return true;
}
static int languageNumber() {
    constexpr uint64_t LANGUAGE = 0x397CA033246E825Aull;  // LOCALIZATION::GET_CURRENT_LANGUAGE
    return nativeExists(LANGUAGE) ? vh::invoke<int>(LANGUAGE) : -1;
}
static std::string labelText(uint32_t label) {
    char s[256] = {};
    return textLabelGet(label, s, sizeof s) > 0 ? s : "";
}
static bool setLabel(uint32_t label, const std::string& text) { return textLabelSet(label, text.c_str()) != FALSE; }
static void clearLabel(uint32_t label) { textLabelClear(label); }
static bool storyTicks(bool& ticking) {
    VhFlow flow = {};
    if (!getFlowState(&flow)) return false;
    ticking = flow.ticking != FALSE;
    return true;
}
static int addMarker(Vector3 at, uint32_t style) { return mapMarkerAdd(at, style); }
static bool markerFilter(int id, uint32_t& category) {
    VhMarkerInfo info = {};
    if (!mapMarkerInfo(id, &info)) return false;
    category = info.category;
    return true;
}
static bool hasNative(uint64_t id) { return nativeExists(id) != FALSE; }
static bool nativesThere() {
    bool all = true;
    for (uint64_t id : {MODEL_OF, ROAD_NEAR})
        if (!nativeExists(id)) {
            char s[40];
            snprintf(s, sizeof s, "missing function %llX", static_cast<unsigned long long>(id));
            log(s);
            all = false;
        }
    return all;
}
// The camera whose picture is on the screen, the phone's too.
static Pose eyeNow() {
    const Vector3 at = CAM::GET_FINAL_RENDERED_CAM_COORD(), turn = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
    return {point(at), turn.x, turn.z};
}
#endif

static bool textsThere() { return !labelText(SELL_LABEL).empty(); }
static Lang language() {
    static Lang last = Lang::en;  // kept while the game has no texts, as when a save loads
    static uint64_t next = 0;
    static bool known = false;
    if (ticks() < next) return last;
    const std::string sell = labelText(SELL_LABEL);
    if (sell.empty()) return last;
    next = ticks() + 1000;
    const std::string speed = labelText(SPEED_LABEL);
    const int number = languageNumber();
    const Lang now = languageOf(sell + labelText(BEGIN_LABEL) + speed, speed, number);
    if (!known || now != last) log(std::string("language: ") + LANG_CODES[static_cast<int>(now)] + ", the game's number " + std::to_string(number) + ", speed \"" + speed + "\"");
    known = true;
    return last = now;
}
static std::string say(Words what, const std::string& name = "") { return words(what, language(), name); }
static void notice(const std::string& text) {  // the game's own message
    log(text);
    hudNotice(VH_NOTICE_TOAST, text.c_str(), 6);
}

// ---------- Files: Dealership\ beside the .asi, and VISE's scripts ----------
static std::wstring folder() {
    static const std::wstring dir = [] {
        wchar_t path[1024] = {};
        GetModuleFileNameW(g_module, path, 1023);
        std::wstring s = path;
        return s.substr(0, s.find_last_of(L"\\/") + 1) + L"Dealership";
    }();
    return dir;
}
static std::wstring scriptsFolder() {
    std::wstring s = folder();  // <game>, plugins, Dealership
    for (int i = 0; i < 2; i++) s.erase(std::min(s.size(), s.find_last_of(L"\\/")));
    return s + L"\\scripts\\";
}
static bool readWhole(const std::wstring& path, std::string& text) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") || !f) return false;
    text.clear();
    char part[4096];
    for (size_t n; text.size() < 1000000 && (n = fread(part, 1, sizeof part, f)) > 0;) text.append(part, n);
    const bool bad = ferror(f) != 0;
    return fclose(f) == 0 && !bad;
}
// All of it or nothing: VISE may read the file at any moment.
static bool writeWhole(const std::wstring& path, const std::string& text) {
    const std::wstring temp = path + L".tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, temp.c_str(), L"wb") || !f) return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    if ((fclose(f) == 0 && ok) && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(temp.c_str());
    return false;
}
static bool readFile(const wchar_t* name, std::string& text) { return readWhole(folder() + L"\\" + name, text); }
static bool writeFile(const wchar_t* name, const std::string& text) {
    CreateDirectoryW(folder().c_str(), nullptr);
    return writeWhole(folder() + L"\\" + name, text);
}
static bool addToFile(const wchar_t* name, const std::string& line) {
    CreateDirectoryW(folder().c_str(), nullptr);
    FILE* f = nullptr;
    if (_wfopen_s(&f, (folder() + L"\\" + name).c_str(), L"ab") || !f) return false;
    const std::string text = line + "\r\n";
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    return fclose(f) == 0 && ok;
}
// Hands a script what it is to know: MODULE goes into the file it requires, and its own last line gets MARK, so that VISE
// runs it anew.
static bool handOver(const wchar_t* script, const wchar_t* list, const std::string& module, const std::string& tail, uint32_t mark) {
    const std::wstring scripts = scriptsFolder();
    std::string code, now;
    if (!readWhole(scripts + script, code)) return false;
    const size_t at = code.rfind(tail);
    if (at == std::string::npos) return false;
    const std::string wanted = code.substr(0, at) + tail + std::to_string(mark) + "\n";
    if (!(readWhole(scripts + list, now) && now == module) && !writeWhole(scripts + list, module)) return false;
    return code == wanted || writeWhole(scripts + script, wanted);
}
