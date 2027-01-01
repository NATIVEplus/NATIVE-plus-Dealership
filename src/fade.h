// Cars that stand between the camera and the one looked at are seen through while they do, and come back smoothly.
// SET_ENTITY_ALPHA fits the game's code but wasn't tried in this game before.
#pragma once
#include "deal.h"

class Fade {
public:
    // Once a loop while a car is looked at: the camera, the car, its middle.
    void look(const Point& eye, Id car, const Point& middle) {
        const uint64_t now = ticks();
        if (now >= listed_ + 500) {
            listed_ = now;
            near_.clear();
            static std::vector<Entity> all(2048);
            const int n = std::min(allCars(all.data(), static_cast<int>(all.size())), static_cast<int>(all.size()));
            for (int i = 0; i < n; i++)
                if (exists(all[i]) && flat(point(whereIs(all[i])), middle) < 14) near_.push_back(all[i]);
        }
        Point nose = point(ENTITY::GET_ENTITY_FORWARD_VECTOR(entity(car)));
        if (!std::isfinite(nose.x) || !std::isfinite(nose.y)) nose = Point{};
        for (Entity e : near_) {
            if (idOf(e) == car || !exists(e)) continue;
            const Point at = point(whereIs(e)), forward = point(ENTITY::GET_ENTITY_FORWARD_VECTOR(e));
            bool before = false;
            for (float along : {0.0f, 1.8f, -1.8f}) before = before || standsBefore(eye, {middle.x + nose.x * along, middle.y + nose.y * along, middle.z}, at, forward);
            if (!before) continue;
            auto it = std::find_if(seen_.begin(), seen_.end(), [&](const Seen& s) { return s.id == idOf(e); });
            if (it == seen_.end()) it = seen_.insert(seen_.end(), Seen{idOf(e)});
            it->until = now + 250;  // so it doesn't flicker at the edge
        }
    }
    // Once a loop, always: also after the view, until every car is whole again.
    void step() {
        const uint64_t now = ticks();
        const uint64_t gap = now - last_;
        const float t = std::min(static_cast<float>(gap) / 1000, 0.1f);
        last_ = now;
        if (gap > 200)  // a pause: nothing was looked at in it
            for (Seen& s : seen_) s.until += gap;
        for (size_t i = 0; i < seen_.size();) {
            Seen& s = seen_[i];
            const Entity e = entity(s.id);
            if (!exists(e)) {
                seen_.erase(seen_.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            const bool away = now < s.until;
            s.is = away ? std::max(THROUGH, s.is - 600 * t) : std::min(WHOLE, s.is + 450 * t);
            const int alpha = static_cast<int>(s.is + 0.5f);
            if (!away && s.is >= WHOLE) {
                whole(e);
                seen_.erase(seen_.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            if (alpha != s.set) {
                const int was = said_ ? 0 : ENTITY::GET_ENTITY_ALPHA(e);
                ENTITY::SET_ENTITY_ALPHA(e, alpha, FALSE);
                s.set = alpha;
                if (!said_) {
                    said_ = true;
                    log("a car in the way is seen through: the game said " + std::to_string(was) + ", asked for " + std::to_string(alpha) + ", now it says " + std::to_string(ENTITY::GET_ENTITY_ALPHA(e)));
                }
            }
            i++;
        }
    }
    // Everything whole at once: the plugin goes.
    void drop() {
        for (const Seen& s : seen_)
            if (exists(entity(s.id))) whole(entity(s.id));
        seen_.clear();
    }

private:
    // 255 is what the game says of a car nobody touched. RESET_ENTITY_ALPHA is left alone: after it a car said 247 (2026-12-28).
    void whole(Entity e) {
        ENTITY::SET_ENTITY_ALPHA(e, 255, FALSE);
        if (!back_) log("a car is whole again: the game says " + std::to_string(ENTITY::GET_ENTITY_ALPHA(e)));
        back_ = true;
    }
    static constexpr float WHOLE = 255, THROUGH = 64;
    struct Seen {
        Id id;
        float is = WHOLE;
        int set = -1;
        uint64_t until = 0;
    };
    std::vector<Seen> seen_;
    std::vector<Entity> near_;
    uint64_t listed_ = 0, last_ = 0;
    bool said_ = false, back_ = false;
};
