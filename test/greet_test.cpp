// The sign at the entrance: which one, at each visit once, and what ends it.
#include <cstdio>
#include "greet.h"
#include "rooms.h"

static int good = 0, bad = 0;
static void check(bool ok, const char* what) {
    ok ? good++ : bad++;
    if (!ok) printf("FAIL %s\n", what);
}
// Runs G from T until TO, as the game's loop does. How many signs came up
static int run(Greeter& g, uint64_t& t, uint64_t to, const std::string* in, bool may = true, bool ready = true) {
    int shown = 0;
    for (; t < to; t += 33) {
        const int before = g.sign();
        g.step(t, in, may, ready);
        shown += !before && g.sign();
    }
    return shown;
}

int main() {
    for (const Showroom& r : readShowrooms(shippedRooms())) check(signOf(r.name) < LETTERED, "every showroom of ours has its sign");
    check(signOf("Karin") == 1 && signOf("\xC3\x9C" "bermacht") == 3 && signOf("Sunrise Premium Autos") == 9 && signOf("karin") == LETTERED && signOf("") == LETTERED, "which sign");
    const std::string karin = "Karin", coil = "Coil", mine = "\xE2\x84\x96 1";
    {
        Greeter g;
        uint64_t t = 100000;
        check(run(g, t, t + 1000, nullptr) == 0, "outside: none");
        check(run(g, t, t + 1000, &karin, true, false) == 0, "the script isn't there yet: it waits");
        check(run(g, t, t + 1000, &karin, false) == 0 && !g.greeted(karin), "a mission: none, and it isn't used up");
        g.step(t, &karin, true, true);
        check(g.sign() == 1 && g.name() == "Karin", "shown");
        run(g, t, t + 3000, nullptr);
        check(g.sign() == 1 && g.greeted(karin), "it stays though the player has left");
        run(g, t, t + 3000, &karin);
        check(g.sign() == 0, "over");
        check(run(g, t, t + 60000, &karin) == 0, "not again while he is there");
        check(run(g, t, t + 3000, nullptr) == 0 && run(g, t, t + 20000, &karin) == 0, "a step over the border is no new visit");
        run(g, t, t + 5200, nullptr);
        check(!g.greeted(karin) && run(g, t, t + 20000, &karin) == 1, "left and come back: once more");
        run(g, t, t + 5200, nullptr);
        check(run(g, t, t + 20000, &karin) == 1, "and each time");
    }
    {  // over the border and back all the time
        Greeter g;
        uint64_t t = 1000;
        int shown = 0;
        for (int i = 0; i < 30; i++) shown += run(g, t, t + 2000, &karin) + run(g, t, t + 2000, nullptr);
        check(shown == 1, "along the border: one sign only");
    }
    {  // two next to each other
        Greeter g;
        uint64_t t = 1000;
        check(run(g, t, t + 9000, &karin) == 1 && run(g, t, t + 9000, &coil) == 1 && g.name() == coil && run(g, t, t + 9000, &karin) == 1, "from one to the next and back");
    }
    {
        Greeter g;
        uint64_t t = 1000;
        g.step(t, &mine, true, true);
        check(g.sign() == LETTERED && g.name() == mine, "a showroom of the user's own: its name");
        run(g, t, t + 1000, &mine);
        g.step(t, &mine, false, true);
        check(g.sign() == 0 && !g.greeted(mine), "ended early: it doesn't count");
        g.step(t += 33, &mine, true, true);
        check(g.sign() == 0, "not at once again");
        run(g, t, t + 1100, &mine);
        check(g.sign() == LETTERED, "but soon");
        run(g, t, t + 2500, &mine);
        g.step(t, &mine, false, true);
        check(g.sign() == 0 && g.greeted(mine), "seen for long enough it counts, whatever ends it");
    }
    {
        Greeter g;
        uint64_t t = 1000;
        g.step(t, &karin, true, true);
        g.step(t += 33, &karin, true, true);
        g.step(t += 60000, &karin, true, true);
        check(g.sign() == 1 && !g.greeted(karin), "a pause does not use its time up");
        run(g, t, t + 2500, &coil);
        check(g.sign() == 1, "the neighbour waits");
        run(g, t, t + 3300, &coil);
        check(g.sign() == 0, "there is a gap between the two");
        run(g, t, t + 1000, &coil);
        check(g.sign() == 5, "then the neighbour's");
        run(g, t, t + 9000, &coil);
        g.step(t += 60000, nullptr, true, true);
        check(g.greeted(coil), "a pause is no time away");
    }
    const std::vector<Showroom> rooms = readShowrooms("Karin | 1 | 1 | 0 | 20\n" + mine + " | 2 | 2 | 0 | 20\nA \"b\" \\ | 3 | 3 | 0 | 20\n" + mine + " | 4 | 4 | 0 | 20\n");
    const std::vector<std::string> names = letteredNames(rooms);
    check(names.size() == 2 && numberOf("Karin", names) == 1 && numberOf(mine, names) == LETTERED && numberOf(names[1], names) == LETTERED + 1 && numberOf("new", names) == 0, "the names the script is told, and their numbers");
    const int ids[] = {4, 5};
    const std::string module = boxModule(ids, 2, "ru", names);
    check(module.find("ids = { 4, 5 } :: { number }, lang = \"ru\", signs = { \"" + mine + "\", \"A \\\"b\\\" \\\\\" } :: { string } }\n") != std::string::npos && boxModule(nullptr, 0, "en", {}).find("ids = { } :: { number }, lang = \"en\", signs = { } ::") != std::string::npos, "the script's module, whatever is in a name");
    Settings s;
    check(s.signs && readSettings("").signs && !readSettings("signs=0\r\n").signs, "on at first");
    s.signs = false;
    check(!readSettings(writeSettings(s)).signs && readSettings(writeSettings(s)).walls, "the setting is kept");
    printf("greet test: %s, %d of %d\n", bad ? "FAILED" : "ALL PASS", good, good + bad);
    return bad != 0;
}
