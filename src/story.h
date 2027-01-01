// The story script's own functions, called on its own thread. Only for the Xbox Series build 1.0.2.1 (PE 1794606036).
// The places and numbers are facts published by others: Kerosene (native_wardrobe.cpp, in use since 0.10; pull request 419,
// tried in the game by its author with Lucia) and the scripthook-vi project. The code is ours.
// Everything read here is read through ReadProcessMemory: a wrong address gives zeros, not a crash. The script's garbage collector
// moves its objects: an address is good only until the next call or WAIT.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <intrin.h>
#include <vector>

namespace story {
static constexpr uint32_t BUILD = 1794606036;
static constexpr uint32_t SHARED = 0x08D17348, STORY = 0xC3607FD5, VEHICLES = 0x0E8E47D1, ITEMS = 0x48391B87;
static constexpr uintptr_t SCRIPT_CALL = 0x3DE1F10, OLD_HEAP = 0xABCE1E8, YOUNG_HEAP = 0xABCE178;
static constexpr uint64_t TYPE_BITS = 0x00FFFFFFFFFFFFFFull;
static constexpr size_t MOST_HEAP = 64u << 20;

static inline bool copy(uintptr_t from, void* to, size_t size) {
    SIZE_T done = 0;
    return from && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(from), to, size, &done) && done == size;
}
template <typename T>
static T get(uintptr_t from) {
    T value{};
    return copy(from, &value, sizeof value) ? value : T{};
}

// Program NAME: ROOT itself, or one of those it imports. 0: not there.
static inline uintptr_t program(uintptr_t root, uint32_t name) {
    if (!root) return 0;
    if (get<uint32_t>(root + 0x10) == name) return root;
    const uint32_t count = get<uint32_t>(root + 0x144);
    const uintptr_t table = get<uintptr_t>(root + 0x148);
    if (!table || count > 512) return 0;
    for (uint32_t i = 0; i < count; i++) {
        const uintptr_t row = table + i * 24ull, it = get<uintptr_t>(row);
        if (get<uint32_t>(row + 8) == name && get<uint32_t>(it + 0x10) == name) return it;
    }
    return 0;
}
// Record of type INDEX of a program, 0 when there are not so many.
static inline uintptr_t typeOf(uintptr_t prog, uint32_t index) {
    const uintptr_t table = prog ? get<uintptr_t>(prog + 0x30) : 0;
    return table && index < get<uint32_t>(prog + 0x28) ? table + index * 0x88ull : 0;
}
static inline bool isA(uintptr_t object, uintptr_t type) { return object && type && (get<uint64_t>(object) & TYPE_BITS) == type; }

struct Script {
    uintptr_t thread = 0, root = 0, shared = 0, story = 0, vehicles = 0, items = 0;
    explicit operator bool() const { return thread != 0; }
};
// The programs of the script thread at THREAD, all zero when it is not the story's or not this build's.
static inline Script scriptAt(uintptr_t thread) {
    Script s;
    s.root = thread ? get<uintptr_t>(thread + 0x20) : 0;
    s.shared = program(s.root, SHARED);
    if (!s.shared || get<uint32_t>(s.shared + 0x24) != 0x07AF8090 || get<uint32_t>(s.shared + 0xF8) != 0x009D2547) return {};
    s.story = program(s.root, STORY);
    s.vehicles = program(s.root, VEHICLES);
    s.items = program(s.root, ITEMS);
    if (!s.story || !s.vehicles || !s.items) return {};
    s.thread = thread;
    return s;
}
// The story's script, from the thread-local blocks of the thread this runs on.
static inline Script current() {
    const uintptr_t slots = __readgsqword(0x58);
    for (uintptr_t i = 0; slots && i < 128; i++) {
        const uintptr_t block = get<uintptr_t>(slots + i * 8);
        const Script s = block ? scriptAt(get<uintptr_t>(block + 0x1478)) : Script{};
        if (s) return s;
    }
    return {};
}

// Every object of TYPE in the script's two heaps. False: not all of it could be read.
static inline bool objects(uintptr_t image, uintptr_t type, std::vector<uintptr_t>& out) {
    out.clear();
    if (!type) return false;
    uintptr_t heaps[2] = {get<uintptr_t>(image + OLD_HEAP), get<uintptr_t>(image + YOUNG_HEAP)};
    MEMORY_BASIC_INFORMATION r{};
    for (uintptr_t& h : heaps) h = h && VirtualQuery(reinterpret_cast<const void*>(h), &r, sizeof r) ? reinterpret_cast<uintptr_t>(r.AllocationBase) : 0;
    if (heaps[0] == heaps[1]) heaps[1] = 0;
    if (!heaps[0] && !heaps[1]) return false;
    std::vector<uint64_t> words(1u << 15);
    size_t total = 0;
    for (const uintptr_t heap : heaps) {
        for (uintptr_t at = heap; at && VirtualQuery(reinterpret_cast<const void*>(at), &r, sizeof r) && reinterpret_cast<uintptr_t>(r.AllocationBase) == heap;) {
            const uintptr_t end = reinterpret_cast<uintptr_t>(r.BaseAddress) + r.RegionSize;
            if (r.State == MEM_COMMIT && r.Protect == PAGE_READWRITE)
                for (uintptr_t p = at; p < end;) {
                    const size_t part = (std::min)(static_cast<size_t>(end - p), words.size() * 8);
                    if ((total += part) > MOST_HEAP || !copy(p, words.data(), part)) return false;
                    for (size_t i = 0; i < part / 8; i++)
                        if ((words[i] & TYPE_BITS) == type) out.push_back(p + i * 8);
                    p += part;
                }
            at = end;
        }
    }
    return true;
}

// The vehicle manager of the character WHO, found through the story's services. 0: none, or it can't be told which.
static inline uintptr_t manager(uintptr_t image, const Script& s, uint32_t who) {
    const uintptr_t services = typeOf(s.story, 0x41A), managers = typeOf(s.vehicles, 0x4D1);
    if (!managers || get<uint64_t>(services + 0x10) != 0xE9B5D96A49B84556ull) return 0;
    std::vector<uintptr_t> all;
    if (!objects(image, services, all)) return 0;
    uintptr_t found = 0;
    for (const uintptr_t one : all) {
        uint64_t fields[64] = {};
        if (!copy(one, fields, sizeof fields)) continue;
        for (size_t i = 1; i < 64; i++) {
            const uintptr_t it = static_cast<uintptr_t>(fields[i]);
            if (it < 0x10000 || (it >> 47) || !isA(it, managers) || get<uint32_t>(it + 0x124) != who) continue;
            if (found && found != it) return 0;
            found = it;
        }
    }
    return found;
}

static inline bool supported(uintptr_t image, uint32_t build) {
    static constexpr uint8_t START[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x08, 0x48, 0x89, 0xCE};
    uint8_t there[sizeof START] = {};
    return image && build == BUILD && copy(image + SCRIPT_CALL, there, sizeof there) && memcmp(there, START, sizeof there) == 0;
}

struct Function { uint32_t offset, zero; uintptr_t prog; };
using Entry = void (*)(void* thread, Function*, uint32_t count, const uint64_t* args, uint64_t* results, uint32_t resultCount);
// Once a call went wrong nothing more is called until the game is started again.
static bool g_broken;
static inline bool callAt(Entry entry, uintptr_t thread, uintptr_t prog, uint32_t offset, const uint64_t* args, uint32_t count, uint64_t* results, uint32_t resultCount) {
    if (g_broken || !entry || !thread || !prog) return false;
    volatile uint8_t* const state = reinterpret_cast<volatile uint8_t*>(thread + 0x10);  // 1: running, 2: came to its end
    Function f{offset, 0, prog};
    g_broken = true;  // until it is known to have come back
    __try {
        const uint8_t was = *state;
        *state = 1;
        __try {
            entry(reinterpret_cast<void*>(thread), &f, count, args, results, resultCount);
            g_broken = *state != 2;
        } __finally {
            *state = was;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_broken = true;
    }
    return !g_broken;
}
static inline bool call(uintptr_t image, const Script& s, uintptr_t prog, uint32_t offset, std::initializer_list<uint64_t> args, uint64_t* results = nullptr, uint32_t resultCount = 0) {
    return callAt(reinterpret_cast<Entry>(image + SCRIPT_CALL), s.thread, prog, offset, args.begin(), static_cast<uint32_t>(args.size()), results, resultCount);
}

// What the game has written down about the character's own car. The numbers are those the game puts on the car itself.
struct Own {
    bool read = false;
    uint32_t tracked = 0, equipped = 0;  // 0: none
    uint64_t item[2] = {};
};
static inline Own own(uintptr_t image, uint32_t who) {
    Own o;
    uint64_t r[2] = {}, garage = 0;
    // Found again before each call: the one before may have moved everything.
    const auto open = [&](Script& s) {
        s = current();
        const uintptr_t m = s ? manager(image, s, who) : 0;
        garage = r[0] = 0;
        return m && call(image, s, s.vehicles, 0x4C5B7, {m, who, reinterpret_cast<uint64_t>(&garage), 0}, r, 1) && static_cast<uint32_t>(r[0]) && garage;
    };
    Script s = current();
    const uintptr_t m = s ? manager(image, s, who) : 0;
    if (!m || !call(image, s, s.vehicles, 0x2373F9, {m, who}, r, 1)) return o;
    if (static_cast<uint32_t>(r[0]) != 0xFFFFFFFFu) o.tracked = static_cast<uint32_t>(r[0]);
    if (!open(s) || !call(image, s, s.shared, 0x6E0BD, {garage}, o.item, 2)) return o;
    if (o.item[0] || o.item[1]) {
        uint64_t entry = 0, car = 0;
        if (!open(s) || !call(image, s, s.shared, 0x6F19F, {garage, o.item[0], o.item[1], reinterpret_cast<uint64_t>(&entry)}, r, 1)) return o;
        if (static_cast<uint32_t>(r[0]) && entry) {
            if (!call(image, s, s.shared, 0x2756B9, {entry}, &car, 1)) return o;
            if (isA(static_cast<uintptr_t>(car), typeOf(s.items, 0x972)) && get<uint32_t>(car + 0x10) == who && (get<uint32_t>(car + 0x24) & 0x800))
                o.equipped = get<uint32_t>(car + 0x14);
        }
    }
    o.read = true;
    return o;
}
// Asks the game to make the car CAR (its two cells) the character's own. True: asked, not yet done.
static inline bool grant(uintptr_t image, uint32_t who, uint64_t a, uint64_t b, bool& asked) {
    asked = false;
    const Script s = current();
    const uintptr_t m = s ? manager(image, s, who) : 0;
    if (!m || g_broken) return false;
    asked = true;
    return call(image, s, s.vehicles, 0x3B079C, {m, a, b, 0, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0x8DDD3E99});
}
}  // namespace story

