// The cars that can't simply be driven away: those on a podium, or in a hall. Bought, they are brought to the road while the
// screen is dark for a moment. No game in here.
#pragma once
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include "files.h"

// What is over and around a car. An awning on a lot is a roof too: only with walls on most sides is it a hall.
struct Shelter {
    static constexpr int WAYS = 8, MOST_OF = 6;
    static constexpr float UP = 15, AROUND = 30;  // metres
    bool roof = false;
    int walls = 0;
    bool hall() const { return roof && walls >= MOST_OF; }
};

// podiums.txt: whole showrooms by name, and single places where a car stands.
struct Podiums {
    static constexpr float NEAR_BY = 2.5f;  // metres: the cars of a hall stand farther apart
    static constexpr size_t MOST = 200;
    std::vector<std::string> rooms;
    std::vector<Point> spots;

    bool whole(const std::string& room) const { return std::find(rooms.begin(), rooms.end(), room) != rooms.end(); }
    bool spot(const Point& at) const { return find(at) < spots.size(); }
    bool has(const std::string& room, const Point& at) const { return whole(room) || spot(at); }
    // Marked when it wasn't, and the other way round. True: marked now.
    bool turnRoom(const std::string& room) {
        const auto it = std::find(rooms.begin(), rooms.end(), room);
        if (it != rooms.end()) return rooms.erase(it), false;
        return rooms.push_back(room), true;
    }
    bool turnSpot(const Point& at) {
        const size_t i = find(at);
        if (i < spots.size()) return spots.erase(spots.begin() + static_cast<std::ptrdiff_t>(i)), false;
        return spots.push_back(at), true;
    }

private:
    size_t find(const Point& at) const {
        size_t best = spots.size();
        for (size_t i = 0; i < spots.size(); i++)
            if (flat(spots[i], at) <= NEAR_BY && std::fabs(spots[i].z - at.z) < 3 && (best == spots.size() || flat(spots[i], at) < flat(spots[best], at))) best = i;
        return best;
    }
};
inline Podiums readPodiums(const std::string& text) {
    Podiums p;
    for (const std::string& l : lines(text)) {
        const std::vector<std::string> f = parts(l, '|');
        double x = 0, y = 0, z = 0;
        if (f.size() == 2 && f[0] == "all" && !f[1].empty() && !p.whole(f[1])) p.rooms.push_back(f[1]);
        if (f.size() == 4 && f[0] == "car" && number(f[1], x) && number(f[2], y) && number(f[3], z) && p.spots.size() < Podiums::MOST)
            p.spots.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
    }
    return p;
}
static constexpr const char* PODIUMS_HEAD = "# Машины из помещения переезжают к дороге сами, здесь только остальные.";  // since 2.5.2
inline std::string writePodiums(const Podiums& p) {
    std::string s = std::string(PODIUMS_HEAD) + "\n# Машины, которые после покупки сами оказываются у дороги.\n# all | название автосалона: все его машины. car | x | y | z: машина на этом месте.\n";
    for (const std::string& r : p.rooms) s += "all | " + r + "\n";
    for (const Point& c : p.spots) {
        char l[80];
        snprintf(l, sizeof l, "car | %.1f | %.1f | %.1f\n", c.x, c.y, c.z);
        s += l;
    }
    return s;
}

// Before 2.5.2 all of Status Auto Imports was marked by the mod itself, its lot too. Taken off once; what the user marked stays.
inline std::string renewPodiums(const std::string& text) {
    if (text.find(PODIUMS_HEAD) != std::string::npos) return text;
    Podiums p = readPodiums(text);
    if (!p.whole("Status Auto Imports")) return text;
    p.turnRoom("Status Auto Imports");
    return writePodiums(p);
}

// The dark: it comes and goes softly, and is whole only while the car is moved. It always ends by itself.
class Curtain {
public:
    static constexpr uint64_t OUT_MS = 400, DARK_MS = 200, MOST_MS = 1300, IN_MS = 900;
    void start(uint64_t now) { from_ = now, light_ = 0, on_ = true; }
    bool on() const { return on_; }
    bool dark(uint64_t now) const { return on_ && now >= from_ + OUT_MS; }
    // 0: nothing to draw; 255: black. BUSY: the car is not there yet, the dark waits for it, but not for ever.
    int step(uint64_t now, bool busy = false) {
        if (!on_) return 0;
        const uint64_t t = now < from_ ? 0 : now - from_;
        if (t < OUT_MS) return shade(static_cast<float>(t) / OUT_MS);
        if (!light_) {
            if (t < OUT_MS + DARK_MS || (busy && t < OUT_MS + MOST_MS)) return 255;
            light_ = t >= OUT_MS + MOST_MS ? from_ + OUT_MS + MOST_MS : now;
        }
        if (now < light_ + IN_MS) return shade(1 - static_cast<float>(now - light_) / IN_MS);
        on_ = false;
        return 0;
    }

private:
    static int shade(float k) { return static_cast<int>(1 + 254 * k * k * (3 - 2 * k)); }  // no corner where it begins or ends
    uint64_t from_ = 0, light_ = 0;
    bool on_ = false;
};
