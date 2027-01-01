// Buying the very car that stands in a showroom: which car, what it costs, and the order of the purchase.
// No game in here: everything it needs is asked of Game, so the tests can play the game's part.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

struct Id {
    uint64_t a = 0, b = 0;
    bool operator==(const Id& o) const { return a == o.a && b == o.b; }
    bool operator!=(const Id& o) const { return !(*this == o); }
    explicit operator bool() const { return a || b; }
};
struct Point {
    float x = 0, y = 0, z = 0;
};
inline float flat(const Point& a, const Point& b) { return std::hypot(a.x - b.x, a.y - b.y); }

struct Showroom {
    std::string name;
    Point at;  // z 0: any height
    float radius = 45;
    std::vector<Point> corners;  // three or more: the border goes along them, and the radius only says how far it reaches
};
struct Car {
    Id id;
    uint64_t model = 0;  // the game's 64-bit key
    Point at;
    float speed = 0;
    bool occupied = false, ours = false;  // ours: the player came in it, or bought it here
};

constexpr uint64_t LOOK_MS = 250, REST_MS = 3000;
constexpr float REACH = 4.0f;

constexpr float EDGE = 2;  // metres outside a drawn border that still count: a car at the kerb, and the player beside it

inline float toSide(const Point& p, const Point& a, const Point& b) {
    const float dx = b.x - a.x, dy = b.y - a.y, all = dx * dx + dy * dy;
    const float t = all > 0 ? std::fmin(1.0f, std::fmax(0.0f, ((p.x - a.x) * dx + (p.y - a.y) * dy) / all)) : 0;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}
inline bool inside(const std::vector<Point>& c, const Point& p) {
    bool in = false;
    for (size_t i = 0, j = c.size() - 1; i < c.size(); j = i++) {
        if (toSide(p, c[j], c[i]) <= EDGE) return true;
        if ((c[i].y > p.y) != (c[j].y > p.y) && p.x < (c[j].x - c[i].x) * (p.y - c[i].y) / (c[j].y - c[i].y) + c[i].x) in = !in;
    }
    return in;
}
inline bool within(const Showroom& room, const Point& p) {
    if (room.at.z != 0 && std::fabs(room.at.z - p.z) >= 15) return false;
    return room.corners.size() >= 3 ? inside(room.corners, p) : flat(room.at, p) <= room.radius;
}

// The car a player at ME would look at: the nearest one that just stands there empty.
inline const Car* pickCar(const std::vector<Car>& cars, const Showroom& room, const Point& me) {
    const Car* best = nullptr;
    for (const Car& c : cars) {
        if (c.ours || c.occupied || c.speed > 0.3f || std::fabs(c.at.z - me.z) > 2.5f || !within(room, c.at)) continue;
        const float d = flat(c.at, me);
        if (d <= REACH && (!best || d < flat(best->at, me))) best = &c;
    }
    return best;
}

inline const Showroom* roomAt(const std::vector<Showroom>& rooms, const Point& me) {
    const Showroom* best = nullptr;
    for (const Showroom& r : rooms)
        if (within(r, me) && (!best || flat(r.at, me) < flat(best->at, me))) best = &r;
    return best;
}

// What a car costs, as the game's own price; the user's list first, then the game's, then from what the scan card says of
// registering it. The bands were fitted to 12 cards: 25 % up to 100,000, 12.5 % of the next 25,000, 2.5 % above that.
inline long long valueFrom(long long registration) {
    if (registration <= 0) return -1;
    const long long v = registration <= 25000 ? registration * 4 : registration <= 28125 ? 100000 + (registration - 25000) * 8 : 125000 + (registration - 28125) * 40;
    return v / 100 * 100;
}

enum class Say { nothing, bought, noMoney, noPlace, notPaid, stopped, unsure, givenBack, notGivenBack };
enum class Pay { cash, bank };
enum class Answer { none, taken, refused };

class Game {
public:
    virtual ~Game() = default;
    virtual bool exists(Id car) = 0;
    virtual long long balance(Pay from) = 0;               // -1 when it can't be read
    virtual bool take(long long amount) = 0;               // out of the wallet, at once
    virtual void order(int number, long long amount) = 0;  // the script takes it out of BuckMe; number 0: no longer wanted
    virtual Answer answer(int number) = 0;                 // what the script said of that order
    virtual bool giveBack(Pay to, long long amount) = 0;
    virtual void note(const std::string& line) = 0;
    virtual bool inside(Id car) = 0;                                      // in a hall it can't be driven out of
    virtual bool surely() { return true; }                                // the last answer of inside() is no guess
    virtual bool place(const Car& beside, Point& at, float& heading) = 0;  // a free spot on the road outside
    virtual void move(Id car, const Point& at, float heading) = 0;
    virtual void handOver(Id car) = 0;
    virtual void record(uint64_t model, long long price, Pay from, const std::string& room) = 0;
};

// What the player said yes to: this very car, at the price that was on the screen.
struct Deal {
    Car car;
    long long price = -1;
    Showroom room;
    Pay from = Pay::cash;
};

// The car becomes the player's once the money is gone, and only then is it touched. The wallet answers at once; BuckMe is
// asked through the script, which takes a frame or two, and what the account holds counts more than what anybody says.
class Shop {
public:
    static constexpr uint64_t WAIT_MS = 3000;
    explicit Shop(Game& game) : g_(game) {}
    bool waiting() const { return number_ != 0; }

    // Say::nothing: the money is on its way, ask step().
    Say buy(const Deal& deal, uint64_t now) {
        if (waiting() || deal.price <= 0 || !g_.exists(deal.car.id)) return Say::stopped;
        deal_ = deal;
        before_ = g_.balance(deal.from);
        if (before_ < deal.price) return Say::noMoney;
        move_ = g_.inside(deal.car.id);
        if (move_ && !g_.place(deal.car, at_, heading_)) {
            if (g_.surely()) return Say::noPlace;
            move_ = false;  // only by its roof and walls: better left where it is than not sold
            g_.note("no free spot by the road: the car stays where it is");
        }
        if (deal.from == Pay::cash) return settle(g_.take(deal.price) ? Answer::taken : Answer::refused);
        if (++last_ > 20000) last_ = 1;
        number_ = last_;
        until_ = now + WAIT_MS;
        g_.order(number_, deal.price);
        return Say::nothing;
    }
    Say step(uint64_t now) {
        if (!waiting()) return Say::nothing;
        const Answer a = g_.answer(number_);
        if (a == Answer::none && now < until_) return Say::nothing;
        return withdraw(a);
    }
    // The view ends or the mod goes while the money is on its way: what has been taken by now counts.
    Say stop() { return waiting() ? withdraw(g_.answer(number_)) : Say::nothing; }
    // Another save: its money is not this money.
    void forget() {
        if (waiting()) g_.order(0, 0);
        number_ = 0;
    }

private:
    Say withdraw(Answer a) {
        g_.order(0, 0);
        number_ = 0;
        return settle(a);
    }
    Say settle(Answer a) {
        const Pay from = deal_.from;
        const long long after = g_.balance(from), gone = after < 0 ? -1 : before_ - after;
        g_.note(std::string(from == Pay::cash ? "cash" : "BuckMe") + " before " + std::to_string(before_) + ", after " + std::to_string(after) + ", price " +
                std::to_string(deal_.price) + (a == Answer::taken ? (gone < deal_.price ? ", the script says paid; the balance doesn't show it" : ", paid") : a == Answer::refused ? ", refused" : ", no answer"));
        // Without a yes only the very price counts: a reading that failed may be 0, as if all of it were gone
        if (a != Answer::taken && from == Pay::bank && gone > deal_.price) return Say::unsure;
        if (a != Answer::taken && gone < deal_.price) {
            if (gone < 0) return after < 0 ? Say::unsure : Say::notPaid;  // more than before: somebody paid him meanwhile
            if (gone == 0) return Say::notPaid;
            return g_.giveBack(from, gone) ? Say::notPaid : Say::notGivenBack;  // it says no, but took a part
        }
        if (!g_.exists(deal_.car.id)) return g_.giveBack(from, deal_.price) ? Say::givenBack : Say::notGivenBack;
        g_.record(deal_.car.model, deal_.price, from, deal_.room.name);
        g_.handOver(deal_.car.id);
        if (move_) g_.move(deal_.car.id, at_, heading_);
        return Say::bought;
    }

    Game& g_;
    Deal deal_;
    long long before_ = 0;
    bool move_ = false;
    Point at_;
    float heading_ = 0;
    int number_ = 0, last_ = 0;
    uint64_t until_ = 0;
};
