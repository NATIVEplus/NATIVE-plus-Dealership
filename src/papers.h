// Registering a bought car: what happens when. The game itself is asked through PapersGame, so the tests can play its part.
// "She" is whoever of the two sat at the wheel then, Lucia or Jason: the other one is waited out.
// The game is asked for it once she sits at the wheel: that is how it was tried in the game (regtry 0.4, 29.12.2026).
// The game's own saves wait from the moment it is asked until it is known that nothing is left half done.
#pragma once
#include <cstdint>
#include <string>
#include "shop.h"

// The numbers of her own car, as the garage and as the story have it. 0: none. The game puts such a number on each car.
struct Reading {
    bool read = false;  // false: the game's list can't be read just now
    uint32_t equipped = 0, tracked = 0;
};
enum class Seat { none, wait, later, ready };  // no bought car without papers; ask again soon; not soon; the player is at its wheel
enum class Paper { done = 0, failed = 2, half, broken, away, wait };
enum class Phase : int { idle, asked, half, broken };
struct Kept {  // what must outlive a reload of the plugins
    Phase phase = Phase::idle;
    Id car;
    uint32_t number = 0;                 // the bought car's
    uint32_t equipped = 0, tracked = 0;  // what was hers before
};

class PapersGame {
public:
    virtual ~PapersGame() = default;
    virtual Seat seat(Id& car) = 0;
    virtual bool herself() = 0;                 // the player is the one it was begun with, so that the list can be read
    virtual bool loaded() = 0;                  // a hint, no more: the character of before is gone from the game
    virtual bool holdSaves() = 0;               // false: can't. Again and again while they must wait
    virtual void freeSaves() = 0;
    virtual uint32_t number(Id car) = 0;
    virtual Reading own() = 0;
    virtual bool grant(Id car, bool& asked) = 0;
    virtual bool broken() = 0;                  // a call into the story went wrong: none is made after that
    virtual void close(Id car, bool registered) = 0;  // not asked for this car again
    virtual void keep(const Kept& what) = 0;
    virtual void say(Paper what) = 0;
    virtual void note(const std::string& line) = 0;
};

class Papers {
public:
    static constexpr uint64_t EACH_MS = 1000, LATER_MS = 10000, CHECK_MS = 500, SETTLE_MS = 10000, AGAIN_MS = 180000, SLOW_MS = 10000, SELDOM_MS = 2000, MOST_MS = 30000;
    static constexpr int CHECKS = 20, MISSES = 10, AWAY = 120;
    explicit Papers(PapersGame& game) : g_(game) {}

    // After a reload of the plugins: what the last copy was in the middle of.
    void recall(const Kept& was) {
        if (was.phase == Phase::idle) return;
        k_ = was;
        recalled_ = was.phase != Phase::asked;
        g_.note("papers: back after a reload, " + std::to_string(static_cast<int>(was.phase)));
    }
    bool holding() const { return k_.phase != Phase::idle; }

    void step(bool on, uint64_t now) {
        if (!holding()) return now >= next_ ? idle(on, now) : void();
        g_.holdSaves();
        if (recalled_) {
            recalled_ = false;
            said_ = now;
        }
        if (k_.phase != Phase::asked && now >= said_ + AGAIN_MS) {
            said_ = now;
            g_.say(k_.phase == Phase::half ? Paper::half : Paper::broken);
        }
        if (k_.phase == Phase::broken || now < next_) return;
        if (!g_.herself()) {  // the other character, or a save being loaded: her list is read when she is back
            next_ = now + CHECK_MS;
            if (k_.phase == Phase::asked && ++away_ >= AWAY && (!said_ || now >= said_ + AGAIN_MS)) {  // nothing is known to be wrong: it goes on with her
                said_ = now;
                g_.say(Paper::away);
            }
            return;
        }
        away_ = 0;
        const Reading r = g_.own();
        if (g_.broken()) return stick(Phase::broken, now);
        if (k_.phase == Phase::half) halfDone(r, now);
        else if (sure_) settle(r, now);
        else check(r, now);
    }

private:
    bool mine(const Reading& r) const { return r.read && r.equipped == k_.number && r.tracked == k_.number; }
    // In her garage: it is registered and Scooter Bros brings it, whichever car the story follows (the user, 1.1.2027: called a failure
    // though it was hers).
    bool inGarage(const Reading& r) const { return r.read && r.equipped == k_.number; }
    bool touched(const Reading& r) const { return r.equipped == k_.number || r.tracked == k_.number; }
    // Nothing of the bought car is in it: as it was before, or another car altogether, as after a loaded save.
    bool clean(const Reading& r) const {
        return r.read && !touched(r) && ((r.equipped == k_.equipped && r.tracked == k_.tracked) || (r.equipped && r.equipped == r.tracked) || g_.loaded());
    }

    void idle(bool on, uint64_t now) {
        next_ = now + EACH_MS;
        if (!on) return;
        Id car;
        const Seat seat = g_.seat(car);
        if (seat == Seat::later) next_ = now + LATER_MS;
        if (seat == Seat::none) misses_ = 0;
        if (seat == Seat::ready) begin(car, now);
    }
    void begin(Id car, uint64_t now) {
        if (!g_.holdSaves()) return miss(car, "the saves can't be held", now);
        Kept k;
        k.phase = Phase::asked;
        k.car = car;
        k.number = g_.number(car);
        if (!k.number) return miss(car, "the car has no number", now);
        const Reading r = g_.own();
        if (g_.broken()) return stick(Phase::broken, now);
        if (!r.read) return miss(car, "the game's list can't be read", now);
        k.equipped = r.equipped;
        k.tracked = r.tracked;
        k_ = k;
        if (inGarage(r)) {
            g_.close(car, true);
            g_.note("papers: the car is hers already");
            return finish();
        }
        g_.keep(k_);
        bool asked = false;
        const bool went = g_.grant(car, asked);
        g_.note(std::string("papers: asked ") + (asked ? "1" : "0") + ", came back " + (went ? "1" : "0"));
        if (g_.broken()) return stick(Phase::broken, now);
        if (!asked) return miss(car, "the story's vehicle manager was not found", now);
        misses_ = 0;
        next_ = now + CHECK_MS;
    }
    void check(const Reading& r, uint64_t now) {
        next_ = now + CHECK_MS;
        if (mine(r)) {  // the game may still be moving the car she had before: a while longer, and one look more
            g_.note("papers: confirmed");
            sure_ = true;
            checks_ = 0;
            next_ = now + SETTLE_MS;
            return;
        }
        // Her garage has it, the story still follows the old car: only waited for. Telling the story so itself (0x3A1A82) made the new
        // car vanish from the street, here on 29.12.2026 and four times of four for the author of Kerosene's pull request 419.
        const bool there = inGarage(r);
        if (there && waited_ >= CHECK_MS * 2 && !slowSaid_) {
            slowSaid_ = true;
            g_.note("papers: the story still follows the old car, waiting for it");
        }
        had_ = had_ || there;
        if (there) odd_ = 0;
        checks_ = there ? 0 : checks_ + 1;  // a reading that fails now and then ends nothing: only so many in a row
        const bool seldom = waited_ >= SLOW_MS;  // each reading costs a frame
        if (seldom && !asked_) {
            asked_ = true;
            g_.say(Paper::wait);
        }
        waited_ += seldom ? SELDOM_MS : CHECK_MS;
        if (seldom) next_ = now + SELDOM_MS;
        if (there) {
            if (waited_ < MOST_MS) return;
            g_.note("papers: in her garage, the story follows another car still");
            sure_ = true;  // long enough: one look more, as above
            next_ = now + SETTLE_MS;
            return;
        }
        // Nothing of it yet, or the list can't be read: the game may only be slow. Something else in it is known sooner, and so is a loaded save.
        const bool asBefore = clean(r), other = g_.loaded();
        odd_ = r.read && !asBefore ? odd_ + 1 : 0;  // in a row: one look may fall between the old car leaving the list and the new one coming
        const bool known = (asBefore && other && checks_ >= 4) || odd_ >= CHECKS;
        if (!known && (waited_ < MOST_MS || (had_ && checks_ < 5) || (odd_ && odd_ < 5))) return;
        if (!asBefore) return stick(Phase::half, now);  // or not known: as bad
        g_.close(k_.car, false);
        if (!other) g_.say(Paper::failed);
        finish();
    }
    void settle(const Reading& r, uint64_t now) {
        next_ = now + EACH_MS;
        if (!r.read) return ++checks_ >= CHECKS ? stick(Phase::half, now) : void();
        if (touched(r) && !inGarage(r)) return stick(Phase::half, now);
        if (!inGarage(r) && r.equipped == k_.equipped && r.tracked == k_.tracked && !g_.loaded()) {  // the game put the old car back
            g_.close(k_.car, false);
            g_.say(Paper::failed);
            return finish();
        }
        const bool still = inGarage(r) || !g_.loaded();  // she may have taken another car of hers by now
        g_.close(k_.car, true);
        g_.note(still ? "papers: registered" : "papers: a save was loaded");
        if (still) g_.say(Paper::done);
        finish();
    }
    // Ends when the list has nothing of the car any more (a save was loaded), or all of it after all.
    void halfDone(const Reading& r, uint64_t now) {
        next_ = now + LATER_MS;
        if (inGarage(r)) {
            k_.phase = Phase::asked;
            g_.keep(k_);
            sure_ = true;
            checks_ = 0;
        } else if (clean(r)) {
            g_.note("papers: nothing half done is left, the game saves again");
            finish();
        }
    }
    // Nothing was changed: tried again a little later, and given up after a while.
    void miss(Id car, const char* why, uint64_t now) {
        const int n = ++misses_;
        finish();
        misses_ = n;
        next_ = now + (n < 3 ? EACH_MS : EACH_MS * 5);
        if (n < MISSES) return;
        g_.note(std::string("papers: given up, ") + why);
        g_.close(car, false);
        g_.say(Paper::failed);
        misses_ = 0;
    }
    void finish() {
        g_.freeSaves();
        k_ = Kept{};
        g_.keep(k_);
        reset();
        misses_ = 0;
    }
    // The game must not write this down: its saves wait until a save is loaded, or, after a broken call, until the game is started again.
    void stick(Phase what, uint64_t now) {
        if (k_.car) g_.close(k_.car, false);
        reset();
        k_.phase = what;
        g_.keep(k_);
        said_ = now;
        next_ = now + LATER_MS;
        g_.holdSaves();
        g_.say(what == Phase::half ? Paper::half : Paper::broken);
    }
    void reset() {
        sure_ = asked_ = had_ = slowSaid_ = false;
        checks_ = away_ = odd_ = 0;
        waited_ = 0;
        said_ = 0;
    }

    PapersGame& g_;
    Kept k_;
    bool sure_ = false;      // the game said yes: only waited for
    bool had_ = false;       // her garage had it at some look
    bool slowSaid_ = false;  // in the log
    bool recalled_ = false;  // told before the reload: not at once again
    bool asked_ = false;     // the player was asked not to save yet
    int checks_ = 0, misses_ = 0, away_ = 0, odd_ = 0;
    uint64_t waited_ = 0;    // for the story, while she is there
    uint64_t next_ = 0, said_ = 0;  // said_ 0: not yet
};
