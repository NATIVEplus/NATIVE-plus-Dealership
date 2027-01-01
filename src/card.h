// The WAiNK card's list of rows in the game's script memory, as the probe read it on 2026-12-27 (PLAN.md), and the one
// change this test makes to it: a second reference to a row that is already there. No object is made, so the garbage
// collector only ever meets its own. No game and no natives in here: the memory is reached through Memory.
#pragma once
#include <cstddef>
#include <cstdint>

struct Memory {
    bool (*read)(uint64_t from, void* to, size_t n);
    bool (*write)(uint64_t to, const void* from, size_t n);
};

constexpr int ROWS = 5, SELL = 3;
constexpr uint32_t LABELS[ROWS] = {0x24E729CD, 0x10726E92, 0xBCC99828, 0x11F329CB, 0xC54DE3F2};
constexpr uint32_t ROW_TYPE = 0x3CDA1865;  // the kind of row an entry says it holds
constexpr uint64_t SLOTS = 0x28;           // where an array's elements start

struct Card {
    uint64_t field = 0;  // where the card keeps its list: what the game's own notices are given
    uint64_t list = 0, items = 0;
    uint32_t version = 0, room = 0;
    uint64_t entry[ROWS + 1] = {}, row[ROWS + 1] = {};
    int count = 0;

    bool same(const Card& o) const {
        if (field != o.field || list != o.list || items != o.items || version != o.version || count != o.count) return false;
        for (int i = 0; i < count; i++)
            if (entry[i] != o.entry[i] || row[i] != o.row[i]) return false;
        return true;
    }
};

inline bool isAddress(uint64_t v) { return v >= 0x10000 && v < 0x7FFFFFFF0000ull && v % 8 == 0; }

struct ListHead {
    uint64_t type, items;
    uint32_t count, version;
};

struct ArrayHead {
    uint64_t type;
    uint32_t length, length2, size, dimensions;
};

inline bool readHead(const Memory& m, uint64_t field, uint64_t& list, ListHead& head) {
    return isAddress(field) && m.read(field, &list, 8) && isAddress(list) && m.read(list, &head, sizeof head) && isAddress(head.items);
}

// Reads the card's list at FIELD. TWIN is -1, or the place that holds a second reference to the SELL row. False for
// anything that is not exactly the known card: count, kind of entries, every label in order.
inline bool readCard(const Memory& m, uint64_t field, int twin, Card& c) {
    c = Card{};
    ListHead head = {};
    if (!readHead(m, field, c.list, head)) return false;
    c.field = field;
    c.items = head.items;
    c.version = head.version;
    c.count = twin < 0 ? ROWS : ROWS + 1;
    const uint32_t count = static_cast<uint32_t>(c.count);
    if (head.count != count) return false;
    ArrayHead array = {};
    if (!m.read(c.items, &array, sizeof array) || array.length != array.length2 || array.size != 8 || array.dimensions != 1) return false;
    if (array.length < count || array.length > 64) return false;
    c.room = array.length;
    if (!m.read(c.items + SLOTS, c.entry, 8u * count)) return false;
    uint64_t entryType = 0, rowType = 0;
    for (int i = 0; i < c.count; i++) {
        uint64_t e[3] = {}, r[5] = {};
        if (!isAddress(c.entry[i]) || !m.read(c.entry[i], e, sizeof e) || !isAddress(e[1]) || !m.read(e[1], r, sizeof r)) return false;
        c.row[i] = e[1];
        if (i == 0) {
            entryType = e[0];
            rowType = r[0];
        }
        int is = i;
        if (twin >= 0 && i >= twin) is = i == twin ? SELL : i - 1;
        if (e[0] != entryType || static_cast<uint32_t>(e[2]) != ROW_TYPE || r[0] != rowType || static_cast<uint32_t>(r[1]) != LABELS[is] || !isAddress(r[4]))
            return false;
    }
    return twin < 0 || c.entry[twin] == c.entry[SELL];
}

// New objects lie mixed together where they were made, and the collector soon moves them to pages of one size each: rows
// 0x50 apart, entries 0x18 apart. A reference written before that move would need telling the collector, so wait for it.
inline bool settled(const Card& c) {
    const auto apart = [](uint64_t a, uint64_t b) { return a > b ? a - b : b - a; };
    for (int i = 0; i < c.count; i++)
        for (int k = 0; k < c.count; k++) {
            if (apart(c.entry[i], c.row[k]) < 0x4000) return false;
            const uint64_t entries = apart(c.entry[i], c.entry[k]), rows = apart(c.row[i], c.row[k]);
            if (entries < 0x1000 && entries % 0x18) return false;
            if (rows < 0x1000 && rows % 0x50) return false;
        }
    return true;
}

enum class Put { done, noRoom, occupied, changed, failed };

inline uint64_t slotAt(uint64_t items, int slot) { return items + SLOTS + 8u * static_cast<uint32_t>(slot); }
inline bool readSlot(const Memory& m, uint64_t items, int slot, uint64_t& value) { return m.read(slotAt(items, slot), &value, 8); }
inline bool writeSlot(const Memory& m, uint64_t items, int slot, uint64_t value) { return m.write(slotAt(items, slot), &value, 8); }
inline bool slotIs(const Memory& m, uint64_t items, int slot, uint64_t value) {
    uint64_t v = 0;
    return readSlot(m, items, slot, v) && v == value;
}
inline bool writeCount(const Memory& m, const Card& c, uint32_t count) {  // both in one write: nobody sees half of it
    const uint32_t both[2] = {count, c.version + 1};
    return m.write(c.list + offsetof(ListHead, count), both, sizeof both);
}

// Is ENTRY an entry for the row with this label?
inline bool entryIs(const Memory& m, uint64_t entry, uint32_t label) {
    uint64_t e[3] = {}, r[2] = {};
    return isAddress(entry) && m.read(entry, e, sizeof e) && static_cast<uint32_t>(e[2]) == ROW_TYPE && isAddress(e[1]) && m.read(e[1], r, sizeof r) &&
           static_cast<uint32_t>(r[1]) == label;
}

// Is the list still the one in C, untouched? (Its entries can have moved all the same: the collector keeps the version.)
inline bool unchanged(const Memory& m, const Card& c) {
    uint64_t list = 0;
    ListHead head = {};
    return readHead(m, c.field, list, head) && list == c.list && head.items == c.items && head.version == c.version &&
           head.count == static_cast<uint32_t>(c.count);
}

// Puts a second reference to the SELL row at place AT (4: between it and the last row, 5: at the end). SEEN is the card as
// it was watched: it is read again here, so no address is older than this call. The game's other threads and the collector
// run meanwhile, so the count, which makes the row real, is written last, and only if every slot holds what it should.
inline Put putTwin(const Memory& m, const Card& seen, int at) {
    Card c;
    if (seen.count != ROWS || (at != SELL + 1 && at != ROWS)) return Put::failed;
    if (!readCard(m, seen.field, -1, c) || !c.same(seen)) return Put::changed;
    if (c.room < ROWS + 1) return Put::noRoom;
    uint64_t v = 1;
    if (!readSlot(m, c.items, ROWS, v)) return Put::failed;
    if (v) return Put::occupied;
    const bool between = at != ROWS;
    const uint64_t sell = c.entry[SELL], last = c.entry[ROWS - 1], sixth = between ? last : sell;
    bool wrote = writeSlot(m, c.items, ROWS, sixth), good = wrote;
    bool overLast = false;  // the last row's own slot holds our reference now
    if (between && good) {
        good = unchanged(m, c) && slotIs(m, c.items, ROWS - 1, last);
        if (good) wrote = good = overLast = writeSlot(m, c.items, ROWS - 1, sell);
    }
    if (good) {
        good = unchanged(m, c) && slotIs(m, c.items, ROWS, sixth) && slotIs(m, c.items, ROWS - 1, between ? sell : last);
        for (int i = 0; i <= SELL && good; i++) good = slotIs(m, c.items, i, c.entry[i]);
    }
    if (good && writeCount(m, c, ROWS + 1)) return Put::done;
    // Taken back. If the game emptied the list meanwhile, empty is right.
    uint64_t list = 0;
    ListHead head = {};
    const bool full = readHead(m, c.field, list, head) && head.items == c.items && head.count == ROWS;
    if (overLast && readSlot(m, c.items, ROWS - 1, v) && !entryIs(m, v, LABELS[ROWS - 1])) {
        uint64_t moved = 0;  // slot 6 may have followed the last row's entry
        const bool followed = readSlot(m, c.items, ROWS, moved) && entryIs(m, moved, LABELS[ROWS - 1]);
        if (full) writeSlot(m, c.items, ROWS - 1, followed ? moved : last);
        else if (v == sell) writeSlot(m, c.items, ROWS - 1, 0);
    }
    if (readSlot(m, c.items, ROWS, v) && (v == sixth || (full && v))) writeSlot(m, c.items, ROWS, 0);
    return wrote ? Put::changed : Put::failed;
}

// Takes it out again. False when the card is not the one with our row, or changed meanwhile.
inline bool takeTwin(const Memory& m, uint64_t field, int at) {
    Card now;
    if (!readCard(m, field, at, now) || !unchanged(m, now)) return false;
    if (at != ROWS) {
        if (!writeSlot(m, now.items, ROWS - 1, now.entry[ROWS])) return false;
        uint64_t v = 0;  // moved in between: the sixth slot has the newer address
        if (readSlot(m, now.items, ROWS, v) && v != now.entry[ROWS] && entryIs(m, v, LABELS[ROWS - 1])) writeSlot(m, now.items, ROWS - 1, v);
    }
    if (unchanged(m, now)) return writeCount(m, now, ROWS) && writeSlot(m, now.items, ROWS, 0);
    uint64_t list = 0, v = 0;  // the game emptied the list meanwhile: what we wrote in the last row's place goes too
    ListHead head = {};
    if (at != ROWS && readHead(m, field, list, head) && head.items == now.items && head.count < ROWS && readSlot(m, now.items, ROWS - 1, v) &&
        v == now.entry[ROWS])
        writeSlot(m, now.items, ROWS - 1, 0);
    return false;
}

// The collector moved the row's entry and only one of the two references followed: the other gets the same address.
// VERSION is the list's as we left it: the collector keeps it, the game's own changes don't. True when it had to.
inline bool mendTwin(const Memory& m, uint64_t field, uint32_t version, int at, uint32_t sellLabel = LABELS[SELL]) {
    uint64_t list = 0, original = 0, twin = 0;
    ListHead head = {};
    if (!readHead(m, field, list, head) || head.count != ROWS + 1 || head.version != version) return false;
    if (!readSlot(m, head.items, SELL, original) || !readSlot(m, head.items, at, twin) || original == twin || !twin) return false;
    return entryIs(m, original, sellLabel) && writeSlot(m, head.items, at, original);
}

// Is the list still the one we left: six entries, at our version?
inline bool stillOurs(const Memory& m, uint64_t field, uint32_t version, ListHead& head) {
    uint64_t list = 0;
    return readHead(m, field, list, head) && head.count == ROWS + 1 && head.version == version;
}

// The last row's entry moved and the sixth place, the only one that held it, did not follow: that address is dead. The
// list is cut to five, the twin standing in for the last row until the card is built again, so nothing dead is left.
inline bool cutDead(const Memory& m, uint64_t field, uint32_t version) {
    ListHead head = {};
    uint64_t v = 0, list = 0;
    if (!stillOurs(m, field, version, head) || !readSlot(m, head.items, ROWS, v) || entryIs(m, v, LABELS[ROWS - 1])) return false;
    if (!m.read(field, &list, 8)) return false;
    const uint32_t both[2] = {ROWS, version + 1};
    return m.write(list + offsetof(ListHead, count), both, sizeof both) && writeSlot(m, head.items, ROWS, 0);
}
