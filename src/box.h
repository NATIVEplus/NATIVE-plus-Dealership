// Numbers between the plugin and dealership_inspect.luau, which draws the card and shows the game's buttons. They are the
// places of a few cameras nobody looks through: the plugin makes them, both read and move them, and nothing is on the screen.
// The game keeps such a place exactly only up to 24 bits, so everything goes in halves of 16 bits, three to a camera.
#pragma once
#include <cmath>
#include <cstdint>
#include "shop.h"

struct Message {
    int mode = 0;   // 0 nothing, 1 beside a car, 2 looking at it, 3 paying for it, 4 bought
    int order = 0;  // 3: this much is to be taken out of BuckMe, once for each number; 0: nothing
    uint32_t price = 0, bank = 0, cash = 0;  // price 0: not known. What is above 4,294,967,295 shows as that
    bool canBank = false, canCash = false;
    int buyer = 0, kind = 0, seats = 0;  // kind: see KINDS in the script; 0 in each: not known
    int speed = 0, pull = 0, top = 0, mass = 0;  // two bars of 100, km/h and kg; 0: not known
    bool paidByBank = false;
    uint32_t make = 0, name = 0;  // labels
};
// What the player pressed. PAID and REFUSED are the script's answers about an order.
enum Event { NONE = 0, LOOK = 1, BUY = 2, BACK = 3, BY_BANK = 4, BY_CASH = 5, PAID = 6, REFUSED = 7 };

class BoxGame {
public:
    virtual ~BoxGame() = default;
    virtual int make(const Point& at) = 0;  // 0 when it can't
    virtual bool there(int id) = 0;
    virtual Point get(int id) = 0;
    virtual void put(int id, const Point& p) = 0;
    virtual void destroy(int id) = 0;
    virtual bool tell(const int* ids, int count) = 0;  // which cameras: count 0 for none any more
    virtual void note(const char* line) = 0;
};

class Box {
public:
    static constexpr int SENT = 8, TOTAL = SENT + 2;  // eight are the plugin's, two the script's
    static constexpr float MINE = 271829, THEIRS = 314161;
    explicit Box(BoxGame& g) : g_(g) {}

    // Every loop while the box is wanted. False while there is no box.
    bool keep(uint64_t now) {
        if (open_ && !ours()) {  // a loaded save took them, and the numbers may be the game's cameras by now: not touched
            g_.note("the box is gone, a new one is made");
            open_ = false;
            retry_ = now + 1000;
        }
        if (!open_ && now >= retry_) {
            retry_ = now + 5000;
            open();
        }
        if (!open_) return false;
        const Point beat = g_.get(id_[SENT]), more = g_.get(id_[SENT + 1]);
        if (more.z != THEIRS) return true;
        if (beat.x != beat_) {
            beat_ = beat.x;
            beatAt_ = now;
        }
        x_ = apart(more.x, turns_, turned_);
        y_ = apart(more.y, cards_, shown_);
        const int n = static_cast<int>(beat.y);
        if (n != events_) {
            events_ = n;
            const int e = static_cast<int>(beat.z);
            if (n) {  // 0: the script was started anew
                if (e % 10 == PAID || e % 10 == REFUSED) {
                    answer_ = e % 10;
                    answerTo_ = e / 10;
                } else {
                    event_ = e;
                }
            }
        }
        return true;
    }
    bool alive(uint64_t now) const { return open_ && beatAt_ && now < beatAt_ + 2000; }
    int event() {
        const int e = event_;
        event_ = NONE;
        return e;
    }
    // Kept apart from the presses: no press may push it out, and it is about one order only.
    int answer(int order) const { return order && answerTo_ == order ? answer_ : NONE; }
    // How often the script turned the page and showed a card since asked last: each once at most.
    bool turned() { return take(turned_); }
    bool shown() { return take(shown_); }
    float x() const { return clean(x_); }
    float y() const { return clean(y_); }

    // The sign that greets the player (greet.h), whatever else is shown; 0: none. It goes with the next message.
    void sign(int which) { sign_ = which; }
    void send(const Message& m) {
        if (!open_ || !ours()) return;
        const uint32_t halves[(SENT - 1) * 3] = {
            m.price & 0xFFFF, m.price >> 16, static_cast<uint32_t>(m.order),
            m.bank & 0xFFFF, m.bank >> 16, (m.canBank ? 1u : 0u) + (m.canCash ? 2u : 0u) + (m.paidByBank ? 4u : 0u),
            m.cash & 0xFFFF, m.cash >> 16, static_cast<uint32_t>(m.buyer),
            m.make & 0xFFFF, m.make >> 16, small(m.kind),
            m.name & 0xFFFF, m.name >> 16, small(m.seats),
            small(m.speed), small(m.pull), small(m.top),
            small(m.mass), small(sign_), 0};
        const auto mode = static_cast<float>(m.mode);
        Point p[SENT];
        bool news = mode != sent_[0].y;
        for (int i = 1; i < SENT; i++) {
            const uint32_t* h = halves + (i - 1) * 3;
            p[i] = {static_cast<float>(h[0]), static_cast<float>(h[1]), static_cast<float>(h[2])};
            news = news || !same(p[i], sent_[i]);
        }
        if (!news) return;
        for (int i = 1; i < SENT; i++)
            if (!same(p[i], sent_[i])) g_.put(id_[i], sent_[i] = p[i]);
        sent_[0] = {sent_[0].x >= 1000000 ? 1 : sent_[0].x + 1, mode, MINE};  // last: the script reads the others when this one changes
        g_.put(id_[0], sent_[0]);
        if (!checked_) {
            checked_ = true;
            for (int i = 0; i < SENT; i++)
                if (!same(g_.get(id_[i]), sent_[i])) g_.note("the game changes the numbers in the box");
        }
    }

    void close() {
        if (open_ && ours()) {
            g_.tell(nullptr, 0);
            for (int id : id_) g_.destroy(id);
        }
        open_ = false;
        retry_ = 0;
    }

private:
    static bool take(bool& b) {
        const bool was = b;
        b = false;
        return was;
    }
    // A stick from -1 to 1 with ten times a counter (0 to 99) on it
    static float apart(float v, int& counter, bool& news) {
        if (!std::isfinite(v) || v < -5 || v > 994) return v;  // clean() looks after it
        const int n = static_cast<int>((v + 5) / 10);
        news = news || (counter >= 0 && n == (counter + 1) % 100);  // else the script was started anew
        counter = n;
        return v - static_cast<float>(n) * 10;
    }
    static uint32_t small(int v) { return v < 0 ? 0u : v > 0xFFFF ? 0xFFFFu : static_cast<uint32_t>(v); }
    static bool same(const Point& a, const Point& b) { return std::fabs(a.x - b.x) < 0.01f && std::fabs(a.y - b.y) < 0.01f && std::fabs(a.z - b.z) < 0.01f; }
    static float clean(float v) { return std::isfinite(v) ? v < -1 ? -1 : v > 1 ? 1 : v : 0; }
    bool ours() const { return g_.there(id_[0]) && g_.get(id_[0]).z == MINE && g_.there(id_[SENT + 1]) && g_.get(id_[SENT + 1]).z == THEIRS; }
    void open() {
        for (Point& p : sent_) p = Point{};
        sent_[0] = {1, 0, MINE};
        int made = 0;
        for (; made < TOTAL; made++) {
            id_[made] = g_.make(made < SENT ? sent_[made] : Point{0, 0, made == SENT ? 0 : THEIRS});
            if (!id_[made]) break;
        }
        if (made < TOTAL || !ours() || !g_.tell(id_, TOTAL)) {
            g_.note(made < TOTAL ? "the game made no cameras for the box" : !ours() ? "the box doesn't keep its numbers" : "dealership_inspect.luau could not be told of the box");
            while (made > 0) g_.destroy(id_[--made]);
            return;
        }
        open_ = true;
        checked_ = false;
        events_ = event_ = answer_ = answerTo_ = 0;
        beat_ = x_ = y_ = 0;
        turns_ = cards_ = -1;
        turned_ = shown_ = false;
        beatAt_ = 0;
        g_.note("the box is made");
    }

    BoxGame& g_;
    int id_[TOTAL] = {};
    Point sent_[SENT];
    bool open_ = false, checked_ = false, turned_ = false, shown_ = false;
    int turns_ = -1, cards_ = -1;
    int events_ = 0, event_ = 0, answer_ = 0, answerTo_ = 0, sign_ = 0;
    float beat_ = 0, x_ = 0, y_ = 0;
    uint64_t beatAt_ = 0, retry_ = 0;
};
