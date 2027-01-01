// card.h against a made-up card in this program's own memory.
#include <cstdio>
#include <cstring>
#include "card.h"

struct Entry { uint64_t type, row, kind; };
struct Row { uint64_t w[10]; };
struct World {
    uint64_t field;
    uint64_t list[3];
    uint64_t array[5 + 8];
    Entry entries[8];
    uint8_t gap[0x5000];
    Row rows[8];
    uint64_t value[4];
};
static World w;
static uint64_t at(const void* p) { return reinterpret_cast<uint64_t>(p); }

static int g_writes, g_breakAt;  // the game changes the list just after our write number g_breakAt
static bool rd(uint64_t a, void* to, size_t n) {
    memcpy(to, reinterpret_cast<const void*>(a), n);
    return true;
}

static void setHead(uint32_t count, uint32_t version) { w.list[2] = count | (static_cast<uint64_t>(version) << 32); }
static uint32_t count() { return static_cast<uint32_t>(w.list[2]); }
static uint64_t& slot(int i) { return w.array[5 + i]; }

static bool g_moves;  // instead of closing, the collector moves two entries: the old ones are dead, the version stays
static void moveEntry(int i, int to) {
    const uint64_t old = at(&w.entries[i]);
    w.entries[to] = w.entries[i];
    for (int k = 0; k < 8; k++)
        if (slot(k) == old) slot(k) = at(&w.entries[to]);
    memset(&w.entries[i], 0xDD, sizeof(Entry));
}
static bool wr(uint64_t a, const void* from, size_t n) {
    memcpy(reinterpret_cast<void*>(a), from, n);
    if (++g_writes == g_breakAt) {
        if (g_moves) {
            moveEntry(3, 6);
            moveEntry(4, 7);
        } else {  // the card is closed
            for (int i = 0; i < 8; i++) slot(i) = 0;
            setHead(0, 93);
        }
    }
    return true;
}
// Nothing in the list or behind it points at a dead entry, and the rows are the known ones.
static bool alive() {
    Card c;
    if (count() == 5) return readCard({rd, wr}, at(&w.field), -1, c) && slot(5) == 0;
    return count() == 6 && (readCard({rd, wr}, at(&w.field), 4, c) || readCard({rd, wr}, at(&w.field), 5, c));
}
static const Memory mem = {rd, wr};

static Card reset(uint32_t room = 8) {
    memset(&w, 0, sizeof w);
    w.field = at(w.list);
    w.list[0] = 0x1111;
    w.list[1] = at(w.array);
    setHead(5, 92);
    w.array[0] = 0x2222;
    w.array[1] = room | (static_cast<uint64_t>(room) << 32);
    w.array[2] = 8 | (1ull << 32);
    for (int i = 0; i < ROWS; i++) {
        w.rows[i].w[0] = 0x3333;
        w.rows[i].w[1] = LABELS[i];
        w.rows[i].w[4] = at(w.value);
        w.entries[i] = {0x4444, at(&w.rows[i]), ROW_TYPE};
        slot(i) = at(&w.entries[i]);
    }
    g_writes = g_breakAt = 0;
    g_moves = false;
    Card c;
    readCard(mem, at(&w.field), -1, c);
    return c;
}

static int g_ok, g_bad;
static void check(bool ok, const char* what) {
    if (ok) g_ok++;
    else g_bad++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
static bool original() {
    for (int i = 0; i < ROWS; i++)
        if (slot(i) != at(&w.entries[i])) return false;
    return slot(5) == 0 && count() == 5;
}

int main() {
    Card c = reset(), now;
    check(c.count == ROWS && readCard(mem, at(&w.field), -1, now) && settled(now), "the card is recognised and settled");
    for (int place = 4; place <= 5; place++) {
        c = reset();
        check(putTwin(mem, c, place) == Put::done && count() == 6 && slot(place) == slot(SELL) && (w.list[2] >> 32) == 93, "the row goes in");
        check(readCard(mem, at(&w.field), place, now) && slot(place == 4 ? 5 : 4) == at(&w.entries[4]), "six rows, the last one still there");
        Card fresh;
        check(!readCard(mem, at(&w.field), -1, fresh), "a card with the row in is not a fresh one");
        check(takeTwin(mem, at(&w.field), place) && original(), "taken out: the list is as it was");
    }
    c = reset(5);
    check(c.count == ROWS && putTwin(mem, c, 4) == Put::noRoom && g_writes == 0, "no free place: nothing written");
    reset();
    w.rows[2].w[1] = 0x1234;
    check(!readCard(mem, at(&w.field), -1, now), "another label: refused");
    reset();
    setHead(4, 92);
    check(!readCard(mem, at(&w.field), -1, now), "four rows: refused");
    reset();
    w.entries[1].kind = 0x1A45344B;
    check(!readCard(mem, at(&w.field), -1, now), "another kind of entry: refused");
    c = reset();
    slot(5) = 0x9990;
    check(putTwin(mem, c, 4) == Put::occupied && slot(5) == 0x9990 && g_writes == 0, "the free place is taken: nothing written");

    for (int place = 4; place <= 5; place++) {
        for (int k = 1; k <= (place == 4 ? 2 : 1); k++) {
            c = reset();
            g_breakAt = k;
            check(putTwin(mem, c, place) == Put::changed && count() == 0 && slot(4) == 0 && slot(5) == 0, "closed while writing: the empty list stays empty");
            c = reset();
            g_breakAt = k;
            g_moves = true;
            check(putTwin(mem, c, place) == Put::changed && count() == 5 && alive(), "entries moved while writing: no row, no dead reference");
        }
        c = reset();
        moveEntry(3, 6);
        moveEntry(4, 7);
        check(putTwin(mem, c, place) == Put::changed && g_writes == 0 && alive(), "entries moved since the card was seen: nothing written");
        c = reset();
        putTwin(mem, c, place);
        moveEntry(3, 6);
        moveEntry(4, 7);
        check(takeTwin(mem, at(&w.field), place) && count() == 5 && alive(), "moved with the row in, then taken out");
        c = reset();
        putTwin(mem, c, place);
        g_writes = 0;
        g_breakAt = 1;
        g_moves = true;
        takeTwin(mem, at(&w.field), place);
        check(count() == 5 && alive(), "moved while being taken out");
    }

    c = reset();
    putTwin(mem, c, 4);
    g_writes = 0;
    g_breakAt = 1;
    const auto lateClear = [](uint64_t a, const void* from, size_t n) {  // closed just BEFORE our write lands
        if (++g_writes == 1) {
            for (int i = 0; i < 8; i++) slot(i) = 0;
            setHead(0, 94);
        }
        memcpy(reinterpret_cast<void*>(a), from, n);
        return true;
    };
    g_writes = 0;
    check(!takeTwin({rd, lateClear}, at(&w.field), 4) && count() == 0 && slot(4) == 0 && slot(5) == 0, "closed while being taken out: the empty list stays empty");

    c = reset();
    putTwin(mem, c, 5);
    w.entries[6] = w.entries[3];
    slot(3) = at(&w.entries[6]);
    check(!mendTwin(mem, at(&w.field), 92, 5) && slot(5) != slot(3), "another version: not ours to mend");
    check(mendTwin(mem, at(&w.field), 93, 5) && slot(5) == slot(3), "the entry moved and only one reference followed: mended");
    check(!mendTwin(mem, at(&w.field), 93, 5), "nothing to mend");
    c = reset();
    putTwin(mem, c, 5);
    w.rows[6] = w.rows[0];
    w.rows[6].w[1] = 0xABCD;
    w.entries[6] = {0x4444, at(&w.rows[6]), ROW_TYPE};
    slot(5) = at(&w.entries[6]);
    setHead(6, 101);
    check(!mendTwin(mem, at(&w.field), 93, 5) && slot(5) == at(&w.entries[6]), "the game's own sixth row is left alone");

    c = reset();
    putTwin(mem, c, 4);
    memset(&w.entries[4], 0xDD, sizeof(Entry));
    check(cutDead(mem, at(&w.field), 93) && count() == 5 && slot(4) == slot(3) && slot(5) == 0, "the last row's address is dead: cut, nothing dead left");
    c = reset();
    putTwin(mem, c, 4);
    check(!cutDead(mem, at(&w.field), 93) && count() == 6, "it is alive: not cut");

    Card young;
    young.count = ROWS;
    for (int i = 0; i < ROWS; i++) {
        young.entry[i] = 0x265393C00 + 0x98u * static_cast<unsigned>(i);
        young.row[i] = young.entry[i] + 0x20;
    }
    check(!settled(young), "just made, all mixed together: not settled");
    Card seen;  // the addresses the probe saw in the game
    seen.count = ROWS;
    const uint64_t e[] = {0x26570BA48, 0x26570BA60, 0x26570BA78, 0x26570BA90, 0x26570BAD8};
    const uint64_t r[] = {0x2658E8B80, 0x2658E8B30, 0x2658E8AE0, 0x2658A7E20, 0x2658A7DD0};
    for (int i = 0; i < ROWS; i++) {
        seen.entry[i] = e[i];
        seen.row[i] = r[i];
    }
    check(settled(seen), "the real card at the mark: settled");
    printf("%d of %d\n", g_ok, g_ok + g_bad);
    return g_bad ? 1 : 0;
}
