#include <cstdio>
#include "aim.h"
#include "box.h"
#include "orbit.h"

static int g_ok, g_all;
static void check(bool ok, const char* what) {
    g_all++;
    if (ok) g_ok++;
    else printf("FAIL: %s\n", what);
}
static float away(const Point& a, const Point& b) { return std::hypot(std::hypot(a.x - b.x, a.y - b.y), a.z - b.z); }
// Whether the camera's own forward goes through the centre.
static bool looksAt(const Pose& p, const Point& c) {
    const float d = away(p.at, c), k = std::cos(p.pitch);
    const Point hit{p.at.x - std::sin(p.heading) * k * d, p.at.y + std::cos(p.heading) * k * d, p.at.z + std::sin(p.pitch) * d};
    return away(hit, c) < 0.01f;
}

int main() {
    const Point car{100, -200, 5};
    bool looks = true, keeps = true;
    for (int side = 0; side < 16; side++) {
        Orbit o;
        o.begin(car, {car.x + std::cos(side * 0.4f) * 4, car.y + std::sin(side * 0.4f) * 4, 6});
        for (int i = 0; i < 40; i++) {
            o.turn(0.1f, side % 2 ? 0.05f : -0.05f);
            o.step(0.033f, 99);
            const Pose p = o.pose(car);
            looks = looks && looksAt(p, car);
            keeps = keeps && std::fabs(away(p.at, car) - Orbit::AWAY) < 0.01f && p.at.z > car.z;
        }
    }
    check(looks, "always looks at the car");
    check(keeps, "keeps its distance and stays above the ground");

    Orbit o;
    o.begin(car, {car.x + 4, car.y, 6});
    check(std::fabs(o.pose(car).at.y - car.y) < 0.01f && o.pose(car).at.x > car.x, "begins on the player's side");
    for (int i = 0; i < 100; i++) o.turn(0, 5), o.step(0.05f, 99);
    check(std::fabs(-o.pose(car).pitch - Orbit::LOW) < 0.01f, "not under the floor");
    for (int i = 0; i < 100; i++) o.turn(0, -5), o.step(0.05f, 99);
    check(std::fabs(-o.pose(car).pitch - Orbit::HIGH) < 0.01f, "not over the top");
    o.step(0.016f, 3);
    check(away(o.pose(car).at, car) > 4, "no jump before a wall");
    for (int i = 0; i < 20; i++) o.step(0.016f, 3);
    check(std::fabs(away(o.pose(car).at, car) - 3) < 0.02f, "but there in a third of a second");
    for (int i = 0; i < 40; i++) o.step(0.016f, 0);
    check(std::fabs(away(o.pose(car).at, car) - Orbit::NEAR_) < 0.01f, "never inside the car");
    for (int i = 0; i < 20; i++) o.step(0.016f, 99);
    check(std::fabs(away(o.pose(car).at, car) - Orbit::NEAR_) < 0.01f, "stays a moment: a row of posts doesn't shake it");
    for (int i = 0; i < 10; i++) o.step(0.016f, 99);
    const float d = away(o.pose(car).at, car);
    check(d > Orbit::NEAR_ && d < 3, "back out slowly");
    o.turn(NAN, INFINITY);
    o.step(0.016f, 99);
    check(std::isfinite(o.pose(car).at.x + o.pose(car).at.z), "a broken stick value changes nothing");

    Orbit r;
    r.begin(car, {car.x, car.y - 4, 6});  // south of it, looking north
    const float before = r.pose(car).heading;
    r.turn(0.2f, 0);
    r.step(0.05f, 99);
    check(r.pose(car).heading < before && r.pose(car).at.x < car.x, "right on the stick looks right");

    const auto at = [](uint64_t id, float x, float y) {
        Car c;
        c.id = {id, 1};
        c.at = {x, y, 5};
        return c;
    };
    struct Cams : BoxGame {
        std::vector<Point> all;
        std::vector<bool> gone;
        int told = -1, notes = 0;
        int make(const Point& p) override { all.push_back(p); gone.push_back(false); return static_cast<int>(all.size()); }
        bool there(int id) override { return !gone[static_cast<size_t>(id) - 1]; }
        Point get(int id) override { return there(id) ? all[static_cast<size_t>(id) - 1] : Point{}; }
        void put(int id, const Point& p) override { all[static_cast<size_t>(id) - 1] = p; }
        void destroy(int id) override { gone[static_cast<size_t>(id) - 1] = true; }
        bool tell(const int*, int n) override { told = n; return true; }
        void note(const char*) override { notes++; }
    } cams;
    Box box(cams);
    check(box.keep(1000) && cams.told == 10 && cams.all.size() == 10 && !box.alive(1000), "the box is made and the script told");
    Message m;
    m.mode = 3, m.price = 2875000, m.bank = 0xFFFFFFFF, m.cash = 65536, m.order = 7, m.make = 0xFEDCBA98, m.name = 0x36848602, m.kind = 3, m.seats = 5, m.canCash = true, m.mass = 99999, m.speed = -4;
    box.send(m);
    const float first = cams.all[0].x;
    box.send(m);
    const auto whole = [&](int cam) { return static_cast<uint32_t>(cams.all[static_cast<size_t>(cam)].x) + (static_cast<uint32_t>(cams.all[static_cast<size_t>(cam)].y) << 16); };
    check(cams.all[0].x == first && cams.all[0].y == 3 && cams.all[1].z == 7, "a message is sent once");
    check(whole(1) == m.price && whole(2) == m.bank && whole(3) == m.cash && whole(4) == m.make && whole(5) == m.name && cams.all[2].z == 2, "big numbers arrive whole");
    check(cams.all[7].x == 65535 && cams.all[6].x == 0, "nothing goes over or under its half");
    bool small = true;
    for (int i = 0; i < Box::SENT; i++) small = small && cams.all[static_cast<size_t>(i)].x < 262144 && cams.all[static_cast<size_t>(i)].y < 65536 && cams.all[static_cast<size_t>(i)].z < 524288;
    check(small, "and none is big");
    cams.all[8] = {1, 1, BY_CASH};
    cams.all[9] = {0.5f, -7, Box::THEIRS};
    box.keep(1100);
    check(box.alive(1200) && box.event() == BY_CASH && box.event() == NONE && box.x() == 0.5f && box.y() == -1, "a press arrives once, and the stick");
    check(!box.turned() && !box.shown(), "nothing was turned yet");
    cams.all[9] = {10.5f, 989, Box::THEIRS};
    box.keep(1102);
    check(box.turned() && !box.turned() && !box.shown() && box.x() == 0.5f && box.y() == -1, "a page turned, told once; a counter that leaps is a script begun anew");
    cams.all[9] = {9, 1, Box::THEIRS};
    box.keep(1104);
    check(!box.turned() && box.shown() && box.x() == -1 && box.y() == 1, "a card after 99 others, and the stick at its ends");
    cams.all[8] = {2, 2, 76};
    box.keep(1110);
    cams.all[8] = {3, 3, BACK};
    box.keep(1120);
    check(box.answer(7) == PAID && box.answer(8) == NONE && box.answer(0) == NONE && box.event() == BACK, "an answer about one order, which no press pushes out");
    cams.all[8] = {4, 0, 0};
    box.keep(1300);
    check(box.event() == NONE && !box.alive(9000), "the script started anew: no press; silent: not alive");
    cams.all[0] = {5, 5, 5};  // a loaded save: the number is the game's camera now
    box.keep(9100);
    box.send(m);
    check(cams.all[0].x == 5 && !cams.gone[0], "a camera that isn't ours is left alone");
    check(box.keep(10200) && cams.all.size() == 20, "and a new box is made");
    box.close();
    check(cams.gone[19] && !cams.gone[0] && cams.told == 0, "closed: ours go");
    const auto kind = [&](uint64_t id, uint64_t model, float x, float y) {
        Car c = at(id, x, y);
        c.model = model;
        c.at.z = 0;
        return c;
    };
    const Point eye{0, 0, 1.6f}, north{0, 0.98f, -0.199f};
    const auto who = [&](const std::vector<Car>& v) {
        const Car* c = aimed(v, eye, north);
        return c ? c->id.a : 0;
    };
    check(who({kind(1, 1, 0.5f, 6), kind(2, 2, 8, 6), kind(3, 3, 0, -5)}) == 1, "the car the camera points at");
    check(who({kind(1, 1, 0, 6), kind(2, 2, 1.5f, 8)}) == 0 && who({kind(1, 1, 0, 6), kind(2, 1, 1.5f, 8)}) == 1, "another kind right beside it: can't tell; the same kind: no matter");
    check(who({kind(1, 1, 5, 6)}) == 0 && who({}) == 0, "none in the middle");

    // A wall 3 m east of the car: what each ray meets, and where the camera ends up
    const auto east = [&](Orbit& w, float wall) {
        Point ends[Orbit::RAYS];
        w.rays(car, ends);
        float free[Orbit::RAYS];
        for (int i = 0; i < Orbit::RAYS; i++) free[i] = ends[i].x > car.x + wall ? wall / (ends[i].x - car.x) : 1;
        return Orbit::roomFor(Orbit::wall(free));
    };
    // A round trunk or post, as wide as THICK, AT metres to the east
    const auto trunk = [&](Orbit& o1, float metres, float thick) {
        Point ends[Orbit::RAYS];
        o1.rays(car, ends);
        float free[Orbit::RAYS];
        for (int i = 0; i < Orbit::RAYS; i++) {
            const float x = ends[i].x - car.x, y = ends[i].y - car.y, t = std::clamp(x * metres / (x * x + y * y), 0.0f, 1.0f);
            free[i] = std::hypot(x * t - metres, y * t) < thick / 2 ? t : 1;
        }
        return Orbit::roomFor(Orbit::wall(free));
    };
    Orbit w;
    w.begin(car, {car.x + 4, car.y, 6});
    const Point north1{0, 1, 0};
    w.place(east(w, 3), north1);
    check(w.pose(car).at.x < car.x + 2.8f && w.pose(car).at.x > car.x + 2.3f, "before the wall as the view begins");
    bool before3 = true;
    for (int i = 0; i < 400; i++) {
        w.turn(0.03f, 0);
        w.step(0.016f, east(w, 3), &north1);
        before3 = before3 && w.pose(car).at.x < car.x + 3;
    }
    bool out = true;
    Orbit q;
    q.begin(car, {car.x + 4, car.y, 6});
    q.place(east(q, 1.9f), north1);
    for (int i = 0; i < 400; i++) {
        q.turn(0.03f, 0);
        q.step(0.016f, east(q, 1.9f), &north1);
        out = out && away(q.pose(car).at, car) > q.nearest({0, 1, 0}) - 0.01f;
    }
    bool passes = true;
    for (float metres : {2.6f, 3.5f, 4.5f, 5.5f})
        for (int i = 0; i < 100; i++) {
            Orbit p;
            const float a = (static_cast<float>(i) - 50) * 0.02f;
            p.begin(car, {car.x + 4 * std::cos(a), car.y + 4 * std::sin(a), 6});
            passes = passes && trunk(p, metres, 0.6f) == Orbit::AWAY;
        }
    check(passes, "passes behind a palm, wherever it stands");
    const float rail[Orbit::RAYS] = {0.6f, 0.6f, 0.6f, 1, 1, 0.6f, 0.6f}, post[Orbit::RAYS] = {0.6f, 1, 1, 0.6f, 0.6f, 1, 1}, edge[Orbit::RAYS] = {0.6f, 1, 0.65f, 0.6f, 0.6f, 1, 0.62f}, apart[Orbit::RAYS] = {0.4f, 0.96f, 1, 0.4f, 0.4f, 1, 1},
                corner[Orbit::RAYS] = {0.6f, 0.85f, 0.85f, 0.6f, 0.6f, 0.72f, 0.72f}, palmed[Orbit::RAYS] = {0.48f, 0.75f, 0.75f, 0.48f, 0.48f, 0.74f, 0.74f}, two[Orbit::RAYS] = {0.5f, 0.55f, 1, 0.5f, 0.5f, 1, 1};
    check(Orbit::wall(rail) == 1 && Orbit::wall(post) == 1 && Orbit::wall(apart) == 1 && Orbit::wall(edge) == 0.6f && Orbit::wall(corner) == 0.6f, "a rail, a post, two trunks apart: no wall; a wall's end: a wall");
    // A palm 0.6 m thick, 2.6 m away, before a wall at 4.5 m: seen past both its edges
    bool behindPalm = true;
    for (int i = 0; i < 200; i++) {
        Orbit p;
        const float a = (static_cast<float>(i) - 100) * 0.004f;
        p.begin(car, {car.x + 4 * std::cos(a), car.y + 4 * std::sin(a), 6});
        Point ends[Orbit::RAYS];
        p.rays(car, ends);
        float free[Orbit::RAYS];
        for (int k = 0; k < Orbit::RAYS; k++) {
            const float x = ends[k].x - car.x, y = ends[k].y - car.y, t = std::clamp(x * 2.6f / (x * x + y * y), 0.0f, 1.0f);
            free[k] = std::hypot(x * t - 2.6f, y * t) < 0.3f ? t : x > 4.5f ? 4.5f / x : 1;
        }
        const float is = Orbit::roomFor(Orbit::wall(free));
        behindPalm = behindPalm && is > 3.8f && is < 5.2f;
    }
    check(behindPalm, "turning past a palm before a wall: the camera stays at the wall");
    check(Orbit::wall(palmed) == 0.74f && Orbit::wall(two) == 1, "a palm before a wall: the wall counts; two trunks side by side: none");
    check(out, "a quick turn beside a wall never goes through the car");
    check(before3, "never behind it all the way round");
    check(east(w, 99) == Orbit::AWAY && Orbit::roomFor(NAN) == Orbit::AWAY, "nothing in the way: the full distance");
    Orbit z;
    z.begin(car, {car.x + 4, car.y, 6});
    check(std::fabs(z.nearest({0, 1, 0}) - 1.55f) < 0.01f && std::fabs(z.nearest({-1, 0, 0}) - 2.9f) < 0.01f && z.nearest({NAN, 0, 0}) == 2.9f, "nearer at the doors than at the nose");

    // Cars parked side by side, noses north, 2.7 m from one to the next
    const Point mine{0, 0, 0.5f}, beside{2.7f, 0, 0.5f}, nose{0, 1, 0}, sideways{1, 0, 0};
    check(standsBefore({5.8f, 0, 1.5f}, mine, beside, nose), "the neighbour is in the way from its side");
    check(!standsBefore({-5.8f, 0, 1.5f}, mine, beside, nose) && !standsBefore({0, -5.8f, 1.5f}, mine, beside, nose), "not from the other side, nor from behind");
    check(!standsBefore({3.0f, 0, 5.2f}, mine, beside, nose), "looked over from high up");
    check(standsBefore({2.7f, 1, 1.0f}, mine, beside, nose), "the camera inside it");
    check(standsBefore({1.0f, -6, 1.0f}, {1.0f, -1, 0.5f}, {3.0f, -3, 0.5f}, sideways) && !standsBefore({1.0f, -6, 1.0f}, {1.0f, -1, 0.5f}, {3.0f, -3, 0.5f}, nose), "how it is turned counts");
    check(standsBefore({5.8f, 0, 1.5f}, mine, beside, {0, 0, 0}) && standsBefore({5.8f, 0, 1.5f}, mine, beside, {NAN, NAN, 0}), "without a direction it still works");

    printf("PASS: %d of %d\n", g_ok, g_all);
    return g_ok == g_all ? 0 : 1;
}
