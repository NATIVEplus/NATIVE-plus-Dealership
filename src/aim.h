// Which car a camera points at. No game in here.
#pragma once
#include <vector>
#include "shop.h"

// The car a camera at EYE points at, FORWARD of length 1: the first one its line meets. Null when that is not clear, as with
// another kind of car close behind or beside it.
inline const Car* aimed(const std::vector<Car>& cars, const Point& eye, const Point& forward, float reach = 25) {
    const auto look = [&](const Car& c, float& along) {
        const Point to{c.at.x - eye.x, c.at.y - eye.y, c.at.z + 0.4f - eye.z};
        along = to.x * forward.x + to.y * forward.y + to.z * forward.z;
        const float d2 = to.x * to.x + to.y * to.y + to.z * to.z;
        return along > 0.5f && along < reach && d2 - along * along < 1.8f * 1.8f;
    };
    const Car* best = nullptr;
    float least = 0, along = 0;
    for (const Car& c : cars)
        if (look(c, along) && (!best || along < least)) {
            best = &c;
            least = along;
        }
    for (const Car& c : cars)
        if (best && c.model != best->model && look(c, along) && along < least + 4) return nullptr;
    return best;
}
