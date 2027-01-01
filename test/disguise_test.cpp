// disguise.h against a made-up card in this program's own memory.
#include <cstdio>
#include <cstring>
#include "disguise.h"

static struct {
    uint64_t field, list[3], array[13], entries[8][3];
    uint8_t gap[0x5000];
    uint64_t rows[8][10], values[8][4];
    Text texts[8], ours;
} w;
static uint64_t at(const void* p) { return reinterpret_cast<uint64_t>(p); }

static int g_steps, g_event, g_kind;  // before read or write number g_event: 1 the row moves, 2 the card is closed
static void moveRow() {
    memcpy(w.values[6], w.values[SELL], sizeof w.values[6]);
    memcpy(w.rows[6], w.rows[SELL], sizeof w.rows[6]);
    w.rows[6][4] = at(w.values[6]);
    w.entries[6][0] = 0x4444;
    w.entries[6][1] = at(w.rows[6]);
    w.entries[6][2] = ROW_TYPE;
    for (int i = 0; i < 8; i++)
        if (w.array[5 + i] == at(w.entries[SELL])) w.array[5 + i] = at(w.entries[6]);
}
static void step() {
    if (++g_steps != g_event) return;
    if (g_kind == 1) moveRow();
    if (g_kind == 2) {
        for (int i = 0; i < 8; i++) w.array[5 + i] = 0;
        w.list[2] = 94ull << 32;
    }
}
static bool rd(uint64_t a, void* to, size_t n) {
    step();
    memcpy(to, reinterpret_cast<const void*>(a), n);
    return true;
}
static bool wr(uint64_t a, const void* from, size_t n) {
    step();
    memcpy(reinterpret_cast<void*>(a), from, n);
    return true;
}
static const Memory mem = {rd, wr};
constexpr uint32_t OURS = 0x12345678;

static Disguise reset() {
    memset(&w, 0, sizeof w);
    g_steps = g_event = g_kind = 0;
    w.field = at(w.list);
    w.list[1] = at(w.array);
    w.list[2] = 5 | (92ull << 32);
    w.array[1] = 8 | (8ull << 32);
    w.array[2] = 8 | (1ull << 32);
    for (int i = 0; i < ROWS; i++) {
        w.texts[i].functions = at(&w);
        w.texts[i].users = 1;
        w.rows[i][1] = LABELS[i];
        w.rows[i][4] = at(w.values[i]);
        w.values[i][3] = at(&w.texts[i]);
        w.entries[i][0] = 0x4444;
        w.entries[i][1] = at(w.rows[i]);
        w.entries[i][2] = ROW_TYPE;
        w.array[5 + i] = at(w.entries[i]);
    }
    Disguise d;
    d.field = at(&w.field);
    d.ours = at(&w.ours);
    d.label = OURS;
    d.count = ROWS;
    return d;
}
// The live SELL row is the game's again.
static bool clean() {
    if (static_cast<uint32_t>(w.list[2]) == 0) return true;
    const uint64_t* e = reinterpret_cast<const uint64_t*>(w.array[5 + SELL]);
    const uint64_t* r = reinterpret_cast<const uint64_t*>(e[1]);
    return static_cast<uint32_t>(r[1]) == LABELS[SELL] && reinterpret_cast<const uint64_t*>(r[4])[3] == at(&w.texts[SELL]);
}

static int g_ok, g_bad;
static void check(bool ok, const char* what) {
    if (ok) g_ok++;
    else g_bad++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}

int main() {
    Disguise d = reset();
    check(dress(mem, d) && w.rows[SELL][1] == OURS && w.values[SELL][3] == at(&w.ours) && d.theirs == at(&w.texts[SELL]), "ours goes on");
    check(undress(mem, d) == Off::done && clean(), "and comes off: the row is as it was");
    check(undress(mem, d) == Off::done && clean(), "once more changes nothing");
    d = reset();
    dress(mem, d);
    moveRow();
    check(undress(mem, d) == Off::done && clean(), "the row moved with ours on: found and given back");
    d = reset();
    dress(mem, d);
    w.array[5 + SELL] = w.array[5 + 0];
    check(undress(mem, d) == Off::gone, "another row in its place: left alone");

    d = reset();
    dress(mem, d);
    w.list[2] = 5 | (99ull << 32);
    w.texts[SELL].functions = 0;
    w.values[SELL][3] = at(&w.ours);
    check(giveBackLost(mem, d.field, d) == Given::nothing && w.values[SELL][3] == at(&w.ours), "the game's text is gone: no dead address is written");

    // Two cards closed with ours on, made of different rows. The second card's row is used again first.
    d = reset();
    dress(mem, d);
    Disguise d2 = d;
    d2.ours = at(&w.texts[6]);
    w.texts[7] = w.texts[SELL];
    w.values[7][3] = at(&w.texts[7]);
    w.rows[7][1] = LABELS[SELL];
    w.rows[7][4] = at(w.values[7]);
    w.entries[7][0] = 0x4444;
    w.entries[7][1] = at(w.rows[7]);
    w.entries[7][2] = ROW_TYPE;
    w.array[5 + SELL] = at(w.entries[7]);
    const bool second = dress(mem, d2);
    const Given first = giveBackLost(mem, d.field, d), then = giveBackLost(mem, d.field, d2);
    check(second && first == Given::label && then == Given::all && w.rows[7][1] == LABELS[SELL] && w.values[7][3] == at(&w.texts[7]),
          "two lost rows: the second one gets its own back");
    w.array[5 + SELL] = at(w.entries[SELL]);
    check(giveBackLost(mem, d.field, d) == Given::all && clean(), "and the first one is not forgotten");

    int bad[3] = {}, tried[3] = {};
    for (int kind = 1; kind <= 2; kind++)
        for (int event = 1; event <= 60; event++) {
            d = reset();
            g_kind = kind;
            g_event = event;  // anywhere: while going on, or while coming off
            const bool on = dress(mem, d);
            const Off off = on ? undress(mem, d) : Off::done;
            if (g_steps < event) break;
            tried[kind]++;
            bool ok = off != Off::stuck;
            if (kind == 2) {  // closed: then the next card is built out of the same rows
                g_event = 0;
                for (int i = 0; i < ROWS; i++) w.array[5 + i] = at(w.entries[i]);
                w.list[2] = 5 | (99ull << 32);
                if (d.theirs) giveBackLost(mem, d.field, d);
            }
            ok = ok && clean();
            if (!ok) {
                bad[kind]++;
                printf("  kind %d, step %d: not clean\n", kind, event);
            }
        }
    printf("  moved at %d places, %d bad; closed at %d places, %d bad\n", tried[1], bad[1], tried[2], bad[2]);
    check(tried[1] > 10 && bad[1] == 0, "the row moves before any one step: given back");
    check(tried[2] > 10 && bad[2] == 0, "the card is closed before any one step, the next one uses the same rows: clean");

    const std::string nbsp = "\xC2\xA0";
    check(priceIn("13" + nbsp + "500" + nbsp + "$") == 13500 && priceIn("$2,150") == 2150 && priceIn("abc") == -1 && priceIn("12345678901") == -1, "prices are read");
    check(priceLike("13" + nbsp + "500" + nbsp + "$", 16900) == "16" + nbsp + "900" + nbsp + "$", "written like the Russian one");
    check(priceLike("$13,500", 1250000) == "$1,250,000" && priceLike("$900", 1150) == "$1150", "written like the English one");
    const char* text = "2 150 $";
    check(readLetters(mem, at(text)) == text && readLetters(mem, at("a\x01")).empty(), "letters are read, anything else is not");
    printf("%d of %d\n", g_ok, g_ok + g_bad);
    return g_bad ? 1 : 0;
}
