// Which cars are brought to the road, and the dark meanwhile.
#include <cstdio>
#include "podium.h"
#include "rooms.h"

static int good = 0, bad = 0;
static void check(bool ok, const char* what) {
    ok ? good++ : bad++;
    if (!ok) printf("FAIL %s\n", what);
}

int main() {
    Podiums p = readPodiums("# all | No\nall | Status Auto Imports\r\nall | Status Auto Imports\ncar | 10.5 | -20 | 3\ncar | x | 1 | 2\ncar | 1 | 2\nall |\nnonsense\n");
    check(p.rooms.size() == 1 && p.spots.size() == 1, "the good lines are read, once each");
    check(p.has("Status Auto Imports", {}) && !p.has("Vapid", {}), "a whole showroom");
    check(p.has("Vapid", {11.5f, -21, 3.4f}) && !p.has("Vapid", {14, -20, 3}) && !p.has("Vapid", {10.5f, -20, 8}), "a car on its place, not the one beside it nor on another floor");
    check(p.turnSpot({30, 30, 1}) && p.has("Vapid", {30, 30, 1}) && !p.turnSpot({30.5f, 30, 1}) && !p.has("Vapid", {30, 30, 1}), "marked, and marked again: taken off");
    check(p.turnRoom("\xC3\x9C" "bermacht") && p.whole("\xC3\x9C" "bermacht") && !p.turnRoom("Status Auto Imports"), "a showroom on and off");
    const Podiums again = readPodiums(writePodiums(p));
    check(again.rooms == p.rooms && again.spots.size() == p.spots.size() && again.has("Vapid", {10.5f, -20, 3}), "written and read again: the same");
    const std::string was = "# old\nall | Status Auto Imports\nall | Vapid\ncar | 1.0 | 2.0 | 3.0\n";
    const Podiums fresh = readPodiums(renewPodiums(was));
    check(!fresh.whole("Status Auto Imports") && fresh.whole("Vapid") && fresh.spot({1, 2, 3}), "the mod's own mark is taken off, the user's stay");
    Podiums hers = fresh;
    hers.turnRoom("Status Auto Imports");
    check(renewPodiums(writePodiums(hers)) == writePodiums(hers), "only once: marked again by the user it stays");
    std::string dos;
    for (const char ch : writePodiums(hers)) dos += ch == '\n' ? std::string("\r\n") : std::string(1, ch);
    check(renewPodiums(dos) == dos, "nor when an editor saved it with its own line ends");
    check(renewPodiums("# mine\nall | Vapid\n") == "# mine\nall | Vapid\n", "a list without it is left alone");
    Shelter s;
    s.walls = 8;
    check(!s.hall(), "walls and no roof: a yard");
    s.roof = true;
    check(s.hall(), "a hall");
    s.walls = 6;
    check(s.hall(), "a hall with its doors open");
    s.walls = 5;
    check(!s.hall(), "an awning by a building");
    p.turnSpot({0, 0, 0});
    p.turnSpot({3, 0, 0});
    check(!p.turnSpot({2.4f, 0, 0}) && p.spot({0, 0, 0}) && !p.spot({5.4f, 0, 0}), "of two near places the nearest one is taken off");

    const auto by = [](const std::vector<Showroom>& r, const std::string& name) {
        for (const Showroom& s : r)
            if (s.name == name) return s;
        return Showroom{};
    };
    const std::vector<Showroom> ours = readShowrooms(shippedRooms());
    check(ours.size() == 9 && by(ours, "Status Auto Imports").at.x == -550 && by(ours, "Karin").corners.size() == 22 && by(ours, "Tim Vapid").name.empty(), "nine showrooms come with the mod");
    check(renewRooms(shippedRooms()) == shippedRooms(), "the new list is left alone");
    const std::string mine = "Fontana Motorsports | -6325.1 | 280.1 | 6.9 | 53 | -6352.4 255.3, -6293.2 241.3, -6291.9 317.5";
    const std::string old = "# mine\r\nStatus Auto Imports | -583.5 | 1456.0 | 2.0 | 45\r\nMarlin Motors | -1600.0 | -1745.4 | 4.4 | 45\n" + mine +
                            "\nCoil | -170.2 | 2118.5 | 0 | 45\n# Эти три менее надёжны\nVCA Motorsports | -1237.9 | 601.9 | 0 | 45\nPfister Design | -440.1 | 1521.2 | 0 | 45\nTim Vapid | -198.1 | 2235.5 | 0 | 45\n\xE2\x84\x96 1 | -1580.0 | -2190.0 | 0 | 20\n";
    const std::string now = renewRooms(old);
    const std::vector<Showroom> r = readShowrooms(now);
    check(r.size() == 7 && by(r, "Status Auto Imports").at.x == -550 && by(r, "Coil").at.y == 2132, "the old places are put right");
    check(by(r, "VCA Motorsports").name.empty() && by(r, "Pfister Design").name.empty() && by(r, "Tim Vapid").name.empty(), "what was no dealership is gone");
    check(now.find("# mine") == 0 && now.find(mine + "\n") != std::string::npos && by(r, "Marlin Motors").at.x == -1600, "the user's own lines stay as they are");
    check(by(r, "Sunrise Premium Autos").corners.size() == 8 && by(r, "Gallivanter").corners.size() == 19 && by(r, "Karin").name.empty(), "the new ones are added, but not where the user has one already");
    check(renewRooms(now) == now, "only once");
    bool drawn = true;
    for (const Showroom& room : ours) drawn = drawn && room.corners.size() >= 8 && room.radius < 150;
    check(drawn, "every showroom has its border");
    check(by(ours, "Karin").at.x == -1566 && by(ours, "Karin").at.y == -2165 && by(ours, "Gallivanter").at.x == -1587 && by(ours, "Gallivanter").at.y == -2330, "two marks are in the middle of their buildings");
    const std::string circles = "Karin | -1579.0 | -2182.0 | 0 | 45\nCoil | -170.0 | 2132.0 | 0 | 45\n";
    const std::vector<Showroom> c2 = readShowrooms(renewRooms(circles));
    check(c2.size() == 2 && by(c2, "Karin").corners.size() == 22 && by(c2, "Coil").corners.size() == 8, "the circles of 2.2.0 get their borders, and what the user removed stays away");
    const std::string back = renewRooms(circles) + "Karin | -1579.0 | -2182.0 | 0 | 45\r\n";
    check(renewRooms(back) == back, "a circle the user puts back by hand afterwards stays");
    const std::string none = "# x\nMy place | 1.0 | 2.0 | 0 | 20";
    check(renewRooms(none).find(none + "\n") == 0 && renewRooms(renewRooms(none)) == renewRooms(none) && readShowrooms(renewRooms(none)).size() == 1, "a list with nothing of ours only gets the mark");
    std::string ends;
    for (const char ch : renewRooms(circles)) ends += ch == '\n' ? std::string("\r\n") : std::string(1, ch);
    check(renewRooms(ends) == ends, "nor is it changed again after an editor saved it with its own line ends");
    const std::string own = "# x\nKarin | -1579.0 | -2182.0 | 0.0 | 30 | -1590.0 -2190.0, -1570.0 -2190.0, -1570.0 -2170.0\nGallivanter | -1579.0 | -2320.0 | 0.0 | 60\nKarin 2 | -1579.0 | -2182.0 | 0.0 | 30 | -1590.0 -2190.0, -1570.0 -2190.0, -1570.0 -2170.0\n";
    const std::string put = renewRooms(own);
    const std::vector<Showroom> o = readShowrooms(put);
    check(o.size() == 3 && by(o, "Karin").at.x == -1566 && by(o, "Karin").corners.size() == 3 && by(o, "Karin").corners[0].x == -1590, "of a border the user drew only the mark moves");
    check(by(o, "Gallivanter").at.x == -1579 && by(o, "Gallivanter").radius == 60 && by(o, "Karin 2").at.x == -1579 && renewRooms(put) == put, "a circle the user changed and other names stay");

    Curtain c;
    check(c.step(5000) == 0 && !c.dark(5000), "no curtain");
    c.start(1000);
    check(c.step(1000) > 0 && c.step(1000) < 20 && !c.dark(1149), "it begins at once");
    int last = 0;
    bool up = true;
    for (uint64_t t = 1000; t <= 1000 + Curtain::OUT_MS; t += 10) {
        const int a = c.step(t);
        up = up && a >= last;
        last = a;
    }
    check(up && last == 255 && c.dark(1000 + Curtain::OUT_MS), "darker and darker, then black");
    check(c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS - 1) == 255, "it stays black");
    check(c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS) == 255, "the light begins from black");
    const int half = c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS + Curtain::IN_MS / 2);
    check(half > 90 && half < 165, "and goes");
    check(c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS + Curtain::IN_MS) == 0 && !c.on(), "over");
    c.start(1000);
    check(c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS + 300, true) == 255, "the car is not there yet: the dark waits");
    int before = c.step(1000 + Curtain::OUT_MS + Curtain::DARK_MS + 310), most = 0;
    check(before == 255, "it is there: the light begins, with no jump");
    for (uint64_t t = 1000 + Curtain::OUT_MS + Curtain::DARK_MS + 310; c.on(); t += 16) {
        const int a = c.step(t);
        most = std::max(most, before - a);
        before = a;
    }
    check(most < 10, "softly");
    c.start(1000);
    for (uint64_t t = 1000; t < 6000 && c.on(); t += 16) c.step(t, true);
    check(!c.on(), "a car that never comes: the dark ends all the same");
    c.start(1000);
    check(c.step(900000) == 0 && !c.on(), "a long pause in the middle: over, never left dark");
    printf("podium test: %s, %d of %d\n", bad ? "FAILED" : "ALL PASS", good, good + bad);
    return bad != 0;
}
