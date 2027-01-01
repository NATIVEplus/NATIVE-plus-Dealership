// Gives the SELL row another label and another text for a moment, and gives them back. Only plain numbers are written: the
// label's hash, and the address of a text, which is the engine's own counted object outside the garbage collected memory.
// No game and no natives in here. Offsets from the probe's log of 2026-12-27 (PLAN.md).
#pragma once
#include <string>
#include "card.h"

// A text as the engine keeps it. 10 of the 10 ready made labels in the log look like this; a built one (a price) has owner.
struct Text {
    uint64_t functions;
    uint32_t users, zero;
    uint64_t letters, owner, unknown;
    uint32_t label, kind;
};
static_assert(sizeof(Text) == 0x30, "the engine's size");
constexpr uint32_t READY_LABEL = 0x04000000;

constexpr uint64_t ROW_LABEL = 0x08, ROW_VALUE = 0x20, VALUE_TEXT = 0x18;

inline bool readText(const Memory& m, uint64_t value, uint64_t& address, Text& t) {
    return isAddress(value) && m.read(value + VALUE_TEXT, &address, 8) && isAddress(address) && m.read(address, &t, sizeof t) && isAddress(t.functions) &&
           t.users > 0 && t.users < 0x40000000 && t.zero == 0;
}

// Reads letters up to the closing 0, MAX at most. Empty when it isn't readable text.
inline std::string readLetters(const Memory& m, uint64_t from, size_t max = 128) {
    std::string s;
    char c = 0;
    for (size_t i = 0; from >= 0x10000 && from < 0x7FFFFFFF0000ull && i < max; i++) {
        if (!m.read(from + i, &c, 1)) return "";
        if (!c) return s;
        if (static_cast<unsigned char>(c) < 0x20) return "";
        s += c;
    }
    return "";
}

// The number in a price such as "13 500 $" or "$13,500": -1 when there is none, or more than a price would have.
inline long long priceIn(const std::string& s) {
    long long n = 0;
    int digits = 0;
    for (char c : s)
        if (c >= '0' && c <= '9') {
            n = n * 10 + (c - '0');
            if (++digits > 9) return -1;
        }
    return digits ? n : -1;
}

// N written the way LIKE is: what stands before and after its digits, and what parts its thousands.
inline std::string priceLike(const std::string& like, long long n) {
    const size_t first = like.find_first_of("0123456789"), last = like.find_last_of("0123456789");
    if (first == std::string::npos) return std::to_string(n);
    std::string parts;
    const std::string middle = like.substr(first, last - first + 1);
    const size_t gap = middle.find_first_not_of("0123456789");
    if (gap != std::string::npos) parts = middle.substr(gap, middle.find_first_of("0123456789", gap) - gap);
    std::string s = std::to_string(n);
    for (int at = static_cast<int>(s.size()) - 3; at > 0 && !parts.empty(); at -= 3) s.insert(static_cast<size_t>(at), parts);
    return like.substr(0, first) + s + like.substr(last + 1);
}

struct Disguise {
    uint64_t field = 0;
    uint64_t ours = 0, theirs = 0;  // the texts
    uint32_t label = 0;             // ours
    int count = 0;                  // the list's while it is on
};

struct SellRow {
    uint64_t row = 0, value = 0, text = 0;
    uint32_t label = 0;
};

// The row in the SELL place now, wherever the collector has put it. It must carry the game's label or ours.
inline bool findSellRow(const Memory& m, const Disguise& d, SellRow& s) {
    uint64_t list = 0, entry = 0, e[3] = {}, r[5] = {};
    ListHead head = {};
    if (!readHead(m, d.field, list, head) || head.count != static_cast<uint32_t>(d.count) || !readSlot(m, head.items, SELL, entry)) return false;
    if (!isAddress(entry) || !m.read(entry, e, sizeof e) || static_cast<uint32_t>(e[2]) != ROW_TYPE || !isAddress(e[1]) || !m.read(e[1], r, sizeof r)) return false;
    s.row = e[1];
    s.label = static_cast<uint32_t>(r[1]);
    s.value = r[4];
    return (s.label == LABELS[SELL] || s.label == d.label) && isAddress(s.value) && m.read(s.value + VALUE_TEXT, &s.text, 8);
}

inline bool writeRow(const Memory& m, const SellRow& s, uint32_t label, uint64_t text) {
    return m.write(s.value + VALUE_TEXT, &text, 8) && m.write(s.row + ROW_LABEL, &label, 4);
}

enum class Off { done, gone, stuck };

// Back to the game's own label and text. gone: the game has thrown the row away meanwhile, there is nothing to give back.
inline Off undress(const Memory& m, const Disguise& d) {
    for (int i = 0; i < 4; i++) {  // again when the row moved under our hands
        SellRow s;
        if (!findSellRow(m, d, s)) return Off::gone;
        const bool labelOurs = s.label == d.label, textOurs = s.text == d.ours;
        if (!labelOurs && !textOurs) return Off::done;
        if (textOurs && !m.write(s.value + VALUE_TEXT, &d.theirs, 8)) continue;
        if (labelOurs && !m.write(s.row + ROW_LABEL, &LABELS[SELL], 4)) continue;
    }
    SellRow s;
    if (!findSellRow(m, d, s)) return Off::gone;
    return s.label == LABELS[SELL] && s.text != d.ours ? Off::done : Off::stuck;
}

// The card was closed with ours on. If the game uses that row again, in the list at FIELD, it gets its own label and text
// back. LOST.theirs is still counted as used, so it is still there; it is looked at all the same.
// Every lost row has the same label of ours, only the text tells whose row it is: label means LOST is still to be found.
enum class Given { nothing, label, all };
inline Given giveBackLost(const Memory& m, uint64_t field, const Disguise& lost) {
    Disguise d = lost;
    d.field = field;
    for (d.count = ROWS; d.count <= ROWS + 1; d.count++) {
        SellRow s;
        if (!findSellRow(m, d, s) || (s.label != d.label && s.text != d.ours)) continue;
        Text t = {};
        if (s.text == d.ours && !(m.read(d.theirs, &t, sizeof t) && isAddress(t.functions) && t.users > 0 && t.users < 0x40000000)) return Given::nothing;
        if (undress(m, d) != Off::done) return Given::nothing;
        return s.text == d.ours ? Given::all : Given::label;
    }
    return Given::nothing;
}

// Puts ours on. False with nothing left changed, unless undress says stuck.
inline bool dress(const Memory& m, Disguise& d) {
    SellRow s;
    if (!findSellRow(m, d, s) || s.label != LABELS[SELL] || !isAddress(s.text) || s.text == d.ours) return false;
    d.theirs = s.text;
    if (writeRow(m, s, d.label, d.ours)) {
        SellRow now;
        if (findSellRow(m, d, now) && now.label == d.label && now.text == d.ours) return true;
    }
    undress(m, d);
    return false;
}
