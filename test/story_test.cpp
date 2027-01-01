// story.h against made-up memory laid out as the game's: finding the programs, the types and the manager, and how a call ends.
#include <cstdio>
#include "../src/story.h"
static int fails, total;
static void check(bool ok, const char* what) { total++; if (!ok) { fails++; printf("FAIL %s\n", what); } }
template <typename T> static void put(uintptr_t at, T v) { memcpy(reinterpret_cast<void*>(at), &v, sizeof v); }
static uintptr_t room(size_t size) { return reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); }

static int g_calls;
static uint8_t g_during;
static void ends(void* t, story::Function* f, uint32_t n, const uint64_t* a, uint64_t* r, uint32_t) {
    g_calls++;
    uint8_t* state = static_cast<uint8_t*>(t) + 0x10;
    g_during = *state;
    if (r) *r = f->offset + a[n - 1];
    *state = 2;
}
static void stays(void*, story::Function*, uint32_t, const uint64_t*, uint64_t*, uint32_t) { g_calls++; }
static void faults(void*, story::Function*, uint32_t, const uint64_t*, uint64_t*, uint32_t) { g_calls++; RaiseException(0xC0000005, 0, 0, nullptr); }

int main() {
    using namespace story;
    const uintptr_t m = room(0x200000), thread = m, root = m + 0x1000, table = m + 0x2000;
    const uintptr_t shared = m + 0x3000, st = m + 0x4000, vehicles = m + 0x5000, items = m + 0x6000, storyTypes = m + 0x10000, carTypes = m + 0x80000;
    put(thread + 0x20, root);
    put(root + 0x10, 0x1234u);
    put(root + 0x144, 4u);
    put(root + 0x148, table);
    const struct { uint32_t name; uintptr_t at; } programs[] = {{SHARED, shared}, {STORY, st}, {VEHICLES, vehicles}, {ITEMS, items}};
    for (int i = 0; i < 4; i++) {
        put(table + i * 24, programs[i].at);
        put(table + i * 24 + 8, programs[i].name);
        put(programs[i].at + 0x10, programs[i].name);
    }
    check(!scriptAt(thread), "another version of the shared program is refused");
    put(shared + 0x24, 0x07AF8090u);
    put(shared + 0xF8, 0x009D2547u);
    Script s = scriptAt(thread);
    check(s && s.vehicles == vehicles && s.items == items && s.story == st, "the story's programs are found");
    check(!scriptAt(0) && !scriptAt(m + 0x900) && !current(), "no script: nothing found");
    put(root + 0x144, 3u);
    check(!scriptAt(thread), "a program missing: refused");
    put(root + 0x144, 4u);

    put(st + 0x30, storyTypes);
    put(vehicles + 0x30, carTypes);
    put(vehicles + 0x28, 0x4D2u);
    const uintptr_t services = storyTypes + 0x41A * 0x88, managers = carTypes + 0x4D1 * 0x88;
    check(typeOf(st, 0x41A) == 0, "a type past the end is refused");
    put(st + 0x28, 0x41Bu);
    check(typeOf(st, 0x41A) == services && typeOf(vehicles, 0x4D1) == managers, "the types are found");

    // The image: only its two pages with the heaps' pointers are real.
    const uintptr_t image = reinterpret_cast<uintptr_t>(VirtualAlloc(nullptr, 0xAC00000, MEM_RESERVE, PAGE_READWRITE));
    VirtualAlloc(reinterpret_cast<void*>(image + OLD_HEAP), 8, MEM_COMMIT, PAGE_READWRITE);
    VirtualAlloc(reinterpret_cast<void*>(image + YOUNG_HEAP), 8, MEM_COMMIT, PAGE_READWRITE);
    const uintptr_t old = room(0x100000), young = room(0x100000);
    put(image + OLD_HEAP, old + 0x500);
    put(image + YOUNG_HEAP, young + 0x20);
    const uintptr_t hers = young + 0x9000, his = young + 0xA000;
    put(hers, managers | 0x0100000000000000ull);  // the top byte holds flags
    put(hers + 0x124, 0xD058819Fu);
    put(his, static_cast<uint64_t>(managers));
    put(his + 0x124, 0x072B3FF4u);
    put(old + 0x41000, static_cast<uint64_t>(services));
    put(old + 0x41000 + 0x58, hers);
    put(old + 0x41000 + 0x60, his);
    check(manager(image, s, 0xD058819F) == 0, "services of another build are refused");
    put(services + 0x10, 0xE9B5D96A49B84556ull);
    check(manager(image, s, 0xD058819F) == hers && manager(image, s, 0x072B3FF4) == his, "each one's manager");
    check(manager(image, s, 1) == 0, "nobody's manager");
    put(young + 0x20000, static_cast<uint64_t>(services));
    put(young + 0x20000 + 0x58, hers);
    check(manager(image, s, 0xD058819F) == hers, "the same one named twice is one");
    const uintptr_t copyOf = young + 0xB000;
    put(copyOf, static_cast<uint64_t>(managers));
    put(copyOf + 0x124, 0xD058819Fu);
    put(young + 0x20000 + 0x58, copyOf);
    check(manager(image, s, 0xD058819F) == 0, "two different ones: not guessed");
    put(image + OLD_HEAP, uintptr_t{0});
    put(image + YOUNG_HEAP, uintptr_t{0});
    check(manager(image, s, 0xD058819F) == 0, "no heaps: nothing");
    check(!supported(image, BUILD) && !supported(0, BUILD), "unknown code at the entry is refused");
    bool asked = true;
    check(!grant(image, 0xD058819F, 1, 2, asked) && !asked, "no script: the grant is not asked for");
    check(!own(image, 0xD058819F).read, "no script: nothing read");

    const uint64_t args[] = {1, 2, 7};
    uint64_t result = 0;
    put(thread + 0x10, uint8_t{5});
    check(callAt(ends, thread, vehicles, 100, args, 3, &result, 1) && result == 107 && g_during == 1 && get<uint8_t>(thread + 0x10) == 5, "a call that ends: its result, and the thread as it was");
    check(!callAt(ends, thread, 0, 100, args, 3, &result, 1) && !g_broken, "no program: not called");
    check(!callAt(stays, thread, vehicles, 100, args, 3, &result, 1) && g_broken && get<uint8_t>(thread + 0x10) == 5, "a call that doesn't end is seen");
    const int calls = g_calls;
    check(!callAt(ends, thread, vehicles, 100, args, 3, &result, 1) && g_calls == calls, "nothing is called after that");
    g_broken = false;
    check(!callAt(faults, thread, vehicles, 100, args, 3, &result, 1) && g_broken && get<uint8_t>(thread + 0x10) == 5, "a call that faults is caught");
    printf("story test: %s, %d of %d\n", fails ? "FAILED" : "ALL PASS", total - fails, total);
    return fails != 0;
}
