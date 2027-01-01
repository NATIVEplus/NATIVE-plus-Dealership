// The order of registering a bought car, with a made-up game.
#include <cstdio>
#include <vector>
#include "papers.h"

static int good = 0, bad = 0;
static void check(bool ok, const char* what) {
    ok ? good++ : bad++;
    if (!ok) printf("FAIL %s\n", what);
}
using Said = std::vector<Paper>;
struct Fake : PapersGame {
    Seat now = Seat::ready;
    Reading r{true, 3, 3};
    Id car{55, 1};
    uint32_t num = 7;
    int held = 0, grants = 0, reads = 0, seats = 0;
    bool canHold = true, hold = false, asks = true, her = true, save = false, wrong = false, closed = false, registered = false;
    bool works = true, onlyGarage = false, onlyStory = false, breaks = false;
    Kept kept;
    Said said;
    Seat seat(Id& c) override {
        seats++;
        c = car;
        return closed ? Seat::none : now;
    }
    bool herself() override { return her; }
    bool loaded() override { return save; }
    bool holdSaves() override {
        held++;
        return canHold && (hold = true);
    }
    void freeSaves() override { hold = false; }
    uint32_t number(Id) override { return num; }
    Reading own() override {
        reads++;
        return r;
    }
    bool grant(Id, bool& asked) override {
        check(hold && kept.phase == Phase::asked && kept.number == num && kept.equipped == r.equipped, "the saves wait and all is written down before the game is asked");
        asked = asks;
        if (!asks) return false;
        grants++;
        if (works || onlyGarage) r.equipped = num;
        if (works || onlyStory) r.tracked = num;
        wrong = breaks;
        return !breaks;
    }
    bool broken() override { return wrong; }
    void close(Id, bool ok) override { closed = true, registered = ok; }
    void keep(const Kept& k) override { kept = k; }
    void say(Paper p) override { said.push_back(p); }
    void note(const std::string&) override {}
    bool clean() const { return !hold && kept.phase == Phase::idle; }
};
static uint64_t g_t = 1000;
static void run(Papers& p, int ms, bool on = true) {
    for (int i = 0; i < ms; i += 50) p.step(on, g_t += 50);
}

int main() {
    {
        Fake f; Papers p(f);
        f.now = Seat::none;
        run(p, 5000);
        check(!f.reads && !f.held && f.said.empty(), "not in a bought car: nothing is asked");
        f.now = Seat::wait;
        run(p, 60000);
        check(!f.reads && !f.held && f.said.empty(), "not now: it waits, without a word");
        f.seats = 0, f.now = Seat::later;
        run(p, 60000);
        check(f.seats <= 7 && !f.reads, "a mission: asked about only now and then");
        f.now = Seat::ready;
        run(p, 15000, false);
        check(!f.reads, "the mod is off: nothing");
        run(p, 5000);
        check(f.grants == 1 && f.hold && f.said.empty(), "at the wheel: asked, and the saves wait a while though the game said yes at once");
        run(p, 8000);
        check(f.grants == 1 && f.registered && f.clean() && f.said == Said{Paper::done}, "registered, once, and the game saves again");
        f.closed = false;
        run(p, 3000);
        check(f.grants == 1 && f.closed && f.registered && f.clean() && f.said.size() == 1, "hers already: not asked again");
        f.closed = false, f.car = {56, 1}, f.num = 8;
        run(p, 15000);
        check(f.grants == 2 && f.closed && f.clean() && f.r.equipped == 8, "a second car: registered too");
    }
    {
        Fake f; Papers p(f);
        f.her = false, f.now = Seat::wait;
        run(p, 20000);
        check(!f.closed && !f.grants && f.clean() && f.said.empty(), "neither of the two: nothing done, nothing said");
        f.her = true, f.now = Seat::ready;
        run(p, 25000);
        check(f.registered, "and then it is registered");
    }
    {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 25000);
        check(f.grants == 1 && f.hold && !f.closed && f.said == Said{Paper::wait}, "the story still follows the old car: only waited for, the saves wait too, said once");
        f.r.tracked = f.num;
        run(p, 15000);
        check(f.grants == 1 && f.registered && f.clean() && f.said == Said{Paper::wait, Paper::done}, "it came round by itself: registered");
    }
    for (const bool unread : {true, false}) {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 20000);
        const Reading was = f.r;
        f.r = unread ? Reading{false, 0, 0} : Reading{true, f.num, 99};
        run(p, 2500);
        check(f.hold && !f.closed && f.said == Said{Paper::wait}, "an odd reading or two while it is waited for: goes on");
        f.r = was;
        run(p, 5000);
        f.r.tracked = f.num;
        run(p, 15000);
        check(f.registered && f.clean() && f.said == Said{Paper::wait, Paper::done}, "and registered in the end");
    }
    for (const uint32_t follows : {3u, 0u, 99u}) {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 2000);
        f.r.tracked = follows;
        run(p, 60000);
        check(f.grants == 1 && f.closed && f.registered && f.clean() && f.said == Said{Paper::wait, Paper::done}, "in her garage, the story never follows it: registered, no failure, the game saves again");
    }
    {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 33000);
        f.r = {true, 3, 7};
        run(p, 20000);
        check(!f.registered && f.hold && f.said == Said{Paper::wait, Paper::half}, "out of her garage again at the last look: not registered");
        f.r = {true, 7, 3};
        run(p, 25000);
        check(f.registered && f.clean() && f.said.back() == Paper::done, "in it after all: registered, the game saves again");
    }
    {
        Fake f; Papers p(f);
        f.works = false, f.onlyStory = true;
        run(p, 20000);
        check(f.grants == 1 && f.closed && !f.registered && f.hold && f.kept.phase == Phase::half && f.said == Said{Paper::half}, "not in her garage, only followed: the saves wait, said once");
        f.save = true;
        run(p, 30000);
        check(f.hold, "the character changed, but the half is still there: the saves still wait");
        f.save = false;
        run(p, 150000);
        check(f.said.size() == 2, "said again after three minutes");
        f.her = false, f.r = {true, 3, 3};
        run(p, 30000);
        check(f.hold, "the other character: nothing is read, they wait");
        f.her = true;
        run(p, 11000);
        check(f.clean(), "a save was loaded, even with the same character: the game saves again");
        f.closed = false, f.works = true;
        run(p, 15000);
        check(f.registered, "and the next car can be registered");
    }
    {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 2500);
        f.her = false;
        run(p, 30000);
        check(f.hold && !f.closed, "half done, then the other character: the saves wait");
        run(p, 40000);
        check(f.hold && f.kept.phase == Phase::asked && f.said == Said{Paper::away}, "for long: she is asked for, and the saves wait");
        run(p, 180000);
        check(f.hold && f.said.size() == 2, "and once more after three minutes");
        f.her = true, f.r.tracked = 7;
        run(p, 25000);
        check(f.clean() && f.registered && f.said.back() == Paper::done, "the other half came after all: registered");
    }
    {
        Fake f; Papers p(f);
        f.works = false, f.onlyGarage = true;
        run(p, 2500);
        f.r.read = false;
        run(p, 20000);
        check(f.hold && !f.closed && f.said == Said{Paper::wait}, "in her garage, then the list can't be read for a while: no failure yet");
        run(p, 15000);
        check(f.hold && f.said == Said{Paper::wait, Paper::half}, "half done, then the list can't be read: the saves wait");
    }
    {
        Fake f; Papers p(f);
        f.works = false;
        run(p, 9000);
        check(f.hold && !f.closed, "no answer yet: it waits, and so do the saves");
        run(p, 24000);
        check(f.grants == 1 && f.closed && !f.registered && f.clean() && f.said == Said{Paper::wait, Paper::failed}, "never confirmed, all as before: said, not asked twice, the game saves again");
    }
    {
        Fake f; Papers p(f);
        f.works = false;
        run(p, 2000);
        f.r = {true, 0, 3};
        run(p, 20000);
        check(f.hold && f.said == Said{Paper::wait, Paper::half}, "not as before: the saves wait");
    }
    {
        Fake f; Papers p(f);
        run(p, 5000);
        f.r.equipped = 3;
        run(p, 9000);
        check(f.hold && f.said == Said{Paper::half}, "confirmed, and out of her garage at the last look: the saves wait");
    }
    {
        Fake f; Papers p(f);
        run(p, 5000);
        f.r = {true, 9, 9};
        run(p, 9000);
        check(f.clean() && f.said == Said{Paper::done}, "confirmed, then she took another car of hers");
    }
    {
        Fake f; Papers p(f);
        f.breaks = true;
        run(p, 3000);
        const int reads = f.reads;
        f.save = true, f.closed = false, f.r = {true, 3, 3};
        run(p, 60000);
        check(f.hold && f.kept.phase == Phase::broken && f.reads == reads && f.grants == 1 && f.said == Said{Paper::broken}, "a call went wrong: nothing more is asked, no save, not even after a loaded one");
    }
    {
        Fake f; Papers p(f);
        f.r.read = false;
        run(p, 3000);
        check(!f.closed && !f.grants && f.clean(), "the list can't be read: tried again, the saves free meanwhile");
        f.r.read = true;
        run(p, 20000);
        check(f.registered, "and then it works");
    }
    {
        Fake f; Papers p(f);
        f.num = 0;
        run(p, 60000);
        check(f.closed && !f.grants && f.clean() && f.said == Said{Paper::failed}, "a car without a number: given up after ten tries");
    }
    {
        Fake f; Papers p(f);
        f.canHold = false;
        run(p, 60000);
        check(!f.reads && !f.grants && f.closed && f.said == Said{Paper::failed}, "the saves can't be held: never asked");
    }
    {
        Fake f; Papers p(f);
        f.asks = false;
        run(p, 60000);
        check(f.closed && f.clean() && f.said == Said{Paper::failed}, "no manager: given up, nothing held");
    }
    {
        Fake f; Papers p(f);
        run(p, 3000);
        f.her = false, f.now = Seat::none;
        run(p, 5000);
        f.her = true, f.save = true, f.r = {true, 4, 4};
        run(p, 15000);
        check(f.clean() && f.said.empty(), "a save is loaded in the middle: let go without a word");
    }
    {
        Fake f; Papers p(f);
        run(p, 5000);
        f.her = false;
        run(p, 90000);
        check(f.hold && f.said == Said{Paper::away}, "confirmed, then the other character for long: not called failed");
        f.her = true;
        run(p, 3000);
        check(f.clean() && f.registered && f.said.back() == Paper::done, "back with her: registered");
    }
    const Kept was{Phase::asked, {55, 1}, 7, 3, 3};
    {
        Fake f; Papers p(f);
        p.recall(was);
        check(p.holding(), "a reload in the middle: still holding");
        f.now = Seat::none, f.kept = was, f.r = {true, 7, 7};
        run(p, 15000);
        check(!f.grants && f.registered && f.clean() && f.said == Said{Paper::done}, "the answer came during the reload, and she needn't sit in the car");
    }
    {
        Fake f; Papers p(f);
        p.recall(was);
        f.car = {56, 1}, f.num = 8;
        run(p, 5000);
        check(!f.grants && f.hold, "in a second car after the reload: the first one is settled first");
        run(p, 27000);
        check(f.closed && f.said == Said{Paper::wait, Paper::failed}, "it did not come: not asked twice");
        f.closed = false;
        run(p, 15000);
        check(f.grants == 1 && f.registered && f.r.equipped == 8, "then the second one");
    }
    {
        Fake f; Papers p(f);
        p.recall({Phase::half, {55, 1}, 7, 3, 3});
        f.now = Seat::none, f.r = {true, 3, 7};
        run(p, 30000);
        check(f.hold && !f.grants, "half done before the reload: still held");
        f.r = {true, 3, 3};
        run(p, 11000);
        check(f.clean(), "until it is gone");
    }
    {
        Fake f; Papers p(f);
        p.recall({Phase::half, {55, 1}, 7, 3, 3});
        f.now = Seat::none, f.r = {true, 7, 3};
        run(p, 25000);
        check(f.registered && f.clean() && f.said == Said{Paper::done}, "called half done before the reload, but in her garage: registered, without the failure said again");
    }
    for (const int late : {12000, 20000, 26000}) {
        Fake f; Papers p(f);
        f.works = false;
        run(p, late);
        f.r = {true, 7, late == 12000 ? 7u : 3u};
        run(p, 45000);
        check(f.registered && f.clean() && f.said == Said{Paper::wait, Paper::done}, "the game is slow: waited for, registered");
    }
    for (const int late : {13000, 26000}) {
        Fake f; Papers p(f);
        f.works = false;
        run(p, late);
        f.r = {true, 0, 3};
        run(p, 2000);
        f.r = {true, 7, 7};
        run(p, 20000);
        check(f.registered && f.clean() && f.said == Said{Paper::wait, Paper::done}, "a look between the old car leaving and the new one coming: no failure");
    }
    for (const bool followed : {true, false}) {
        Fake f; Papers p(f);
        f.works = followed, f.onlyGarage = true;
        run(p, followed ? 5000 : 33000);
        f.r = {true, 3, 3};
        run(p, 15000);
        check(f.closed && !f.registered && f.clean() && f.said.back() == Paper::failed, "the game put the old car back at the last look: not called registered");
    }
    for (int seed = 0; seed < 500; seed++) {  // any mixture of readings comes to an end
        Fake f; Papers p(f);
        f.works = false;
        unsigned x = static_cast<unsigned>(seed) * 7919u + 1;
        int ms = 0;
        for (; ms < 90000 && !f.closed; ms += 500) {
            x = x * 1103515245u + 12345u;
            f.r = (x >> 16) % 3 == 0 ? Reading{true, 7, 3} : (x >> 16) % 3 == 1 ? Reading{false, 0, 0} : Reading{true, 3, 3};
            run(p, 500);
        }
        if (!f.closed) return printf("FAIL: seed %d goes on for ever\n", seed), 1;
    }
    {
        Fake f; Papers p(f);
        p.recall({Phase::broken, {}, 0, 0, 0});
        run(p, 5000);
        check(f.hold && !f.reads, "broken before the reload: still held, nothing asked");
    }
    printf("papers test: %s, %d of %d\n", bad ? "FAILED" : "ALL PASS", good, good + bad);
    return bad != 0;
}
