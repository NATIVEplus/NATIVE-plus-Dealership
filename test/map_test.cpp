// map.h with a made-up map.
#include <cstdio>
#include <map>
#include "map.h"

struct Fake : MapGame {
    struct Mark {
        uint32_t style = 0, icon = 0, label = 0;
        float x = 0;
    };
    std::map<int, Mark> marks;
    std::map<uint32_t, std::string> texts;
    std::map<uint32_t, uint32_t> filters;
    int last = 0, added = 0;
    bool works = true, sees = true, takes = true;

    int add(const Point& at, uint32_t style) override {
        if (!works) return 0;
        added++;
        marks[++last].style = style;
        marks[last].x = at.x;
        return last;
    }
    void remove(int id) override { marks.erase(id); }
    void icon(int id, uint32_t s) override { marks[id].icon = s; }
    void name(int id, uint32_t l) override { marks[id].label = l; }
    bool filter(int id, uint32_t& c) override {
        const auto f = filters.find(marks[id].style);
        if (f == filters.end()) return false;
        c = f->second;
        return true;
    }
    bool there(int id, const Point& at) override { return sees && marks.count(id) && marks[id].x == at.x; }
    std::string text(uint32_t l) override { return texts.count(l) ? texts[l] : ""; }
    bool setText(uint32_t l, const std::string& t) override {
        if (!takes) return false;
        texts[l] = t;
        return true;
    }
    std::string module;
    uint32_t mark = 0;
    int writes = 0;
    bool publish(const std::string& m, uint32_t k) override {
        if (!takes) return false;
        module = m;
        mark = k;
        writes++;
        return true;
    }
    void clearText(uint32_t l) override { texts.erase(l); }
    std::string nameOf(const Showroom& r) override { return "Автосалон " + r.name; }
    void note(const std::string&) override {}
};

static int g_ok, g_bad;
static void check(bool ok, const char* what) {
    (ok ? g_ok : g_bad)++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
static const std::vector<Showroom> ROOMS = {{"A", {1, 0, 0}, 45}, {"B", {2, 0, 0}, 45}};
static uint64_t g_now = 1000;
static void run(MapMarks& m, int ms) {
    for (int i = 0; i < ms; i += 50, g_now += 50) m.step(true, ROOMS, g_now);
}
static bool all(const Fake& f, uint32_t style, uint32_t icon) {
    for (const auto& m : f.marks)
        if (m.second.style != style || m.second.icon != icon || !m.second.label) return false;
    return f.marks.size() == ROOMS.size();
}

int main() {
    check(joaat("BLIP_STYLE_SAFEHOUSE") == 0xFA79D23F && joaat("blip_style_train_station") == 0x3740AEB2 && CAR_ICON == 0x682549AA, "the codes are the game's");
    {
        Fake f;
        f.filters = {{MAP_STYLES[0], 7}, {MAP_STYLES[1], 9}, {MAP_STYLES[2], 9}};
        f.texts = {{7, "Магазины"}, {9, "Транспорт"}};
        MapMarks m(f);
        m.step(false, ROOMS, g_now);
        check(f.added == 0, "off: nothing is added");
        run(m, 2000);
        check(all(f, MAP_STYLES[1], CAR_ICON), "the style is the one under Transport, the car icon, both showrooms");
        bool named = true;
        for (const auto& k : f.marks) named = named && f.texts[k.second.label].rfind("Автосалон ", 0) == 0;
        check(named && f.marks.begin()->second.label != f.marks.rbegin()->second.label, "each has its own name");
        run(m, 20000);
        check(f.added == 3 + 2, "added once");
        const int first = f.marks.begin()->first;
        f.marks.clear();  // a save was loaded, and one of the numbers is the game's own marker now
        f.marks[first].x = 500;
        run(m, 6000);
        check(f.marks.count(first) == 1 && f.marks.size() == 3 && f.added == 3 + 2 + 2, "gone with a loaded save: put again, the game's own marker left alone");
        f.marks.erase(first);
        m.step(false, ROOMS, g_now);
        check(f.marks.empty() && f.texts.size() == 2, "off: markers gone, texts given back");
        run(m, 500);
        check(all(f, MAP_STYLES[1], CAR_ICON), "on again: there again");
    }
    {
        Fake f;  // the filter's name can't be read
        f.filters = {{MAP_STYLES[0], 9}, {MAP_STYLES[1], 9}, {MAP_STYLES[2], 9}};
        f.texts = {{CAR_ICON, "Car"}, {DEALER_ICONS[2], "Dealer"}};
        MapMarks m(f);
        run(m, 2000);
        check(all(f, MAP_STYLES[0], DEALER_ICONS[2]), "no filter name: the trains' filter, and a dealership's own icon when there is one");
    }
    {
        Fake f;  // nothing can be told
        f.sees = false;
        MapMarks m(f);
        run(m, 30000);
        check(all(f, MAP_STYLES[0], CAR_ICON) && f.added == 3 + 2, "nothing known: the car rentals' style, and no endless adding");
    }
    {
        Fake f;
        f.works = false;
        MapMarks m(f);
        run(m, 3000);
        check(m.count() == 0 && f.texts.empty(), "the game makes no markers: no harm");
        f.works = true;
        run(m, 7000);
        check(all(f, MAP_STYLES[0], CAR_ICON), "and when it does later, they come");
        f.marks.erase(f.marks.begin());
        run(m, 6000);
        check(all(f, MAP_STYLES[0], CAR_ICON), "one lost: only that one is put again");
        check(f.added == 3 + 2 + 1, "and no more than that");
        const int soon = f.marks.begin()->first;
        f.marks.clear();
        f.marks[soon].x = 500;
        m.clear();
        check(f.marks.size() == 1 && f.texts.empty(), "a save loaded and off at once: the game's own marker stays");
    }
    {
        Fake f;
        MapMarks m(f);
        run(m, 200);
        check(f.marks.size() == 3, "trying the styles");
        m.clear();
        check(f.marks.empty(), "off while trying: nothing left on the map");
        run(m, 1100);
        check(f.marks.size() == 2, "tried and put");
        const int early = f.marks.begin()->first;
        f.marks.clear();
        f.marks[early].x = 500;
        m.clear();
        check(f.marks.size() == 1, "a save loaded within half a second of putting them: the game's own marker stays");
    }
    {
        Fake f;
        MapLink k(f);
        const auto has = [&](const std::string& s) { return f.module.find(s) != std::string::npos; };
        k.step(false, ROOMS, "Автосалоны", 1000);
        check(f.writes == 1 && has("header = \"\"") && !has("|"), "script, off: told so, with no showrooms");
        k.step(true, ROOMS, "Автосалоны", 2100);
        const uint32_t first = f.mark;
        check(has("header = \"MD1|2|") && has("|Автосалоны\"") && has("\"2.0|0.0|0.0|Автосалон B\""), "on: how many, the section's name, each place and name");
        for (uint64_t t = 3200; t < 20000; t += 50) k.step(true, ROOMS, "Автосалоны", t);
        check(f.writes == 2, "nothing new: written once");
        k.step(true, ROOMS, "Dealerships", 21000);
        const uint32_t two = f.mark;
        check(two != first && has("|Dealerships\""), "another language: told anew");
        std::vector<Showroom> moved = ROOMS;
        moved[1].at.x = 3;
        k.step(true, moved, "Dealerships", 22100);
        check(f.mark != two, "a showroom moved in the file: told anew");
        k.step(true, {ROOMS[0]}, "Dealerships", 23200);
        check(has("MD1|1|") && !has("Автосалон B"), "fewer showrooms: nothing left of the longer list");
        k.step(true, {{"x\" } os.exit() --\\", {1, 0, 0}, 45}}, "D", 24300);
        check(has("Автосалон x\\\" } os.exit() --\\\\\","), "quotes in a name: still a text, no code");
        std::string longName;
        for (int i = 0; i < 300; i++) longName += "я";
        k.step(true, {{longName, {1, 0, 0}, 45}}, "x" + longName, 25400);
        check(f.module.size() < 500 && has("я\", rooms") && has("я\",\n"), "a long name: cut, never in half a letter");
        f.takes = false;
        const int before = f.writes;
        k.step(true, ROOMS, "Автосалоны", 27000);
        f.takes = true;
        k.step(true, ROOMS, "Автосалоны", 27500);
        check(f.writes == before, "the file can't be written: not tried again at once");
        k.step(true, ROOMS, "Автосалоны", 33000);
        check(f.writes == before + 1, "told later");
    }
    printf("%d of %d\n", g_ok, g_ok + g_bad);
    return g_bad ? 1 : 0;
}
