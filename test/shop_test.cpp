// shop.h and files.h with a made-up game.
#include <cstdio>
#include <functional>
#include "files.h"

struct Fake : Game {
    long long money[2] = {200000, 300000};  // cash, BuckMe
    bool payWorks = true, payLies = false, placeWorks = true, carThere = true, hall = false, givesBack = true, goesAfterPay = false;
    int partial = 0, moved = 0, handed = 0, records = 0, ordered = 0, orders = 0;
    long long amount = 0;
    Answer says = Answer::none;

    bool exists(Id) override { return carThere; }
    long long balance(Pay p) override { return money[static_cast<int>(p)]; }
    bool take(long long n) override {
        if (goesAfterPay) carThere = false;
        if (partial) { money[0] -= partial; return false; }
        if (payLies) { money[0] -= n; return false; }
        if (!payWorks || money[0] < n) return false;
        money[0] -= n;
        return true;
    }
    void order(int n, long long a) override { ordered = n; orders += n != 0; if (n) amount = a; }
    Answer answer(int n) override { return n == ordered ? says : Answer::none; }
    bool giveBack(Pay p, long long n) override { if (givesBack) money[static_cast<int>(p)] += n; return givesBack; }
    void note(const std::string&) override {}
    bool inside(Id) override { return hall; }
    bool certain = true;
    bool surely() override { return certain; }
    bool place(const Car&, Point& at, float&) override { at = {9, 9, 9}; return placeWorks; }
    void move(Id car, const Point& at, float) override { moved += car.a == 5 && at.x == 9; }
    void handOver(Id car) override { handed += car.a == 5; }
    void record(uint64_t, long long, Pay, const std::string&) override { records++; }
};

static int g_ok, g_bad;
static void check(bool ok, const char* what) {
    (ok ? g_ok : g_bad)++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
static Deal deal(Pay from = Pay::cash) {
    Deal d;
    d.car = {{5, 1}, 77, {2, 0, 0}, 0, false, false};
    d.price = 92000;
    d.room = {"Test", {0, 0, 0}, 45};
    d.from = from;
    return d;
}
static bool free(const Fake& f) { return f.money[0] == 200000 && f.money[1] == 300000 && !f.handed && !f.moved && !f.records; }  // nothing taken, the car not touched
static bool done(const Fake& f, int from) { return f.money[from] == (from ? 300000 : 200000) - 92000 && f.money[1 - from] == (from ? 200000 : 300000) && f.handed == 1 && f.records == 1; }

static void fileTests() {
    check(valueFrom(19150) == 76600 && valueFrom(3400) == 13600 && valueFrom(25000) == 100000 && valueFrom(28150) == 126000 && valueFrom(31250) == 250000 && valueFrom(0) == -1, "a car's value from the cost to register it");
    const Settings d = readSettings("");
    const Settings s = readSettings("\xEF\xBB\xBF# x\r\nenabled = 1\r\nwaink=0\r\nwalls=1\r\nstops=0\r\nbutton=X\r\n"), bad = readSettings("markup=25\nenabled=0\nwaink=\n");
    check(d.enabled && d.waink && d.walls && readSettings("walls=0").walls, "settings: on at first");
    check(s.enabled && !s.waink && !s.walls && bad.waink && !bad.enabled, "settings: read, old and wrong lines left out");
    const Settings back = readSettings(writeSettings(s));
    check(back.enabled && !back.waink && !back.walls, "settings: written and read back");

    const auto r = readShowrooms("# n\nA|1|2|3|50\nB|1|2|0\nbad|1|x|3\nC|1|2|3|9999\n|1|2|3\n");
    check(r.size() == 2 && r[0].radius == 50 && r[1].radius == 45 && r[1].at.z == 0, "showrooms: read, nonsense left out");
    const auto line = readShowrooms(showroomLine({"№ 1|x", {-583.5f, 1456, 2}, 20, {}}));
    check(line.size() == 1 && line[0].name == "№ 1 x" && line[0].at.x == -583.5f && line[0].radius == 20, "a showroom's line, written and read");

    const auto p = readPrices("cypher|23000\ncypher|5\nx|0\ny\nbison3800 | 13500 | Bison 3800\n");
    check(p.size() == 2 && p.at("cypher") == 23000 && p.at("bison3800") == 13500, "price list: read, the first line counts");
    const auto l = readLearned(learnedLine(0x321B763D05866BADull, 100, "a|b") + "\r\n" + learnedLine(0x321B763D05866BADull, 23000, "?") + "\r\nshort | 5\nZ21B763D05866BAD | 5\n");
    check(l.size() == 1 && l.at(0x321B763D05866BADull) == 23000, "prices learned: the newest counts");
    Learner learner;
    std::map<uint64_t, long long> known;
    const bool first = learner.heard(known, 1, 100), again = learner.heard(known, 1, 100), other = learner.heard(known, 1, 200);
    check(first && !again && !other && known[1] == 100, "a price learned at once; another one is doubted");
    learner.heard(known, 1, 100);
    check(!learner.heard(known, 1, 200) && known[1] == 100 && learner.heard(known, 1, 200) && known[1] == 200, "and taken when it comes twice in a row");
    check(modelKey("cypher") == 0x321B763D05866BADull && modelKey("Bison1800") == 0x090032E09079F6FEull && modelKey("schafter3") == 0x503D4B6178ED53FFull && modelKey("player_story000_00") == 0x6B13B6B43F959856ull, "model keys, a name over 16 letters too");
}

int main() {
    fileTests();
    for (int from : {0, 1}) {  // cash, then BuckMe
        const Pay pay = from ? Pay::bank : Pay::cash;
        Fake f;
        Shop s(f);
        const auto run = [&](Fake& g, Shop& shop) {  // as the loop does: the answer comes a moment later
            Say what = shop.buy(deal(pay), 1000);
            if (what == Say::nothing) {
                if (g.says == Answer::taken) g.money[1] -= g.amount;
                what = shop.step(1033);
            }
            return what;
        };
        f.says = Answer::taken;
        check(run(f, s) == Say::bought && done(f, from) && !f.moved && !s.waiting(), from ? "BuckMe: paid once, this very car, where it stands" : "cash: paid once, this very car, where it stands");
        check(s.step(9000) == Say::nothing && s.stop() == Say::nothing && done(f, from), "nothing more after that");
        {
            Fake g;
            g.hall = true, g.says = Answer::taken;
            Shop b(g);
            check(run(g, b) == Say::bought && done(g, from) && g.moved == 1, "out of a hall: the same car goes to the road");
        }
        {
            Fake g;
            g.hall = true, g.placeWorks = false;
            Shop b(g);
            check(run(g, b) == Say::noPlace && free(g) && !g.orders, "no room on the road: costs nothing");
        }
        {
            Fake g;
            g.hall = true, g.placeWorks = false, g.certain = false, g.says = Answer::taken;
            Shop b(g);
            check(run(g, b) == Say::bought && done(g, from) && !g.moved, "a hall by its roof only, and no room on the road: sold, and it stays");
        }
        {
            Fake g;
            g.money[from] = 91999;
            Shop b(g);
            check(run(g, b) == Say::noMoney && !g.handed && g.money[from] == 91999 && !g.orders, "a dollar short");
        }
        {
            Fake g;
            g.money[from] = -1;
            Shop b(g);
            check(run(g, b) == Say::noMoney && !g.handed && !g.orders, "the money can't be read: no sale");
        }
        {
            Fake g;
            g.carThere = false;
            Shop b(g);
            Deal d = deal(pay);
            const bool gone = b.buy(d, 1) == Say::stopped && free(g);
            g.carThere = true;
            d.price = -1;
            check(gone && b.buy(d, 1) == Say::stopped && free(g) && !g.orders, "the car is gone, or has no price: nothing happens");
        }
        {
            Fake g;
            g.payWorks = false, g.says = Answer::refused;
            Shop b(g);
            check(run(g, b) == Say::notPaid && free(g) && !b.waiting() && g.ordered == 0, "the money wasn't taken: nothing happens");
        }
    }
    {
        Fake f;
        f.payLies = true;
        Shop s(f);
        check(s.buy(deal(), 1) == Say::bought && done(f, 0), "taken though the game says no: the car is his");
    }
    {
        Fake f;
        f.partial = 500;
        Shop s(f);
        check(s.buy(deal(), 1) == Say::notPaid && free(f), "a part taken and refused: given back");
        f.givesBack = false;
        check(s.buy(deal(), 1) == Say::notGivenBack && f.money[0] == 199500, "and said so when that fails");
    }
    {
        Fake f;
        f.goesAfterPay = true;
        Shop s(f);
        check(s.buy(deal(), 1) == Say::givenBack && free(f), "the car vanishes as it is paid for: the money comes back");
    }
    {
        Fake f;
        Shop s(f);
        s.buy(deal(Pay::bank), 1000);
        check(s.waiting() && f.ordered == 1 && f.amount == 92000 && s.step(1000 + Shop::WAIT_MS - 1) == Say::nothing && s.buy(deal(), 1500) == Say::stopped && free(f), "no answer yet: waits, and sells nothing else");
        check(s.step(1000 + Shop::WAIT_MS) == Say::notPaid && f.ordered == 0 && free(f), "no answer at all: the order is withdrawn");
        s.buy(deal(Pay::bank), 9000);
        check(f.ordered == 2, "the next order has another number");
        f.money[1] -= 92000;
        check(s.step(9000 + Shop::WAIT_MS) == Say::bought && done(f, 1), "no answer, but the money is gone: the car is his");
    }
    {
        Fake f;
        Shop s(f);
        s.buy(deal(Pay::bank), 1000);
        check(s.stop() == Say::notPaid && free(f) && f.ordered == 0, "stopped before the money went: nothing happens");
        s.buy(deal(Pay::bank), 1000);
        f.money[1] -= 92000;
        check(s.stop() == Say::bought && done(f, 1), "stopped after it went: the car is his");
        Fake g;
        Shop b(g);
        b.buy(deal(Pay::bank), 1000);
        g.money[1] = 5;
        b.forget();
        check(!b.waiting() && b.step(99999) == Say::nothing && !g.handed && g.money[1] == 5, "another save: forgotten");
    }
    {
        const Showroom r{"Test", {0, 0, 0}, 45, {}}, high{"Test", {0, 0, 30}, 45, {}};
        const std::vector<Car> cars = {{{1, 1}, 1, {1, 0, 0}, 0, true, false}, {{2, 1}, 1, {1, 0, 0}, 2, false, false}, {{3, 1}, 1, {1, 0, 0}, 0, false, true},
                                       {{4, 1}, 1, {1, 0, 9}, 0, false, false}, {{5, 1}, 1, {3, 0, 0}, 0, false, false}, {{6, 1}, 1, {2, 0, 0}, 0, false, false}};
        const Car* c = pickCar(cars, r, {0, 0, 0});
        check(c && c->id.a == 6, "not one with people, moving, the player's, or on another floor; the nearest");
        check(!pickCar(cars, r, {20, 0, 0}) && !pickCar({{{6, 1}, 1, {46, 0, 0}, 0, false, false}}, r, {44, 0, 0}), "none within reach, and none outside the circle");
        check(roomAt({high}, {0, 0, 0}) == nullptr && roomAt({r}, {44, 0, 9}) && !roomAt({r}, {46, 0, 0}), "in a showroom or not");
    }
    {  // a border like an L
        Showroom drawn{"L", {10, 10, 5}, 45, {{0, 0, 5}, {100, 0, 5}, {100, 20, 5}, {20, 20, 5}, {20, 80, 5}, {0, 80, 5}}};
        drawn.radius = reachOf(drawn);
        check(within(drawn, {90, 10, 5}) && within(drawn, {10, 70, 5}) && !within(drawn, {50, 50, 5}) && !within(drawn, {130, 10, 5}), "inside the L, not in its hollow");
        check(within(drawn, {50, 21.5f, 5}) && !within(drawn, {50, 23, 5}) && within(drawn, {-1.5f, 40, 5}), "a step outside the line still counts, two and a half don't");
        check(!within(drawn, {90, 10, 25}), "another height");
        const auto back = readShowrooms("# n\n" + showroomLine(drawn) + "\nB|1|2|0\n");
        check(back.size() == 2 && back[0].corners.size() == 6 && back[0].corners[3].y == 20 && std::fabs(back[0].radius - drawn.radius) < 0.2f && back[1].corners.empty(), "written down and read again");
        check(within(back[0], {90, 10, 5}) && !within(back[0], {50, 50, 5}), "and the same border");
        const auto odd = readShowrooms("A|1|2|0|45|1 2, 3\nC|1|2|0|45|1 2, 3 4\nD|1|2|0|45|0 0, 500 0, 500 500");
        check(odd.size() == 3 && odd[0].corners.empty() && odd[0].radius == 45 && odd[1].corners.empty() && odd[2].corners.size() == 3 && odd[2].radius > 600, "a damaged border: the circle; a big one is read");
    }
    {  // odd sizes
        const auto r = readShowrooms("S|0|0|0|3|1 1, 2 1, 2 2\nT|0|0|0|1206|0 0, 1200 0, 1200 50\nU|0|0|0|600|1 2, x\nV|0|0|0|600\nW|0|0|0|3\n");
        check(r.size() == 3 && r[0].corners.size() == 3 && r[1].radius > 1200 && r[2].corners.empty() && r[2].radius == 300, "small, big and damaged ones in the file are still showrooms");
    }
    {  // BuckMe can't be read after the order, and the script says no
        Fake g;
        Shop b(g);
        Deal d;
        d.car.id = {1, 1};
        d.price = 5000;
        d.from = Pay::bank;
        b.buy(d, 1000);
        g.money[1] = 0;
        g.says = Answer::refused;
        Say s = Say::nothing;
        for (uint64_t now = 1000; now < 9000 && s == Say::nothing; now += 100) s = b.step(now);
        check(s == Say::unsure && !g.handed && !g.records, "all of it gone at once is no payment");
    }
    printf("%d of %d\n", g_ok, g_ok + g_bad);
    return g_bad ? 1 : 0;
}
