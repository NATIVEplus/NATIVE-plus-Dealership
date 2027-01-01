// The sign a showroom greets with each time the player comes into it, as the game does with its cities.
// Which sign, and when; dealership_inspect.luau draws it. No game in here.
#pragma once
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>
#include "files.h"

// Those with a sign of their own, in the order of scripts/lib/dealership_signs.luau (bake/signs.html). Any other gets its name in letters.
static constexpr const char* SIGNS[] = {"Karin", "Gallivanter", "\xC3\x9C" "bermacht", "Vapid", "Coil", "Status Auto Imports", "Marlin Motors", "Fontana Motorsports", "Sunrise Premium Autos"};
static constexpr int LETTERED = static_cast<int>(std::size(SIGNS)) + 1;
inline int signOf(const std::string& name) {
    for (int i = 0; i < LETTERED - 1; i++)
        if (name == SIGNS[i]) return i + 1;
    return LETTERED;
}

// The names the script is to write in letters, in the order of the list: the sign of the first is LETTERED, of the next LETTERED + 1...
inline std::vector<std::string> letteredNames(const std::vector<Showroom>& rooms) {
    std::vector<std::string> out;
    for (const Showroom& r : rooms)
        if (signOf(r.name) == LETTERED && std::find(out.begin(), out.end(), r.name) == out.end()) out.push_back(r.name);
    return out;
}
// 0: the script doesn't know this name
inline int numberOf(const std::string& name, const std::vector<std::string>& told) {
    const int sign = signOf(name);
    if (sign < LETTERED) return sign;
    const auto at = std::find(told.begin(), told.end(), name);
    return at == told.end() ? 0 : LETTERED + static_cast<int>(at - told.begin());
}
// What dealership_inspect.luau is told, as a module of its own (the names can't go by a text label: the script doesn't see the plugin's)
inline std::string boxModule(const int* ids, int count, const std::string& lang, const std::vector<std::string>& names) {
    std::string s = "--!strict\n-- Written by Dealership.asi: the cameras dealership_inspect.luau talks to it through. Changes here are written over.\nreturn { ids = {";
    for (int i = 0; i < count; i++) s += (i ? ", " : " ") + std::to_string(ids[i]);
    s += " } :: { number }, lang = " + quoted(lang) + ", signs = {";
    for (size_t i = 0; i < names.size(); i++) s += (i ? ", " : " ") + quoted(names[i]);
    return s + " } :: { string } }\n";
}

class Greeter {
public:
    static constexpr uint64_t SHOW_MS = 5600;    // a little longer than the script's own 5.5 seconds
    static constexpr uint64_t ENOUGH_MS = 2000;  // seen for so long it counts, whatever ends it
    static constexpr uint64_t GAP_MS = 1000;     // between two signs, so that the script sees the end of the first
    static constexpr uint64_t AWAY_MS = 5000;    // outside for so long: the next time is a new visit, not a step over the border

    // This visit had its sign already
    bool greeted(const std::string& name) const {
        return std::any_of(visits_.begin(), visits_.end(), [&](const Visit& v) { return v.name == name; });
    }

    // Every loop. IN: the showroom the player is in, or null. MAY: nothing forbids a sign now. READY: the script is there to draw it.
    void step(uint64_t now, const std::string* in, bool may, bool ready) {
        const uint64_t gone = now - last_;
        const bool paused = gone > 1000;
        last_ = now;
        for (Visit& v : visits_) v.away = in && *in == v.name ? 0 : v.away + (paused ? 0 : gone);
        visits_.erase(std::remove_if(visits_.begin(), visits_.end(), [](const Visit& v) { return v.away >= AWAY_MS; }), visits_.end());
        if (sign_) {
            if (paused) since_ += gone;  // the script stood still too
            if (!counted_ && now >= since_ + ENOUGH_MS) {
                counted_ = true;
                visits_.push_back({name_, 0});
            }
            if (!may || !ready || now >= since_ + SHOW_MS) {
                sign_ = 0;
                next_ = now + GAP_MS;
            }
            return;
        }
        if (!in || !may || !ready || now < next_ || greeted(*in)) return;
        name_ = *in;
        counted_ = false;
        sign_ = signOf(name_);
        since_ = now;
    }
    int sign() const { return sign_; }  // 0: none
    const std::string& name() const { return name_; }

private:
    struct Visit {
        std::string name;
        uint64_t away;  // ms since he was last in it
    };
    std::vector<Visit> visits_;
    int sign_ = 0;
    bool counted_ = false;
    std::string name_;
    uint64_t since_ = 0, next_ = 0, last_ = 0;
};
