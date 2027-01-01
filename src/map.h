// The showrooms on the game's map: under its own Transport filter, with one of its own icons, each with its name.
// No game in here: what is asked of the map goes through MapGame, so the tests can play its part.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "files.h"

constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) {
        h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    return h + (h << 15);
}

// Which filter a marker shows under comes with its style. These are seen on the game's own markers (VISE's
// game_ui_icons): the one car rentals have, the bus stops', the train stations'. The names of the first two aren't known.
constexpr uint32_t MAP_STYLES[] = {0xC8A4C90E, 0x42AA5E9C, joaat("blip_style_train_station")};
constexpr int STYLE_COUNT = 3, TRAINS = 2;

// The icon: a dealership's own when the game has one (these names are guesses), else its car. The game names an icon by
// a text of the same code, so an icon without a text isn't there.
constexpr uint32_t DEALER_ICONS[] = {joaat("blip_store_car_dealership"), joaat("blip_store_dealership"),   joaat("blip_location_car_dealership"),
                                     joaat("blip_ambient_car_dealership"), joaat("blip_car_dealership"),   joaat("blip_location_dealership"),
                                     joaat("blip_store_car_dealer"),       joaat("blip_store_car"),        joaat("blip_store_vehicle")};
constexpr uint32_t CAR_ICON = joaat("blip_car");

class MapGame {
public:
    virtual ~MapGame() = default;
    virtual int add(const Point& at, uint32_t style) = 0;  // 0 when it can't
    virtual void remove(int id) = 0;
    virtual void icon(int id, uint32_t sprite) = 0;
    virtual void name(int id, uint32_t label) = 0;
    virtual bool filter(int id, uint32_t& category) = 0;
    virtual bool there(int id, const Point& at) = 0;  // a marker of that number at that place
    virtual std::string text(uint32_t label) = 0;
    virtual bool setText(uint32_t label, const std::string& text) = 0;
    virtual bool publish(const std::string& module, uint32_t mark) = 0;  // hands the script its list; MARK is new when the list is
    virtual void clearText(uint32_t label) = 0;
    virtual std::string nameOf(const Showroom& room) = 0;
    virtual void note(const std::string& line) = 0;
};

// What scripts/dealership_map.luau is told, through a module written for it: it makes the map's own section, which only
// a script can. The header says how many there are; an empty one means the mod is off.
class MapLink {
public:
    explicit MapLink(MapGame& game) : g_(game) {}

    // Writes only what is new. Off is written too: the script starts with the game, before the mod can say anything.
    void step(bool on, const std::vector<Showroom>& rooms, const std::string& title, uint64_t now) {
        if (now < next_) return;
        next_ = now + 1000;
        std::string header, list;
        size_t count = 0;
        uint32_t check = joaat(title.c_str());
        for (const Showroom& r : rooms) {
            if (!on || count >= 40) break;
            char at[160];
            snprintf(at, sizeof at, "%.1f|%.1f|%.1f|", r.at.x, r.at.y, r.at.z);
            const std::string text = at + cut(g_.nameOf(r), 120);
            list += "    " + quoted(text) + ",\n";
            check = check * 31 + joaat(text.c_str());
            count++;
        }
        if (count) header = "MD1|" + std::to_string(count) + "|" + std::to_string(check) + "|" + cut(title, 60);
        const std::string module = "--!strict\n-- Written by Dealership.asi: what dealership_map.luau shows. Changes here are written over.\nreturn { header = " +
                                   quoted(header) + ", rooms = {\n" + list + "} :: { string } }\n";
        if (module == said_) return;
        if (g_.publish(module, joaat(module.c_str()))) {
            said_ = module;
            g_.note("map: the script is told of " + std::to_string(count) + " showrooms");
        } else {
            next_ = now + 5000;
            if (!told_) g_.note("map: the script could not be told of the showrooms");
            told_ = true;
        }
    }

private:
    // At most so many bytes, never half a letter
    static std::string cut(const std::string& s, size_t most) {
        if (s.size() <= most) return s;
        while (most && (static_cast<unsigned char>(s[most]) & 0xC0) == 0x80) most--;
        return s.substr(0, most);
    }
    MapGame& g_;
    std::string said_;
    uint64_t next_ = 0;
    bool told_ = false;
};

// The markers the mod puts itself, with no section of their own: only where the script isn't installed.
class MapMarks {
public:
    explicit MapMarks(MapGame& game) : g_(game) {}
    int count() const {
        int n = 0;
        for (const Mark& m : marks_) n += m.id != 0;
        return n;
    }

    void step(bool on, const std::vector<Showroom>& rooms, uint64_t now) {
        if (!on) return clear();
        if (rooms.empty()) return;
        if (!style_) return findStyle(rooms[0].at, now);
        if (marks_.empty()) return put(rooms, now);
        if (now < next_) return;
        next_ = now + 5000;
        // A loaded save takes the markers with it, and their numbers may be the game's own markers by now. One that was seen in
        // its place and isn't any more is forgotten and made anew; so is one the game refused.
        for (Mark& m : marks_) {
            if (m.id && g_.there(m.id, m.at)) {
                m.seen = sees_ = true;
            } else if (!m.id || m.seen) {
                make(m);
            }
        }
        if (!sees_ && !told_) g_.note("map: the markers can't be seen where they were put, they won't be made again after a loaded save");
        told_ = true;
    }

    void clear() {
        for (const Mark& m : marks_) take(m.id, m.at);
        dropTries();
        for (const Mark& m : marks_)
            if (m.named) g_.clearText(m.label);
        marks_.clear();
        next_ = 0;
    }

private:
    struct Mark {
        int id = 0;
        Point at;
        uint32_t label = 0;
        bool named = false, seen = false;
    };

    // Once the map is known to answer, only a marker that is still in its place is ours to remove.
    void take(int id, const Point& at) {
        if (id && (!sees_ || g_.there(id, at))) g_.remove(id);
    }
    void dropTries() {
        for (int id : tries_) take(id, triedAt_);
        tries_.clear();
    }
    void make(Mark& m) {
        m.seen = false;
        m.id = g_.add(m.at, style_);
        if (!m.id) return;
        g_.icon(m.id, icon_);
        if (m.named) g_.name(m.id, m.label);
    }

    // Asks the game which filter each style belongs to: one marker of each for half a second, once a session.
    void findStyle(const Point& at, uint64_t now) {
        if (now < next_) return;
        if (tries_.empty()) {
            bool any = false;
            for (uint32_t s : MAP_STYLES) {
                tries_.push_back(g_.add(at, s));
                any = any || tries_.back();
            }
            triedAt_ = at;
            next_ = now + (any ? 500 : 5000);
            if (!any) tries_.clear();  // the game makes none now: again later
            return;
        }
        for (int id : tries_) sees_ = sees_ || (id && g_.there(id, at));
        uint32_t filter[STYLE_COUNT] = {};
        int best = -1;
        for (int i = 0; i < STYLE_COUNT; i++) {
            const int id = tries_[static_cast<size_t>(i)];
            if (!id || !g_.filter(id, filter[i])) filter[i] = 0;
            const std::string text = filter[i] ? g_.text(filter[i]) : "";
            g_.note("map style " + std::to_string(i) + ": filter " + std::to_string(filter[i]) + " \"" + text + "\"");
            if (best < 0 && (text.rfind("Транспорт", 0) == 0 || text.rfind("Transport", 0) == 0)) best = i;
        }
        // The filter's own name can't be read: it is the one the trains are under
        for (int i = 0; i < STYLE_COUNT && best < 0; i++)
            if (filter[TRAINS] && filter[i] == filter[TRAINS]) best = i;
        dropTries();
        style_ = MAP_STYLES[best < 0 ? 0 : best];
        icon_ = CAR_ICON;
        if (!g_.text(CAR_ICON).empty())  // else this game's icons have no texts, and nothing can be told from one missing
            for (size_t i = sizeof DEALER_ICONS / sizeof *DEALER_ICONS; i-- > 0;)
                if (!g_.text(DEALER_ICONS[i]).empty()) icon_ = DEALER_ICONS[i];
        g_.note("map: style " + std::to_string(best < 0 ? 0 : best) + (best < 0 ? " (the filter could not be told)" : "") + (icon_ == CAR_ICON ? ", car icon" : ", dealership icon"));
    }

    void put(const std::vector<Showroom>& rooms, uint64_t now) {
        next_ = now + 500;  // the first look soon, so that a save loaded right away is noticed
        for (const Showroom& r : rooms) {
            if (marks_.size() >= 40) break;
            Mark m;
            m.at = r.at;
            // A text of our own: the game's own prompts keep theirs
            m.label = joaat(("moddev_dealership_" + r.name).c_str());
            m.named = g_.setText(m.label, g_.nameOf(r));
            make(m);
            marks_.push_back(m);
        }
        g_.note("map: " + std::to_string(count()) + " of " + std::to_string(rooms.size()) + " showrooms marked");
    }

    MapGame& g_;
    std::vector<Mark> marks_;
    std::vector<int> tries_;
    Point triedAt_;
    uint32_t style_ = 0, icon_ = CAR_ICON;
    uint64_t next_ = 0;
    bool sees_ = false, told_ = false;
};
