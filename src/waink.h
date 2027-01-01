// The row "Dealership price" with the dealership's price in the WAiNK scan card, between the sell value and the cost to register. The
// card's own sell value row is shown a second time (card.h) while it carries our label and our text (disguise.h); then the
// row and the list go back to what they were, and the card keeps showing what it was shown. Tested in the game as
// WainkNewTest 0.2 (../newrow). Script loop only, but for onNative.
#pragma once
#include <map>
#include "card.h"
#include "disguise.h"
#include "host.h"
#include "map.h"

namespace waink {

// Names from VISE's profile. All were seen to work in the game.
static constexpr uint64_t ARRAY_ADDED_AT = 0x8B6E7A69382F1CE0ull, ARRAY_APPENDED = 0xBDA2D65CB47B15BEull, ARRAY_CLEARED = 0xE8F92156D811AA3Full,
                          ARRAY_ALL_CHANGED = 0x3E9C0A165D5D2381ull;
#ifdef DEALER_SELFTEST
static constexpr ULONGLONG QUIET_MS = 0, HOLD_MS = 0, GONE_MS = 0, OFF_MS = 0;  // the simulator's ticks take no time
#else
static constexpr ULONGLONG QUIET_MS = 300, HOLD_MS = 250, GONE_MS = 2000, OFF_MS = 10000;
#endif
static constexpr ULONGLONG PATIENCE_MS = 10000, STUCK_MS = 2000;
static constexpr size_t MAX_FIELDS = 64, MAX_PRICES = 60, MAX_LOST = 16;
static constexpr uint32_t PRICE_LABELS = 0x6E65A002;  // the prices' texts carry these; the card shows their letters, not the label

// The card shows a label only when the game has it: one we made up was left blank (27.12.2026). So one the game rarely
// shows is lent our word while a card is open. The names are from VISE's list_menu_helpers, whose own lists take them
// from the front.
static constexpr uint32_t LENDABLE[] = {joaat("INTERACT_INSPECT"), joaat("INTERACT_INTIMIDATE"), joaat("INTERACT_THREATEN"), joaat("INTERACT_DEFUSE")};
static constexpr int PLACE = SELL + 1;

static std::atomic<bool> g_on{false};
static std::atomic<int> g_shown{0};
static std::atomic<const char*> g_state{"off"};
static void (*g_seen)();              // a card has come up: which car was scanned?
static long long (*g_cost)(long long);  // it costs this to register: what does a new one cost? 0 or less: not known

static void say(const std::string& text) { logLine(("[Dealership] WAiNK: " + text).c_str()); }
#ifdef DEALER_SELFTEST  // the simulator has no memRead and memWrite: this program's own memory, with Windows
static bool readGame(uint64_t from, void* to, size_t n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(from), to, n, &got) && got == n;
}
static bool writeGame(uint64_t to, const void* from, size_t n) {
    SIZE_T got = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(to), from, n, &got) && got == n;
}
#else
static bool readGame(uint64_t from, void* to, size_t n) { return memRead(reinterpret_cast<const void*>(from), to, n) != FALSE; }
static bool writeGame(uint64_t to, const void* from, size_t n) { return memWrite(reinterpret_cast<void*>(to), from, n) != FALSE; }
#endif
static const Memory g_memory = {readGame, writeGame};

// ---------- Where the lists are: the game tells its interface when one changes ----------
static std::atomic<uint64_t> g_ring[64];
static std::atomic<uint32_t> g_ringHead{0};
static std::vector<uint64_t> g_fields;  // script loop only, the newest last

// On the game's threads: only a copy of the address. One lost now and then comes again with the next row.
static void onNative(uint64_t, const uint64_t* args, int argc, const uint64_t*) {
    if (g_on.load(std::memory_order_relaxed) && argc > 0 && isAddress(args[0])) g_ring[g_ringHead.fetch_add(1) % 64].store(args[0]);
}

static void collectFields() {
    for (auto& r : g_ring) {
        const uint64_t f = r.exchange(0);
        if (!f) continue;
        for (size_t i = 0; i < g_fields.size(); i++)
            if (g_fields[i] == f) {
                g_fields.erase(g_fields.begin() + static_cast<std::ptrdiff_t>(i));
                break;
            }
        if (g_fields.size() >= MAX_FIELDS) g_fields.erase(g_fields.begin());
        g_fields.push_back(f);
    }
}

// ---------- Texts ----------
static std::string hex(uint64_t v) {
    char s[24];
    snprintf(s, sizeof s, "%llX", static_cast<unsigned long long>(v));
    return s;
}

// Our text for a price, made after LIKE, one of the game's ready made labels. The card can go on using it for as long as
// it likes, also after this plugin is gone: it is never freed, and its count of users never gets near 0.
struct OurText {
    Text text;
    char letters[64];
};
static std::map<std::string, OurText*> g_texts;

static uint64_t ourText(const std::string& letters, const Text& like) {
    const auto known = g_texts.find(letters);
    if (known != g_texts.end()) return reinterpret_cast<uint64_t>(known->second);
    if (letters.empty() || letters.size() >= sizeof(OurText::letters) || g_texts.size() >= MAX_PRICES) return 0;
    const uint32_t label = PRICE_LABELS + static_cast<uint32_t>(g_texts.size());
    if (!labelText(label).empty() && labelText(label) != letters) return 0;  // someone has it
    if (!setLabel(label, letters)) return 0;
    auto* t = static_cast<OurText*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(OurText)));
    if (!t) return 0;
    letters.copy(t->letters, letters.size());
    t->text = like;
    t->text.users = 0x10000000;
    t->text.letters = reinterpret_cast<uint64_t>(t->letters);
    t->text.label = label;
    g_texts[letters] = t;
    return reinterpret_cast<uint64_t>(t);
}

static void dump(uint64_t from, int words) {
    std::string line = hex(from) + ":";
    uint64_t v = 0;
    for (int k = 0; k < words && isAddress(from) && g_memory.read(from + 8u * static_cast<uint32_t>(k), &v, 8); k++) line += " " + hex(v);
    say(line);
}

static uint32_t g_label;  // the game's label we borrow, the same one all session: a lost row is known by it
static bool g_lent;       // it says our word now
static ULONGLONG g_cardSeen, g_offSince;

static bool lend(const std::string& name) {
    for (uint32_t l : LENDABLE)
        if (!g_label && !labelText(l).empty()) {
            g_label = l;
            say("borrowed the label " + hex(l) + " \"" + labelText(l) + "\"");
        }
    if (!g_label || !setLabel(g_label, name)) return false;
    g_lent = true;
    g_cardSeen = GetTickCount64();
    return labelText(g_label) == name;
}

static void giveLabelBack() {
    if (!g_lent) return;
    clearLabel(g_label);
    g_lent = false;
    say("the label is the game's again: \"" + labelText(g_label) + "\"");
}

static uint64_t valueOf(const Card& c, int row) {
    uint64_t v = 0;
    return g_memory.read(c.row[row] + ROW_VALUE, &v, 8) ? v : 0;
}

// Finds what the new row needs. A text is only taken for what we think it is when the letters it points at are those the
// game gives for its label.
static bool findTexts(const Card& c, Text& like, std::string& price) {
    uint64_t address = 0;
    bool found = false;
    for (int i = 0; i < SELL && !found; i++) {
        found = readText(g_memory, valueOf(c, i), address, like) && like.owner == 0 && (like.kind & READY_LABEL) && !readLetters(g_memory, like.letters).empty() &&
                readLetters(g_memory, like.letters) == labelText(like.label);
    }
    if (!found) {
        say("no ready made label among the first rows");
        return false;
    }
    Text cost = {}, sell = {};
    uint64_t costAt = 0;
    const bool costKnown = readText(g_memory, valueOf(c, ROWS - 1), costAt, cost), sellKnown = readText(g_memory, valueOf(c, SELL), address, sell);
    if (costKnown) price = readLetters(g_memory, cost.letters);
    if (costKnown && priceIn(price) <= 0) price = readLetters(g_memory, cost.owner);
    if (costKnown && sellKnown && priceIn(price) > 0) return true;
    say("the prices can't be read; their memory follows: cost, sell value, a ready made label");
    dump(valueOf(c, ROWS - 1), 4);
    for (uint64_t from : {costAt, cost.letters, cost.owner, valueOf(c, SELL), address, sell.letters, sell.owner}) dump(from, 32);
    say(hex(like.functions) + " " + hex(like.letters) + " " + hex(like.unknown) + " " + hex(like.label) + " " + hex(like.kind));
    return false;
}

// ---------- The row (script loop only) ----------
static bool g_in;      // the list has six entries, one of them ours
static bool g_dressed;  // the sell value row carries our label and text
static Card g_card;     // the card as last seen
static Disguise g_disguise;
static ULONGLONG g_since, g_firstSeen, g_putAt;
static bool g_waitSaid;
static bool g_isShown, g_stuckSaid, g_backNow;
static Card g_done;                   // the last card done with: it gets no second row
static std::vector<Disguise> g_lost;  // closed with our label and text on: given back when the game uses the row again

// Building a card anew raises the version by six at least: the list is emptied and gets its five rows.
static bool isDone(const Card& c) {
    if (!g_done.field || c.version - g_done.version > static_cast<uint32_t>(ROWS)) return false;
    bool rows = true;
    for (int i = 0; i < ROWS; i++) rows = rows && c.row[i] == g_done.row[i];
    if (c.field != g_done.field && !rows) return false;
    g_done = c;  // it may have moved
    return true;
}

static void fail(const char* state, const char* text) {
    g_done = g_card;
    g_state = state;
    say(text);
}

enum class Back { notYet, done, damaged, gone };

// Everything back as the game had it, without telling the card.
static Back putBack() {
    ListHead head = {};
    if (g_dressed) {
        const Off off = undress(g_memory, g_disguise);
        if (off == Off::stuck) return Back::notYet;
        if (off == Off::gone) {
            if (stillOurs(g_memory, g_card.field, g_card.version, head)) return Back::notYet;
            if (g_lost.size() >= MAX_LOST) g_lost.erase(g_lost.begin());
            g_lost.push_back(g_disguise);
            g_dressed = g_in = false;
            return Back::gone;
        }
        g_dressed = false;
    }
    for (int i = 0; i < 2; i++) {
        if (mendTwin(g_memory, g_card.field, g_card.version, PLACE)) say("the entry moved and our reference did not follow: mended");
        if (takeTwin(g_memory, g_card.field, PLACE)) {
            g_in = false;
            return Back::done;
        }
    }
    if (cutDead(g_memory, g_card.field, g_card.version)) {
        g_in = false;
        say("DAMAGED: the last row's address was dead, the list was cut to five rows; it is right again with the next scan");
        return Back::damaged;
    }
    if (stillOurs(g_memory, g_card.field, g_card.version, head)) return Back::notYet;
    g_in = false;
    return Back::gone;
}

static void giveBack() {
    for (size_t i = 0; i < g_lost.size(); i++)
        for (uint64_t field : g_fields)
            if (const Given given = giveBackLost(g_memory, field, g_lost[i]); given != Given::nothing) {
                say("a row closed with our text on was used again: given back");
                vh::invoke<void>(ARRAY_ALL_CHANGED, field);
                if (given == Given::label) continue;  // another one's row
                g_lost.erase(g_lost.begin() + static_cast<std::ptrdiff_t>(i--));
                break;
            }
}

static void put() {
    Text like = {};
    std::string cost;
    if (!findTexts(g_card, like, cost)) {
        fail("the card's texts can't be read", "the card's texts can't be read");
        return;
    }
    const long long costs = g_cost ? g_cost(priceIn(cost)) : -1;
    if (costs <= 0) return fail("no price for this car", "no price for this car");
    const std::string name = ::say(Words::price);
    const std::string price = priceLike(cost, costs);
    const uint64_t text = ourText(price, like);
    if (!text || !lend(name)) {
        fail("no text could be made", "no text could be made");
        return;
    }
    const Put result = putTwin(g_memory, g_card, PLACE);
    if (result == Put::changed) {
        g_card = Card{};
        say("the card changed meanwhile, waiting again");
        return;
    }
    if (result != Put::done) {
        fail("no place for the row", result == Put::occupied ? "the sixth place is not empty" : "no place for the row");
        return;
    }
    g_in = true;
    g_card.version++;  // as putTwin left it
    g_putAt = GetTickCount64();
    g_isShown = g_stuckSaid = g_backNow = false;
    g_disguise = Disguise{};
    g_disguise.field = g_card.field;
    g_disguise.ours = text;
    g_disguise.label = g_label;
    g_disguise.count = ROWS + 1;
    const bool on = dress(g_memory, g_disguise);
    g_dressed = g_disguise.theirs != 0;  // also when it failed half way: putBack looks again
    if (!on) {
        g_backNow = true;
        say("the row did not take our text, taking it back");
        return;
    }
#ifdef DEALER_SELFTEST
    SellRow s;
    if (findSellRow(g_memory, g_disguise, s)) {
        Text t = {};
        g_memory.read(s.text, &t, sizeof t);
        say("SELFTEST the card is shown \"" + labelText(s.label) + "\" \"" + readLetters(g_memory, t.letters) + "\"");
    }
#endif
    vh::invoke<void>(ARRAY_ADDED_AT, g_card.field, PLACE);
    g_shown++;
    g_isShown = true;
    g_state = "row shown";
    say("shown: " + name + " " + price + ", cost to register " + cost + ", list " + hex(g_card.list) + " version " + std::to_string(g_card.version));
}

// The word stays lent while a card is open: the card may look the label up again. Whether closing a card empties its list
// isn't known, so once we are off it goes back after OFF_MS whatever the list says.
static void labelWhenClosed() {
    if (!g_lent) return;
    const ULONGLONG t = GetTickCount64();
    if (!g_on && t - g_offSince >= OFF_MS) {
        giveLabelBack();
        return;
    }
    // The card we did, also one that was cut or whose field is no longer among the last ones heard of
    uint64_t list = 0;
    ListHead head = {};
    Card c;
    bool open = g_done.field && readHead(g_memory, g_done.field, list, head) && head.count == ROWS && head.version == g_done.version;
    for (size_t i = 0; i < g_fields.size() && !open; i++) open = readCard(g_memory, g_fields[i], -1, c);
    if (open) g_cardSeen = t;
    else if (t - g_cardSeen >= GONE_MS) giveLabelBack();
}

static void look() {
    // Which car was scanned is asked once for each card, at first sight: a moment later the player may look elsewhere. Not by
    // its addresses: the collector moves them.
    static bool aimed = false;
    static uint32_t version = 0;
    const ULONGLONG t = GetTickCount64();
    Card c;
    bool found = false;
    for (size_t i = g_fields.size(); i-- > 0 && !found;) found = readCard(g_memory, g_fields[i], -1, c);
    if (!found) {
        g_card = Card{};
        g_firstSeen = 0;
        aimed = false;
        return;
    }
    if (isDone(c)) {
        aimed = false;
        return;
    }
    if (g_seen && (!aimed || c.version != version)) g_seen();
    aimed = true;
    version = c.version;
    if (!g_firstSeen) {
        g_firstSeen = t;
        g_waitSaid = false;
    }
    if (!c.same(g_card)) {
        g_card = c;
        g_since = t;
    }
    if (!settled(c)) {
        g_since = t;
        if (!g_waitSaid && t - g_firstSeen > PATIENCE_MS) {
            g_waitSaid = true;
            g_state = "card seen, its memory is not at rest";
            say("card seen, not safe to change yet");
        }
        return;
    }
    if (t - g_since >= QUIET_MS) put();
}

static void finishRow() {
    const Back back = putBack();
    if (back == Back::notYet) {
        if (!g_stuckSaid && GetTickCount64() - g_putAt > HOLD_MS + STUCK_MS) {
            g_stuckSaid = true;
            g_state = "STUCK: load a save";
            say("the row can't be taken back, load a save");
        }
        return;
    }
    if (back == Back::gone) {
        g_card = Card{};  // the next card may be there already: it is looked at as any other
        g_firstSeen = 0;
        g_state = "card closed early, waiting for the next";
        say("the card was closed too soon");
        return;
    }
    g_done = g_card;
    g_done.version++;  // as takeTwin left it
    g_state = back == Back::damaged ? "card damaged until the next scan" : g_isShown ? "row shown" : "the row did not take our text";
    if (back == Back::damaged) {
        say("the card is damaged until the next scan");
        return;
    }
    say(g_isShown ? "row shown, the card's memory is back as it was" : "not shown, the card's memory is back as it was");
}

#ifdef DEALER_SELFTEST
static struct {
    uint64_t field, list[3], array[13], entries[5][3];
    uint8_t gap[0x5000];
    uint64_t rows[5][10], values[5][4];
    Text texts[5];
} g_made;
static bool g_held = false;  // turned off by the game played here
static uint64_t at(const void* p) { return reinterpret_cast<uint64_t>(p); }
static void makeCard() {
    static const char* letters[5] = {"Дубликатор ключей", "?", "?", "2 150 $", "13 500 $"};
    g_made.field = at(g_made.list);
    g_made.list[1] = at(g_made.array);
    g_made.list[2] = 5 | (92ull << 32);
    g_made.array[1] = 8 | (8ull << 32);
    g_made.array[2] = 8 | (1ull << 32);
    for (int i = 0; i < ROWS; i++) {
        g_made.texts[i] = {at(&g_made), 1, 0, at(letters[i]), i < SELL ? 0 : at(&g_made), 0, 0xA120C5Fu + static_cast<uint32_t>(i), i < SELL ? READY_LABEL : 0};
        g_made.values[i][3] = at(&g_made.texts[i]);
        g_made.rows[i][1] = LABELS[i];
        g_made.rows[i][4] = at(g_made.values[i]);
        g_made.entries[i][1] = at(g_made.rows[i]);
        g_made.entries[i][2] = ROW_TYPE;
        g_made.array[5 + i] = at(g_made.entries[i]);
    }
    const uint64_t args[1] = {at(&g_made.field)};
    onNative(ARRAY_APPENDED, args, 1, nullptr);
}
// What the game does at a bad moment, by the environment variable ROW_CASE. The row is on when this runs first.
static int rowCase() {
    static const int which = [] {
        char s[8] = {};
        GetEnvironmentVariableA("ROW_CASE", s, sizeof s);
        return atoi(s);
    }();
    return which;
}
static bool rowStays() { return rowCase() == 9; }  // unloaded with the row on
static void selfEvent() {
    const int which = rowCase();
    static bool happened = false, closed = false, again = false;
    if (again) {  // case 7, second half
        again = false;
        g_held = false;
    }
    if (closed && g_held && !g_in && !g_dressed && !g_lost.empty()) {  // case 5, second half: the next card, of the same rows
        closed = false;
        g_made.list[2] += ROWS | (static_cast<uint64_t>(ROWS) << 32);
        for (int i = 0; i < ROWS; i++) g_made.array[5 + i] = at(g_made.entries[i]);
    }
    const uint32_t version = static_cast<uint32_t>(g_made.list[2] >> 32);
    if (happened || !which || (which <= 2 || which == 5 ? !g_dressed : g_shown == 0 || g_in)) return;
    happened = true;
    if (which == 1) {  // closed with our text on, and the next card is made of the same rows
        for (int i = 0; i < ROWS; i++) g_made.array[5 + i] = at(g_made.entries[i]);
        g_made.array[5 + ROWS] = 0;
        g_made.list[2] = 5 | (static_cast<uint64_t>(version + 6) << 32);
    }
    if (which == 2) {  // the last row's entry moves, and the sixth place does not follow
        for (auto& w : g_made.entries[ROWS - 1]) w = 0xDDDDDDDDDDDDDDDDull;
    }
    if (which == 7) {  // turned off and on with the card open
        g_held = true;
        again = true;
    }
    if (which == 6) {  // closed for good
        for (int i = 0; i <= ROWS; i++) g_made.array[5 + i] = 0;
        g_made.list[2] = static_cast<uint64_t>(version + 1) << 32;
    }
    if (which == 5) {  // closed with our text on, and the mod turned off
        for (int i = 0; i <= ROWS; i++) g_made.array[5 + i] = 0;
        g_made.list[2] = static_cast<uint64_t>(version + 1) << 32;
        g_held = true;
        closed = true;
    }
    if (which == 3) g_made.list[2] += 1ull << 32;  // the same card, touched by the game
    if (which == 4) g_made.list[2] += 6ull << 32;  // the next card, after an undisturbed one
}
static bool madeCardIsBack() {
    bool ok = static_cast<uint32_t>(g_made.list[2]) == ROWS && g_made.array[5 + ROWS] == 0;
    for (int i = 0; i < ROWS; i++)
        ok = ok && g_made.array[5 + i] == at(g_made.entries[i]) && g_made.rows[i][1] == LABELS[i] && g_made.values[i][3] == at(&g_made.texts[i]);
    return ok;
}
#endif

static void turnOn() {
    if (!g_lent && g_lost.empty()) g_fields.clear();
    g_card = Card{};
    g_firstSeen = 0;
    static bool appended = false, cleared = false;  // either one is enough; one refused is asked for again next time
    if (!appended) appended = nativeWatch(ARRAY_APPENDED, onNative) != FALSE;
    if (!cleared) cleared = nativeWatch(ARRAY_CLEARED, onNative) != FALSE;
    const bool heard = appended || cleared;
    g_state = heard ? "on, waiting for a card" : "can't listen to the game";
    say(heard ? "on, scan a car" : "can't listen to the game");
#ifdef DEALER_SELFTEST
    if (!g_made.field) makeCard();
    g_ring[0] = at(&g_made.field);
#endif
}

// Every loop, WANTED or not: what was begun is finished first.
static void step(bool wanted) {
#ifdef DEALER_SELFTEST
    wanted = wanted && !g_held;
#endif
    static bool on = false;
    g_on = wanted;
    if (g_in || g_dressed) {
        // The rest waits: nothing else is done while the list is not the game's own. Turning off cuts it short.
        collectFields();
        if (g_dressed && mendTwin(g_memory, g_card.field, g_card.version, PLACE, g_label)) say("mended while our text was on");
        bool over = !g_on || g_backNow || GetTickCount64() - g_putAt >= HOLD_MS;
#ifdef DEALER_SELFTEST
        over = over && !rowStays();
#endif
        if (over) finishRow();
    } else if (g_on != on) {
        on = !on;
        if (on) {
            turnOn();
        } else {
            g_state = "off";
            g_offSince = GetTickCount64();
            say("off");
        }
    } else if (on) {
        collectFields();
        giveBack();
        labelWhenClosed();
        look();
    } else if (g_lent || !g_lost.empty()) {  // off, but not everything is the game's again
        collectFields();
        giveBack();
        labelWhenClosed();
    }
#ifdef DEALER_SELFTEST
    selfEvent();
#endif
}

// Before a reload takes the .asi away: on the script thread.
static void leave() {
    g_on = false;
#ifdef DEALER_SELFTEST
    const bool rowOn = g_in && g_dressed;
#endif
    for (int i = 0; i < 4 && (g_in || g_dressed); i++) putBack();
#ifdef DEALER_SELFTEST
    if (!g_lost.empty()) printf("SELFTEST a lost row at unload\n");
#endif
    collectFields();
    giveBack();
    giveLabelBack();
#ifdef DEALER_SELFTEST  // the simulator checks its expectations before this runs, so the result goes to the console
    printf("SELFTEST unload%s %s\n", rowOn ? " with the row on" : "", g_shown > 0 && !g_in && !g_dressed && madeCardIsBack() && labelText(joaat("INTERACT_THREATEN")) == "Угрожать" ? "ok: the card is as the game made it" : "wrong");
    if (static_cast<uint32_t>(g_made.list[2]) == ROWS && g_made.array[5 + ROWS] == 0 && g_made.array[5 + ROWS - 1] == g_made.array[5 + SELL]) printf("SELFTEST cut\n");
    fflush(stdout);
#endif
}

}  // namespace waink
