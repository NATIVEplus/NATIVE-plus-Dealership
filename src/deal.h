// The game's side of the purchase: the cars, their prices, the money, the car's new owner. What happens when is in shop.h.
#pragma once
#include <cmath>
#include "aim.h"
#include "box.h"
#include "carname.h"
#include "host.h"
#include "podium.h"
#include "prices.h"
#include "stickers.h"

// Script loop only
static Settings g_settings;
static std::vector<Showroom> g_rooms;
static constexpr const char* OWNER = "moddev.dealership";      // our tag on the cars bought
static constexpr const char* DONE = "moddev.dealership.done";  // and on those whose registration was settled, one way or the other
static std::map<uint64_t, long long> g_prices, g_learned;  // the user's own prices; costs to register, as the scan card said
static std::atomic<int> g_bought{0};
static Podiums g_podiums;

// The game's log is emptied each time the game starts: where a bought car stood and what happened to its registration is kept here too, a few lines for each car.
static void keepLine([[maybe_unused]] const std::string& line) {
#ifndef DEALER_SELFTEST
    SYSTEMTIME t;
    GetLocalTime(&t);
    char when[40];
    snprintf(when, sizeof when, "%04d-%02d-%02d %02d:%02d:%02d | ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    addToFile(L"registration.txt", when + line);
#endif
}

static void trail(const std::string& line) {
    log(line);
    keepLine(line);
}

class RealGame : public Game {
public:
    bool exists(Id car) override { return ::exists(entity(car)); }
    void note(const std::string& line) override { log(line); }
    long long balance(Pay from) override { return moneyNow(from == Pay::cash ? VH_MONEY_WALLET : VH_MONEY_CHECKING); }
    bool take(long long amount) override { return moneyMove(VH_MONEY_WALLET, -amount); }
    bool giveBack(Pay to, long long amount) override {
        if (to == Pay::bank) {
            const long long before = moneyNow(VH_MONEY_CHECKING);
            const bool yes = moneyMove(VH_MONEY_CHECKING, amount);
            const long long after = moneyNow(VH_MONEY_CHECKING);
            if (yes || (before >= 0 && after > before)) {  // it may have come in though the answer was no
                log("given back to BuckMe: " + std::to_string(amount));
                return true;
            }
            if (before < 0 || after < 0) {  // not known: never twice
                log("COULD NOT BE GIVEN BACK: BuckMe can't be read, " + std::to_string(amount));
                return false;
            }
        }
        const bool ok = moneyMove(VH_MONEY_WALLET, amount);  // BuckMe may refuse, as when it is full: then in cash
        log((ok ? "given back in cash: " : "COULD NOT BE GIVEN BACK: ") + std::to_string(amount));
        return ok;
    }
    void order(int number, long long amount) override {
        order_ = number;
        if (number) readAt_ = ticks() + 3000;
        log(number ? "BuckMe: order " + std::to_string(number) + " for " + std::to_string(amount) : "BuckMe: no order any more");
    }
    int ordered() const { return order_; }
    Answer answer(int number) override {
        const int a = answers_ ? answers_->answer(number) : NONE;
        return a == PAID ? Answer::taken : a == REFUSED ? Answer::refused : Answer::none;
    }
    void listen(const Box* box) { answers_ = box; }

    // Where the player is. False when he can't buy: dead, driving, wanted, in a mission, in no showroom.
    bool player(Point& at) {
        const Ped me = playerPed();
        if (!me.valid() || ENTITY::IS_ENTITY_DEAD(me)) return false;
        if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) {
            remember(PED::GET_VEHICLE_PED_IS_USING(me, FALSE));
            return false;
        }
        at = point(whereIs(me));
        if (!roomAt(g_rooms, at)) {  // the rest only matters in a showroom
            g_state = "on";
            return false;
        }
        return PLAYER::GET_PLAYER_WANTED_LEVEL(me) <= 0 && !inMission();
    }

    // The story's runner stops ticking while a mission holds it. Asking searches the scripts' memory: not every frame.
    // It can only be asked on some frames, so an unknown answer is asked again on the next ones, ten at most, and the last
    // known one holds. Before the first one there is no selling.
    bool inMission() {
        if (flowAsked_ && ticks() - flowAsked_ < 1000) return mission_;
        bool ticking = false;
        const bool known = storyTicks(ticking);
        if (!known && ++flowTries_ < 10) return mission_;
        flowTries_ = 0;
        flowAsked_ = ticks();
        if (known) {
            mission_ = !ticking;
            flowKnown_ = true;
        }
        g_state = !flowKnown_ ? "waiting: can't tell whether a mission is on" : mission_ ? "waiting: a mission is on, or the story stands still" : "on";
        if (flowKnown_) return mission_;
        if (!flowSince_) flowSince_ = ticks();
        if (!flowSaid_ && ticks() - flowSince_ > 10000) {
            flowSaid_ = true;
            notice(::say(Words::closed));
        }
        return true;
    }

    // Every car no further than REACH from AT.
    std::vector<Car> around(const Point& at, float reach) const {
        std::vector<Car> cars;
        for (const Entity& e : everyCar()) {
            Car c;
            c.at = point(whereIs(e));
            if (flat(c.at, at) > reach) continue;
            c.id = idOf(e);
            c.model = modelOf(e);
            c.speed = ENTITY::GET_ENTITY_SPEED(e);
            c.occupied = ENTITY::IS_ENTITY_DEAD(e) || VEHICLE::GET_DRIVER_OF_VEHICLE(e).valid();
            for (int seat = 0; seat < 3 && !c.occupied; seat++) c.occupied = VEHICLE::GET_PED_IN_VEHICLE_SEAT(e, seat).valid();
            for (const Entity& o : ours_) c.ours = c.ours || o == e;
            char owner[32] = {};  // bought before the plugin was reloaded: the tag stays on the car
            c.ours = c.ours || (entityOwnerGet(e, owner, sizeof owner) > 0 && (std::string(owner) == OWNER || std::string(owner) == DONE));
            cars.push_back(c);
        }
        return cars;
    }

    long long price(uint64_t model) const {  // -1: not known
        const auto own = g_prices.find(model);
        if (own != g_prices.end()) return own->second;
        for (const ListPrice& p : LIST_PRICES)
            if (p.model == model) return p.price;
        const auto l = g_learned.find(model);
        return l == g_learned.end() ? -1 : valueFrom(l->second);
    }
    static int kind(uint64_t model, int gameClass) {
        for (const ListPrice& p : LIST_PRICES)
            if (p.model == model && p.kind) return p.kind;
        return gameClass == 2 ? 3 : 0;  // the only class of the game's own seen to be right: SUV
    }
    // The scan card says what registering costs but not for which car: it is the one the camera pointed at when it came up.
    void scanned() {
        const Pose eye = eyeNow();
        scan_ = 0;
        if (!std::isfinite(eye.at.x + eye.at.y + eye.at.z + eye.pitch + eye.heading) || std::fabs(eye.pitch) > 1.6f || std::fabs(eye.heading) > 6.4f) {
            char s[120];
            snprintf(s, sizeof s, "price: the camera's place makes no sense: %.1f %.1f %.1f, turned %.2f %.2f", eye.at.x, eye.at.y, eye.at.z, eye.pitch, eye.heading);
            if (!eyeSaid_) log(s);
            eyeSaid_ = true;
            return;
        }
        const float k = std::cos(eye.pitch);
        const std::vector<Car> cars = around(eye.at, 30);
        const Car* c = aimed(cars, eye.at, {-std::sin(eye.heading) * k, std::cos(eye.heading) * k, std::sin(eye.pitch)});
        if (!c) return log("price: can't tell which car was scanned");
        scan_ = c->model;
        scanName_ = title(entity(c->id), c->model);
    }
    static bool listed(uint64_t model) {
        return std::any_of(std::begin(LIST_PRICES), std::end(LIST_PRICES), [&](const ListPrice& p) { return p.model == model; });
    }
    // What the scanned car costs new. The card's own number is remembered for the models the list lacks.
    long long costs(long long registration) {
        const uint64_t model = scan_;
        scan_ = 0;
        if (registration <= 0 || registration > 50000000) return -1;
        const long long known = model ? price(model) : -1, value = valueFrom(registration);
        if (known > 0 && (g_prices.count(model) || listed(model))) {
            // The camera may have pointed at another car than the one scanned: the card's own number then counts
            if (std::abs(known - value) <= std::max(500ll, known / 10) || g_prices.count(model)) return known;
            log("price: the list says " + std::to_string(known) + " for " + scanName_ + ", the card makes it " + std::to_string(value));
            return value;
        }
        if (model && learner_.heard(g_learned, model, registration)) {
            const std::string line = learnedLine(model, registration, scanName_);
            log("price learned: " + line);
            if (!addToFile(L"learned.txt", line)) log("learned.txt could not be written");
        }
        return value;
    }

    // A free spot on the road by the showroom, so the car never lands inside the hall.
    bool place(const Car& beside, Point& at, float& heading) override {
        std::vector<Point> taken;
        for (const Entity& e : everyCar()) taken.push_back(point(whereIs(e)));
        const Point me = point(whereIs(playerPed()));
        static constexpr float AROUND[][2] = {{0, 0}, {20, 0}, {-20, 0}, {0, 20}, {0, -20}, {30, 30}, {-30, 30}, {30, -30}, {-30, -30}};
        const auto isFree = [&](const Point& spot) {
            bool free = flat(spot, me) > 4;
            for (const Point& t : taken) free = free && (flat(spot, t) > 6 || std::fabs(spot.z - t.z) > 5);
            return free;
        };
        for (const auto& a : AROUND) {
            Vector3 road;
            float angle = 0;
            if (!roadNear(vec(beside.at.x + a[0], beside.at.y + a[1], beside.at.z), road, angle) || !std::isfinite(road.x + road.y + road.z + angle)) continue;
            if (std::fabs(road.z - beside.at.z) > 12 || flat(point(road), beside.at) > 90) continue;
            // At its side, out of the traffic's way, when the game knows such a place; else in the lane
            Vector3 side;
            if (roadSide(road, side) && std::isfinite(side.x + side.y + side.z) && flat(point(side), point(road)) < 15 && std::fabs(side.z - road.z) < 3 && isFree(point(side))) {
                at = point(side);
                heading = angle;
                log("a place at the side of the road");
                return true;
            }
            for (float along : {0.0f, 7.0f, -7.0f, 14.0f, -14.0f}) {
                const Point spot{road.x - std::sin(angle) * along, road.y + std::cos(angle) * along, road.z};
                if (!isFree(spot)) continue;
                at = spot;
                heading = angle;
                return true;
            }
        }
        return false;
    }

    bool inside(Id car) override {
        const int hall = hallOf(entity(car));
        const Point at = point(whereIs(entity(car)));
        const Showroom* room = roomAt(g_rooms, at);
        const bool marked = g_podiums.has(room ? room->name : "", at);
        const Shelter over = shelter(entity(car), at);  // for a hall the game has no interior for
        where_ = (room ? room->name : std::string("?")) + ", roof " + (over.roof ? "1" : "0") + ", walls " + std::to_string(over.walls) + " of " + std::to_string(Shelter::WAYS) + ": " +
              (hall          ? "the car is in interior " + std::to_string(hall) + ": it goes to the road"
               : marked      ? "the car is on a podium: it goes to the road"
               : over.hall() ? "the car is under a roof with walls around: it goes to the road"
                             : "the car is outside: it stays where it is");
        log(where_);
        sure_ = hall != 0 || marked;
        return hall != 0 || marked || over.hall();
    }
    bool surely() override { return sure_; }
    // Not at once: once the screen is dark (curtain()).
    void move(Id car, const Point& at, float heading) override {
        away_ = {car, at, heading, 0};
        curtain_.start(ticks());
    }
    // Once a loop, whether the mod is on or not: the dark must end.
    void curtain() {
        const uint64_t now = ticks();
        const int alpha = curtain_.step(now, bool(away_.car));
        if (alpha) drawRect(-0.01f, -0.01f, 1.02f, 1.02f, static_cast<uint32_t>(alpha));  // black, and past every edge: drawn to the edge it left a line of pixels
#ifdef DEALER_SELFTEST
        if (alpha == 255 || alpha < 10) log("SELFTEST dark " + std::to_string(alpha));
#endif
        if (away_.car && !away_.done && (curtain_.dark(now) || !curtain_.on())) {
            if (::exists(entity(away_.car)) && playerPed().valid()) spotAgain();
            put(away_.car, away_.at, away_.heading);
            away_.done = now;
        }
        if (away_.car && away_.done && now > away_.done + 350) {  // once more when the ground there is ready, still in the dark
            const Entity e = entity(away_.car);
            if (!::exists(e)) {  // gone with a loaded save: there is nothing to say
                log("the moved car is gone");
                away_ = {};
                return;
            }
            const bool there = flat(point(whereIs(e)), away_.at) < 5;
            if (!there && !away_.again) {
                log("the car did not move: once more");
                away_.again = true;
                away_.done = now;
                return put(away_.car, away_.at, away_.heading);
            }
            if (there && !VEHICLE::GET_DRIVER_OF_VEHICLE(e).valid()) VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(e, TRUE, 0, TRUE);
            log(there ? "the car stands by the road" : "the car could not be moved");
            away_ = {};
            if (!there) late_ = {e, now, 0, {}};
            notice(::say(there ? Words::waiting : Words::stuck));
        }
        again(now);
    }
    static bool tagged([[maybe_unused]] Entity e) {  // after a loaded save another car may have the same number
#ifdef DEALER_SELFTEST
        return true;  // the simulator keeps no tags
#else
        char owner[32] = {};
        return entityOwnerGet(e, owner, sizeof owner) > 0 && (std::string(owner) == OWNER || std::string(owner) == DONE);
#endif
    }
    // It would not go to the road in the dark: tried again now and then, until it stands there, is driven, or is given up.
    void again(uint64_t now) {
        if (!late_.car.valid() || now < late_.at + AGAIN_MS) return;
        late_.at = now;
        const Entity e = late_.car;
        const Ped me = playerPed();
        if (!::exists(e) || !tagged(e) || VEHICLE::GET_DRIVER_OF_VEHICLE(e).valid()) return late_ = {}, void();
        if (!me.valid() || PED::GET_VEHICLE_PED_IS_USING(me, FALSE) == e) return;
        Car c;
        c.id = idOf(e);
        c.at = point(whereIs(e));
        if (late_.tries && flat(c.at, late_.to) < 5) {
            log("the car stands by the road, at try " + std::to_string(late_.tries));
            late_ = {};
            return notice(::say(Words::waiting));
        }
        if (flat(c.at, point(whereIs(me))) > 100) return;
        if (late_.tries >= TRIES) {
            log("the car is given up: it stays where it is");
            late_ = {};
            return;
        }
        late_.tries++;
        float heading = 0;
        Point to;
        if (!place(c, to, heading)) return;
        late_.to = to;
        put(c.id, to, heading);
    }
    // A bought car's own mark: the car icon. The plain dot is the game's mark of a friend, and the map says so.
    static int carMark(Entity e) {
        const int id = mapMarkerAddForEntity(e, VH_MARKER_FRIENDLY);
        if (id) mapMarkerSprite(id, CAR_ICON);
        return id;
    }
    void put(Id car, const Point& at, float heading) {
        const Entity e = entity(car);
        if (!::exists(e)) return log("the car to be moved is gone");
        ENTITY::SET_ENTITY_COORDS(e, vec(at.x, at.y, at.z + 0.5f), FALSE, FALSE, FALSE, FALSE, 0);
        ENTITY::SET_ENTITY_HEADING(e, heading);
        VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(e, TRUE, 0, TRUE);
#ifdef DEALER_SELFTEST
        static int puts = 0;
        if (fakeCase() == 27 || (fakeCase() == 26 && ++puts < 5)) return log("SELFTEST it would not move");
        g_movedCar = e;
        g_movedTo = vec(at.x, at.y, at.z);
#endif
        char s[100];
        snprintf(s, sizeof s, "the car is moved to %.1f %.1f %.1f", at.x, at.y, at.z);
        log(s);
    }

    void handOver(Id car) override {
        const Entity e = entity(car);
        remember(e);
        if (fresh_.size() >= 16) fresh_.erase(fresh_.begin());
        fresh_.push_back({e});
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE);  // the game would take it away once the player is far
        ENTITY::FREEZE_ENTITY_POSITION(e, FALSE);
        VEHICLE::SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(e, TRUE);
        VEHICLE::SET_VEHICLE_IS_STOLEN(e, FALSE);
        VEHICLE::SET_VEHICLE_UNDRIVEABLE(e, FALSE);
        log("the car's lock was " + std::to_string(VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(e)));
        open(e);
        peel(e);
        entityOwnerSet(e, OWNER);
        keepLine(where_);  // only once it is paid for
        const int marker = carMark(e);
        if (marker) markers_.push_back({e, marker, point(whereIs(e))});
        g_bought++;
    }
    static bool sticker(uint32_t part) { return std::binary_search(std::begin(STICKERS), std::end(STICKERS), part); }
    static std::string partsLine(Entity e) {  // but for the stickers known
        std::vector<uint32_t> parts(512);
        const int n = partsOf(e, parts.data(), static_cast<int>(parts.size()));
        std::string line;
        for (int i = 0; i < std::min(n, 512) && line.size() < 900; i++) {
            char s[12];
            snprintf(s, sizeof s, " %08X", parts[static_cast<size_t>(i)]);
            if (!sticker(parts[static_cast<size_t>(i)])) line += s;
        }
        return line;
    }
    void record(uint64_t model, long long price, Pay from, const std::string& room) override {
        SYSTEMTIME t;
        GetLocalTime(&t);
        char head[100];
        snprintf(head, sizeof head, "%04d-%02d-%02d %02d:%02d | %016llX | %lld | %s | ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
                 static_cast<unsigned long long>(model), price, from == Pay::cash ? "cash" : "BuckMe");
        const std::string line = head + room;
        log("bought: " + line);
        if (!addToFile(L"purchases.txt", line)) log("purchases.txt could not be written");
    }

    // What the card itself can't show. A purchase that went well has its own panel.
    void say(Say what) {
#ifdef DEALER_SELFTEST  // the simulator's command line can't carry Russian
        log("SELFTEST say " + std::to_string(static_cast<int>(what)));
#endif
        switch (what) {
            case Say::nothing:
            case Say::bought:
            case Say::stopped: return;
            case Say::noMoney: return notice(::say(Words::noMoney));
            case Say::noPlace: return notice(::say(Words::noPlace));
            case Say::notPaid: return notice(::say(Words::notPaid));
            case Say::unsure: return notice(::say(Words::unsure));
            case Say::givenBack: return notice(::say(Words::givenBack));
            case Say::notGivenBack: return notice(::say(Words::notGivenBack));
        }
    }

    // Once a loop: a bought car's marker goes when the player gets in.
    void tidy() {
        if (readAt_ && ticks() > readAt_) {  // the game may book it only after the script's answer
            readAt_ = 0;
            log("BuckMe some seconds after the order: " + std::to_string(moneyNow(VH_MONEY_CHECKING)));
        }
        if ((markers_.empty() && fresh_.empty()) || ticks() - tidied_ < 500) return;
        tidied_ = ticks();
        const Ped me = playerPed();
        const bool driving = me.valid() && PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE);
        const Entity in = driving ? PED::GET_VEHICLE_PED_IS_USING(me, FALSE) : Entity{};
        fresh_.erase(std::remove_if(fresh_.begin(), fresh_.end(), [&](const Fresh& f) { return !::exists(f.car) || f.car == in; }), fresh_.end());
        for (Fresh& f : fresh_) {  // until he is in it the game may lock it again
            const int lock = VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(f.car);
            if (lock > 1 && lock != f.lock) log("the car's lock was " + std::to_string(lock) + " again");
            f.lock = lock;
            open(f.car);
            if (f.looks < 3) {
                f.looks++;
                if (!peel(f.car)) f.looks = 3;
            }
        }
        for (size_t i = markers_.size(); i-- > 0;)
            if (!stillThere(markers_[i]) || markers_[i].car == in) {
                takeMarker(markers_[i]);
                markers_.erase(markers_.begin() + static_cast<std::ptrdiff_t>(i));
            }
    }
    void leave() {
        if (away_.car && (!away_.done || (::exists(entity(away_.car)) && flat(point(whereIs(entity(away_.car))), away_.at) >= 5))) put(away_.car, away_.at, away_.heading);  // paid for: it must not stay on its podium
        away_ = {};
        late_ = {};
        for (Marker& m : markers_) {
            stillThere(m);
            takeMarker(m);
        }
        markers_.clear();
        fresh_.clear();
        readAt_ = 0;
    }
private:
    struct Away {
        Id car;
        Point at;
        float heading = 0;
        uint64_t done = 0;  // when it was moved
        bool again = false;
    };
    // A line up, and lines all round a little above the cars, which don't count themselves.
    static Shelter shelter(Entity e, const Point& at) {
        Shelter s;
        const Point from{at.x, at.y, at.z + 1};
        s.roof = blocked(from, {from.x, from.y, from.z + Shelter::UP}, e);
        for (int i = 0; s.roof && i < Shelter::WAYS; i++) {
            const float turn = static_cast<float>(i) * 6.2831853f / Shelter::WAYS;
            s.walls += blocked(from, {from.x + std::cos(turn) * Shelter::AROUND, from.y + std::sin(turn) * Shelter::AROUND, from.z}, e);
        }
        return s;
    }
    struct Fresh {
        Entity car;
        int lock = 0;
        int looks = 0;  // how often its stickers were looked for since
    };
    // Some seconds have gone since the spot was chosen: a car may have stopped there.
    void spotAgain() {
        bool free = true;
        for (const Entity& e : everyCar()) {
            const Point p = point(whereIs(e));
            free = free && (idOf(e) == away_.car || flat(p, away_.at) > 4 || std::fabs(p.z - away_.at.z) > 5);
        }
        Car c;
        c.id = away_.car;
        c.at = point(whereIs(entity(away_.car)));
        Point at;
        float heading = 0;
        if (free || !place(c, at, heading)) return;
        log("the spot was taken meanwhile: another one");
        away_.at = at;
        away_.heading = heading;
    }
    struct Marker {
        Entity car;
        int id;
        Point at;  // where the car was last
        bool there = true;
    };
    static bool stillThere(Marker& m) {
        m.there = ::exists(m.car);
        if (m.there) m.at = point(whereIs(m.car));
        return m.there;
    }
    // Without its car the marker stays where the car was. One that isn't there went with a loaded save, and its number may be
    // the game's own marker by now.
    static void takeMarker(const Marker& m) {
        if (m.there || flat(point(HUD::GET_BLIP_COORDS(m.id)), m.at) < 5) mapMarkerRemove(m.id);
    }

    // The doors, and what makes a car without its key be broken into and its engine be hacked
    static void open(Entity e) {
        VEHICLE::SET_VEHICLE_ALARM(e, FALSE);
        for (uint64_t what : {NEVER_UNLOCKS, NEEDS_KEYS, NEEDS_HOTWIRE})
            if (hasNative(what)) vh::invoke<void>(what, e, FALSE);
        VEHICLE::SET_VEHICLE_DOORS_LOCKED(e, 1);  // 1: open
        const Ped me = playerPed();
        if (me.valid() && hasNative(LOCKED_FOR_PED)) vh::invoke<void>(LOCKED_FOR_PED, e, me, FALSE);
    }
    // The slots of a showroom's banner, price and window sticker, of the stickers on the windows and of those on the body: the
    // ones a car came with have no name in the game's parts list (a Lowline's sticker pack, 2026-12-29). Not the badge's slot, nor paint.
    static constexpr uint32_t STICKER_SLOTS[] = {0x87367F06, 0x6C5A65DF, 0x0E13A5CB, 0xB341236F, 0xAE6293FD, 0x574AC2CD,
                                                 0xD1588A4A, 0xCA4AD6F8, 0x22C10B34, 0x655AFDAE, 0xA8729566, 0x97B2584C,   // pack, stickers, sticker, tail, headlights, spoiler
                                                 0x9128A436, 0x12E67559, 0x9D8534A4, 0x90F3C780, 0x24976C6B};              // rear window decals
    // Takes the stickers off. True when there were any; the log says what is left, to find one the list lacks.
    static bool peel(Entity e) {
        std::vector<uint32_t> parts(512);
        const int n = std::max(0, partsOf(e, parts.data(), static_cast<int>(parts.size())));  // below 0: the list can't be told, the slots may
        parts.resize(std::min(static_cast<size_t>(n), parts.size()));
        int off = 0, kept = 0;
        for (uint32_t part : parts)
            if (sticker(part)) partOff(e, part) ? off++ : kept++;
        std::string where;
        for (uint32_t slot : STICKER_SLOTS) {
            const uint32_t part = partIn(e, slot);
            if (!part || part == 0xFFFFFFFF) continue;
            partOff(e, part) ? off++ : kept++;
            char s[30];
            snprintf(s, sizeof s, " %08X in %08X", part, slot);
            where += s;
        }
        log("stickers: " + std::to_string(off) + " taken off, " + std::to_string(kept) + " would not go;" + (off + kept ? " by their slot:" + where : " other parts:" + partsLine(e)));
        return off + kept > 0;
    }

    void remember(Entity e) {
        if (!e.valid()) return;
        for (const Entity& o : ours_)
            if (o == e) return;
        if (ours_.size() >= 64) ours_.erase(ours_.begin());
        ours_.push_back(e);
    }

    static std::vector<Entity> everyCar() {
        std::vector<Entity> all(1024);
        const int n = allCars(all.data(), static_cast<int>(all.size()));
        all.resize(n < 0 ? 0 : std::min(static_cast<size_t>(n), all.size()));
        return all;
    }

    static std::string title(Entity e, uint64_t model) {  // for the user's files only: the screen has the game's own words
        std::string raw;
        const std::string name = carName(e, model, labelText, raw);
        return name.empty() ? "?" : name;
    }

    std::vector<Entity> ours_;
    Away away_;
    Curtain curtain_;
    std::vector<Marker> markers_;
    static constexpr uint64_t AGAIN_MS = 5000;
    static constexpr int TRIES = 12;
    struct Late {
        Entity car;
        uint64_t at;
        int tries;
        Point to;
    };
    Late late_{};
    std::string where_;  // where the car stood that is being bought
    bool sure_ = true;
    uint64_t readAt_ = 0;  // when BuckMe is read once more after an order, for the log
    std::vector<Fresh> fresh_;  // he hasn't been in them yet
    int order_ = 0;
    const Box* answers_ = nullptr;
    std::string scanName_;
    uint64_t scan_ = 0;  // the model scanned last, until its cost is known
    Learner learner_;
    bool eyeSaid_ = false;
    bool mission_ = true, flowSaid_ = false, flowKnown_ = false;
    int flowTries_ = 0;
    uint64_t flowAsked_ = 0, flowSince_ = 0, tidied_ = 0;
};

static RealGame g_game;
static Shop g_shop(g_game);
