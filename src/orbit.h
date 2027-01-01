// Where the camera stands around a car and which way it looks. No game in here.
#pragma once
#include <algorithm>
#include <cmath>
#include "shop.h"

struct Pose {
    Point at;
    float pitch = 0, heading = 0;  // radians, as the game's cameras: heading 0 looks north (+y), forward is (-sin h, cos h)
};

// Whether a parked car stands between the camera and the point it looks at, or around the camera itself. FORWARD: where the car's
// nose points. A car is taken as a box a little larger than most of them: the game's own sizes are not proven here.
inline bool standsBefore(const Point& eye, const Point& target, const Point& car, const Point& forward) {
    float x = forward.x, y = forward.y;
    const float length = std::hypot(x, y);
    if (!std::isfinite(length) || length < 0.1f) x = 0, y = 1;
    else x /= length, y /= length;
    const float from[3] = {(eye.x - car.x) * x + (eye.y - car.y) * y, (eye.y - car.y) * x - (eye.x - car.x) * y, eye.z - car.z};
    const float to[3] = {(target.x - car.x) * x + (target.y - car.y) * y, (target.y - car.y) * x - (target.x - car.x) * y, target.z - car.z};
    static constexpr float LOW[3] = {-2.7f, -1.25f, -1.0f}, HIGH[3] = {2.7f, 1.25f, 1.4f};
    float in = 0, out = 1;
    for (int i = 0; i < 3; i++) {
        const float way = to[i] - from[i];
        if (std::fabs(way) < 0.0001f) {
            if (from[i] < LOW[i] || from[i] > HIGH[i]) return false;
            continue;
        }
        const float a = (LOW[i] - from[i]) / way, b = (HIGH[i] - from[i]) / way;
        in = std::max(in, std::min(a, b));
        out = std::min(out, std::max(a, b));
    }
    return in <= out;
}

class Orbit {
public:
    static constexpr float AWAY = 5.8f, NEAR_ = 1.6f, SPARE = 0.45f, LOW = 0.02f, HIGH = 1.1f;

    // Begins on the side the player sees now.
    void begin(const Point& centre, const Point& eye) {
        yaw_ = yawTo_ = std::atan2(eye.y - centre.y, eye.x - centre.x);
        tilt_ = tiltTo_ = 0.22f;
        far_ = AWAY;
        held_ = 0;
    }
    // By so many radians: right and up are positive, as the stick.
    void turn(float right, float up) {
        if (!std::isfinite(right) || !std::isfinite(up)) return;
        yawTo_ -= std::clamp(right, -0.3f, 0.3f);  // looking right takes the camera to the left around the car
        tiltTo_ = std::clamp(tiltTo_ - std::clamp(up, -0.3f, 0.3f), LOW, HIGH);
    }
    // ROOM: how far from the centre the camera may stand before a wall. In quickly, out slowly and only after a moment.
    // FORWARD: where the car's nose points; without it the car is a small round thing.
    void step(float seconds, float room, const Point* forward = nullptr) {
        const float k = 1 - std::exp(-12 * std::clamp(seconds, 0.0f, 0.1f));
        yaw_ += (yawTo_ - yaw_) * k;
        tilt_ += (tiltTo_ - tilt_) * k;
        const float least = forward ? nearest(*forward) : NEAR_;  // from where the camera has turned to by now
        const float to = std::clamp(room, least, AWAY);
        if (to < far_ + 0.02f) held_ = 0;
        else held_ += std::clamp(seconds, 0.0f, 0.1f);
        if (to < far_) far_ = std::max(to, far_ - 25 * std::clamp(seconds, 0.0f, 0.1f));  // metres a second: keeps up with a wall it swings along
        else if (held_ > 0.4f) far_ += (to - far_) * k * 0.3f;
        far_ = std::max(far_, least);  // out of the car's way at once as it turns from the doors to the nose
    }
    // As the view begins: at once where there is room.
    void place(float room, const Point& forward) { far_ = std::clamp(room, nearest(forward), AWAY); }
    // Where to look for a wall, a little further than the full distance: the middle, then to its left, right, above and
    // below, and half as far to the left and right.
    static constexpr int RAYS = 7;
    void rays(const Point& centre, Point (&ends)[RAYS]) const {
        static constexpr float SIDE[RAYS] = {0, -2.2f, 2.2f, 0, 0, -1.1f, 1.1f}, OVER[RAYS] = {0, 0, 0, 0.7f, -0.7f, 0, 0};
        const Pose p = pose(centre, AWAY + SPARE);
        const float x = -std::sin(yaw_), y = std::cos(yaw_), lean = std::sin(tilt_), up = std::cos(tilt_);
        for (int i = 0; i < RAYS; i++)
            ends[i] = {p.at.x + x * SIDE[i] - std::cos(yaw_) * lean * OVER[i], p.at.y + y * SIDE[i] - std::sin(yaw_) * lean * OVER[i], p.at.z + up * OVER[i]};
    }
    // FREE: for each ray the part of it, 0 to 1, before the first thing in the way. Only what is both wide and high stops the camera: it
    // passes behind a palm, a post or a rail, as the game's own does.
    static float wall(const float (&free)[RAYS]) {
        const auto same = [&](int i) { return free[i] < 1 && std::fabs(free[i] - free[0]) * (AWAY + SPARE) < 3.4f; };
        if (free[0] >= 1 || !(same(1) || same(2)) || !(same(3) || same(4))) return 1;
        // A palm in front of a wall covers one or two of the five level rays: the one in the middle of them by length sees the wall, well
        // behind. On a plain wall that is the middle ray itself, at a wall's corner one only a little longer.
        float level[5] = {free[0], free[1], free[2], free[5], free[6]};
        std::sort(level, level + 5);
        return (level[2] - free[0]) * (AWAY + SPARE) > 1.2f ? level[2] : free[0];
    }
    // FREE: the part of a ray, 0 to 1, before the first thing in the way.
    static float roomFor(float free) { return std::isfinite(free) && free < 1 ? std::max(free, 0.0f) * (AWAY + SPARE) - SPARE : AWAY; }
    // No nearer than this, or the camera is inside the car: its nose reaches further than its doors.
    float nearest(const Point& forward) const {
        const float length = std::hypot(forward.x, forward.y);
        if (!std::isfinite(length) || length < 0.1f) return 2.9f;
        const float along = std::fabs(std::cos(yaw_) * forward.x + std::sin(yaw_) * forward.y) / length, across = std::sqrt(std::max(0.0f, 1 - along * along));
        return std::min(2.5f / std::max(along, 0.01f), 1.15f / std::max(across, 0.01f)) + 0.4f;
    }
    Pose pose(const Point& centre) const { return pose(centre, far_); }
    Pose pose(const Point& centre, float away) const {
        Pose p;
        p.at.x = centre.x + away * std::cos(tilt_) * std::cos(yaw_);
        p.at.y = centre.y + away * std::cos(tilt_) * std::sin(yaw_);
        p.at.z = centre.z + away * std::sin(tilt_);
        p.pitch = -tilt_;
        p.heading = std::atan2(std::cos(yaw_), -std::sin(yaw_));
        return p;
    }

private:
    float yaw_ = 0, yawTo_ = 0, tilt_ = 0, tiltTo_ = 0, far_ = AWAY, held_ = 0;
};
