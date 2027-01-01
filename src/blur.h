// Lets the card's script draw the game's own live blur. The game's sprite command looks a picture up by a set and a name; this
// answers for one made-up set, BLUR_SET, with the blurred screen that the game's cards show. Every other set goes to the game as
// before. The game makes the blur only while somebody is counted as using it: that is given back 0.5 s after the script asked for
// it last, and on unload. In another build of the game, or with other code there, nothing is touched and there is no blur.
#pragma once
#include <cstring>
#include "game_blur.h"
#include "host.h"

namespace blur {
constexpr uint64_t BLUR_SET = 0x5B1D7C0DEA1B10C6ull;  // also in the script
constexpr uint32_t BUILD = 1794606036;                // 1.0.2.1

// Places in the game's image, and the code that must be there: it names the addresses used, so they can't be others.
struct Known {
    uint32_t at;
    uint8_t size;
    const char* bytes;
};
constexpr uint32_t LOOKUP = 0x3C2B660, TARGET = 0x7665D08, USERS = 0x76597D0, STRENGTH = 0x76597DC;
static const Known LOOKUP_CODE = {LOOKUP, 32, "\x56\x57\x48\x83\xEC\x28\x44\x8B\x0D\xB3\x78\xF1\x06\x89\xD6\x48\x89\xC8\x31\xD2\x4C\x8B\x05\x9D\x78\xF1\x06\x49\xF7\xF1\x45\x8B"};
static const Known CODE[] = {
    {0x22B54E0, 24, "\x48\x8B\x05\x21\x08\x3B\x05\x48\x85\xC0\x74\x09\x48\x8B\x40\x08\x48\x8B\x40\x28\xC3\x31\xC0\xC3"},  // gives the picture to a card
    {0x066B670, 8, "\xF0\xFF\x05\x59\xE1\xFE\x06\xC3"},  // one user more
    {0x10DA620, 8, "\xF0\xFF\x0D\xA9\xF1\x57\x06\xC3"},  // one less
    {0x17C168D, 8, "\xC5\xFA\x11\x3D\x47\x81\xE9\x05"},  // the strength is kept
};

using Lookup = void* (*)(uint64_t set, uint32_t name);
static GameBlur g_blur;
static Lookup g_lookup = nullptr;
static int g_hook = 0;

static void* lookup(uint64_t set, uint32_t name) {
    return set == BLUR_SET ? g_blur.picture(GetTickCount64()) : g_lookup(set, name);
}

static bool prepare() {
    if (getGameVersion() != BUILD) {
        log("blur: none: another build of the game");
        return false;
    }
    size_t size = 0;
    char* image = static_cast<char*>(getGameImage(&size));
    if (!image || size <= TARGET + 8) {
        log("blur: none: the game's image isn't known");
        return false;
    }
    for (const Known& k : CODE) {
        char there[32] = {};
        if (!memRead(image + k.at, there, k.size) || memcmp(there, k.bytes, k.size) != 0) {
            char s[80];
            snprintf(s, sizeof s, "blur: none: other code than expected at %X", k.at);
            log(s);
            return false;
        }
    }
    g_blur.users = reinterpret_cast<volatile long*>(image + USERS);
    g_blur.strength = reinterpret_cast<const volatile float*>(image + STRENGTH);
    g_blur.target = reinterpret_cast<void* const volatile*>(image + TARGET);
    g_hook = hookInstall(g_module, image + LOOKUP, reinterpret_cast<void*>(&lookup), reinterpret_cast<void**>(&g_lookup), LOOKUP_CODE.bytes, LOOKUP_CODE.size);
    if (!g_hook) log("blur: none: the game's picture lookup couldn't be joined");
    return g_hook != 0;
}

// Every loop. WANTED: a card may come soon.
static void step(bool wanted) {
    static bool tried = false;
    if (wanted && !tried) {
        tried = true;
        if (prepare()) log("blur: ready");
    }
    if (g_hook) g_blur.tick(GetTickCount64());
}
static void leave() {
    if (g_hook) hookRemove(g_hook);
    g_hook = 0;
    if (g_blur.users) g_blur.release();
}
}  // namespace blur
