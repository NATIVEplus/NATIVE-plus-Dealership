// The counting of the blur's users, on made-up memory.
#include "game_blur.h"
#include <cstdio>

static int g_bad = 0, g_all = 0;
static void check(bool ok, const char* what) {
    g_all++;
    if (!ok) g_bad++, printf("FAIL %s\n", what);
}
int main() {
    long users = 3;  // the game's own cards
    float strength = 0;
    int texture = 0;
    void* object[2] = {nullptr, &texture};
    void* target = object;
    GameBlur b;
    b.users = &users;
    b.strength = &strength;
    b.target = &target;
    ULONGLONG t = 1000000;
    b.tick(t);
    check(users == 3, "not counted before anybody asks");
    check(!b.picture(t) && users == 3, "the first time there is no picture yet");
    b.tick(t);
    b.tick(t + 1);
    check(users == 4, "counted once");
    check(!b.picture(t + 16), "none while the game hasn't made it");
    strength = .1f;
    check(b.picture(t + 33) == &texture, "the game's picture");
    b.tick(t + 500);
    check(users == 4, "still counted while asked for");
    target = nullptr;
    check(!b.picture(t + 210), "the game has no picture now");
    target = reinterpret_cast<void*>(16);
    check(!b.picture(t + 220), "a wrong address: none, and no fault");
    target = object;
    b.tick(t - 5);
    check(users == 4, "asked for after the frame's time was read");
    b.tick(t + 719);
    check(users == 4, "remembered for 0.5 s");
    b.tick(t + 720);
    b.tick(t + 721);
    check(users == 3, "then given back, once");
    check(!b.picture(t + 800), "asked again: only when counted");
    b.tick(t + 800);
    b.release();
    b.release();
    check(users == 3, "an unload gives it back once");
    printf("%s %d of %d\n", g_bad ? "FAIL" : "PASS", g_all - g_bad, g_all);
    return g_bad ? 1 : 0;
}