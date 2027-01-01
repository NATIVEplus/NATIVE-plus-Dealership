// Looking at the car the player walked up to and buying it: our camera around it, and what was pressed. The card and the game's
// buttons are shown by scripts/dealership_inspect.luau (box.h says how the two talk).
#pragma once
#include "blur.h"
#include "box.h"
#include "deal.h"
#include "fade.h"
#include "greet.h"
#include "orbit.h"
#include "sound.h"

// Named in VISE's profile, without a wrapper of their own in natives.h (or with a wrong one).
static constexpr uint64_t MAKE_OF_MODEL = 0xC25D404CF77FA2CDull, NAME_OF = 0x987CB4E695EEC1BFull, CLASS_OF = 0xB9A1D69F41F0839Eull, SEATS_OF_MODEL = 0x00C5E83C65A878C9ull;
static constexpr uint32_t LOOK_LR = joaat("INPUT_LOOK_LR"), LOOK_UD = joaat("INPUT_LOOK_UD");
// What the player could do by accident with the same buttons. Names as in the engine's older games; not proven here.
static constexpr uint32_t QUIET[] = {joaat("INPUT_MOVE_LR"), joaat("INPUT_MOVE_UD"), joaat("INPUT_ENTER"), joaat("INPUT_JUMP"), joaat("INPUT_SPRINT"),
                                     joaat("INPUT_ATTACK"), joaat("INPUT_AIM"), joaat("INPUT_RELOAD"), joaat("INPUT_COVER"), joaat("INPUT_DUCK"),
                                     joaat("INPUT_MELEE_ATTACK"), joaat("INPUT_LOOK_BEHIND")};
static constexpr int EASE_MS = 650;
static constexpr float STRAYED = 8;  // metres from where he stood as the view began: a place to rest is nearer
static constexpr float NEARBY = 150;            // metres outside a showroom where the script is made ready: in time for who drives in fast
static constexpr float CLOSE_BY = 20;            // and where the sounds and the blur are, needed only on foot inside
static constexpr uint64_t BOX_STAYS_MS = 30000;  // after the player left
static constexpr uint64_t DONE_MS = 7000;        // the panel of a finished purchase stays this long

#ifdef DEALER_SELFTEST
static Point g_cams[64];
static int g_camsMade = 0;
static int newCam(const Point& p) {
    g_cams[++g_camsMade] = p;
    return g_camsMade;
}
static bool camThere(int id) { return !(fakeCase() == 9 && g_time > 6000 && id <= Box::TOTAL); }
static Point camAt(int id) { return g_cams[id]; }
static void moveCam(int id, const Point& p) { g_cams[id] = p; }
static void dropCam(int id) { log("SELFTEST camera " + std::to_string(id) + " gone"); }
static bool tellScript(const int* ids, int count, const std::vector<std::string>& names) {
    log("SELFTEST the script is told of " + std::to_string(count) + " cameras");
    if (!count) g_camsMade = 0;  // the script finds the next box at the same numbers
    if (!names.empty()) log("SELFTEST " + boxModule(ids, count, "en", names));
    return true;
}
// The script's part: what it would press, one after the other, and the answer about an order.
static void playScript() {
    if (fakeCase() == 7 || g_cams[1].z != Box::MINE) return;
    static int events = 0, last = 0, done = 0, seen = 0;
    static uint64_t at = 0;
    static constexpr int CASH[] = {LOOK, BUY, BACK, BUY, BY_CASH}, BANK[] = {LOOK, BUY, BY_BANK}, LEAVES[] = {LOOK, BACK}, STAYS[] = {LOOK};
    static constexpr int NEEDS[] = {0, 1, 2, 3, 3, 3};  // the mode a press belongs to; BACK: any view
    const int which = fakeCase(), mode = static_cast<int>(g_cams[1].y), order = static_cast<int>(g_cams[2].z);
    const bool bank = which == 1 || which == 3 || which == 12 || which == 13, stays = which == 6 || which == 9 || which == 10 || which == 15 || which == 16, leaves = which == 5;
    const int* plan = stays ? STAYS : leaves ? LEAVES : bank ? BANK : CASH;
    const int count = which == 25 || which == 14 ? 0 : stays ? 1 : leaves ? 2 : bank ? 3 : 5;  // 14, 25: it is there, and nothing is pressed
    if (order && order != seen) {  // 3: it won't; 12: taken, but no word of it; 13: neither
        seen = order;
        if (which != 3 && which != 13) g_fakeBank -= static_cast<int64_t>(g_cams[2].x) + static_cast<int64_t>(g_cams[2].y) * 65536;
        if (which < 12) events++, last = order * 10 + (which == 3 ? REFUSED : PAID);
    } else if (done < count && g_time > at + 400 && (plan[done] == BACK ? mode > 1 : mode == NEEDS[plan[done]])) {
        events++, at = g_time;
        last = plan[done++];
    }
    g_cams[Box::SENT + 1] = {g_cams[Box::SENT + 1].x + 1, static_cast<float>(events), static_cast<float>(last)};
    if (which == 6) g_cams[Box::SENT + 2] = {g_time > 7000 ? 10.5f : 0.5f, mode >= 2 ? 10.0f : 0.0f, Box::THEIRS};
}
#else
static int newCam(const Point& p) { return CAM::CREATE_CAMERA_WITH_PARAMS(joaat("DEFAULT_SCRIPTED_CAMERA"), vec(p.x, p.y, p.z), vec(0, 0, 0), 50.0f, FALSE, 2); }
static bool camThere(int id) { return CAM::DOES_CAM_EXIST(id) != FALSE; }
static Point camAt(int id) { return point(CAM::GET_CAM_COORD(id)); }
static void moveCam(int id, const Point& p) { CAM::SET_CAM_COORD(id, vec(p.x, p.y, p.z), FALSE); }
static void dropCam(int id) { CAM::DESTROY_CAM(id, FALSE); }
static bool tellScript(const int* ids, int count, const std::vector<std::string>& names) {
    const std::string module = boxModule(ids, count, LANG_CODES[static_cast<int>(language())], names);
    return handOver(L"dealership_inspect.luau", L"lib\\dealership_box.luau", module, "\n-- box: ", count ? GetTickCount() : 0);
}
#endif

static bool keyDown(int vk) {
#ifdef DEALER_SELFTEST
    return vk == 0;
#else
    DWORD process = 0;
    const HWND w = GetForegroundWindow();
    return w && GetWindowThreadProcessId(w, &process) && process == GetCurrentProcessId() && (GetAsyncKeyState(vk) & 0x8000);
#endif
}

class RealBox : public BoxGame {
public:
    int make(const Point& p) override { return newCam(p); }
    bool there(int id) override { return camThere(id); }
    Point get(int id) override { return camAt(id); }
    void put(int id, const Point& p) override { moveCam(id, p); }
    void destroy(int id) override { dropCam(id); }
    bool tell(const int* ids, int count) override {
        if (count) {
            toldIn = language();
            names = letteredNames(g_rooms);
        }
        return tellScript(ids, count, count ? names : std::vector<std::string>());
    }
    Lang toldIn = Lang::en;  // the language the script was told
    std::vector<std::string> names;  // and the showrooms without a sign of their own
    void note(const char* line) override { log(line); }
};
static RealBox g_boxGame;

// What the player's character does while a car is looked at: the rest the game itself begins when circle (B) is held on foot. Its kind
// was read while the player rested so (ListenProbe 0.2). Holding the button for the player doesn't begin it, tried in five ways, so
// the kind is asked for by its number. If the game won't: one of its scenarios for people on foot, picked at random.
class Rest {
public:
    void begin(Ped me) {
        if (ending_ && me == who_ && rests()) TASK::CLEAR_PED_TASKS_IMMEDIATELY(me, FALSE, FALSE);  // the last one, still ending: it would pass for the new one
        who_ = me;
        ending_ = 0;
        tries_ = again_ = dropped_ = 0;
        told_ = false;
        named_ = 0;
        on_ = true;
        size_t n = static_cast<size_t>(ticks() / 7) % std::size(KINDS);
        if (KINDS[n] == other_) n = (n + 1) % std::size(KINDS);  // not the same twice in a row
        other_ = KINDS[n];
        kind_ = REST;
        ask();
    }
    // Once a loop. The game sometimes doesn't take the task at once (notebook/functions.md).
    void step() {
        if (!who_.valid() || (!on_ && !ending_) || ticks() < next_) return;
        if (!(playerPed() == who_) || !free()) return on_ ? void() : forget();
        const bool does = rests();
        if (on_) {
            if (does) {
                if (named_ != kind_) log("the character rests: " + hex(kind_) + ", asked " + std::to_string(tries_) + " times");
                told_ = true;
                named_ = kind_;
                tries_ = 0;  // lost later: asked for anew
                next_ = ticks() + 700;
            } else if (told_ && ++again_ > 6) {
                log("the character lost his rest too often");
                next_ = ~0ull;
            } else if (tries_ >= 5) {
                log("the character would not rest: " + hex(kind_) + ", asked 5 times");
                next_ = ~0ull;
            } else {
                if (told_ && !tries_ && ticks() < asked_ + 2500) dropped_++;  // taken, and dropped at once
                if (kind_ == REST && (tries_ == 2 || dropped_ == 2)) {
                    log(tries_ == 2 ? "the character would not take the game's own rest" : "the character drops the game's own rest");
                    kind_ = other_;
                }
                ask();
            }
        } else if (!does) {
            forget();
        } else if (ticks() > ending_ + 2500) {  // he must be free to walk
            log("the character was still resting: stopped at once");
            stop(true);
        } else next_ = ticks() + 200;
    }
    void end(bool smooth) {
        if (!on_ && (smooth || !ending_)) return;
        on_ = false;
        if (!free()) return forget();
        if (!rests() && ticks() > asked_ + 400) return forget();  // it never began: what he does now is not ours to stop
        if (playerPed() == who_) return stop(!smooth);
        stop(false);  // the player is the other one now: this one is let go, and that is all
        forget();
    }

private:
    bool rests() const {
#ifdef DEALER_SELFTEST
        if (fakeCase() == 15) return on_ && ticks() < asked_ + 900;  // taken each time, and lost
#endif
        return TASK::PED_HAS_USE_SCENARIO_TASK(who_) != FALSE;
    }
    // Not in a car nor getting into one, and alive; after a loaded save he isn't there at all.
    bool free() const { return exists(who_) && !ENTITY::IS_ENTITY_DEAD(who_) && !PED::GET_VEHICLE_PED_IS_USING(who_, FALSE).valid(); }
    static std::string hex(Hash h) {
        char s[12];
        snprintf(s, sizeof s, "%08X", static_cast<unsigned>(h));
        return s;
    }
    void ask() {
        tries_++;
        asked_ = ticks();
        next_ = asked_ + 400;
        TASK::TASK_START_SCENARIO_IN_PLACE_HASH(who_, kind_, -1, TRUE, 0, ENTITY::GET_ENTITY_HEADING(who_), FALSE);
    }
    void stop(bool atOnce) {
        if (atOnce) {
            TASK::CLEAR_PED_TASKS_IMMEDIATELY(who_, FALSE, FALSE);
            return forget();
        }
        TASK::CLEAR_PED_TASKS(who_, FALSE, FALSE);  // with the end of its movement
        ending_ = ticks();
        next_ = ending_ + 200;
    }
    void forget() {
        who_ = Ped{};
        on_ = false;
        ending_ = 0;
    }
    static constexpr Hash REST = 0x0CD5A298;
    // stand (two kinds), smoke, drink, eat. None with a phone: a phone that is out ends the view.
    static constexpr Hash KINDS[] = {0xC6315488, 0x219B88D6, 0x53C5566F, 0x68AA60CB, 0xA399EA23};
    Ped who_{};
    Hash kind_ = 0, other_ = 0, named_ = 0;
    int tries_ = 0, again_ = 0, dropped_ = 0;
    bool on_ = false, told_ = false;
    uint64_t next_ = 0, ending_ = 0, asked_ = 0;
};

class Inspect {
public:
    void step(bool on) {
        idle_.step();
        fade_.step();
        if (!on && !viewing_ && !cam_ && now_() >= doneUntil_) {
            blur::step(false);
            sounds_.close();
            return box_.close();
        }
        const Ped me = playerPed();
        const uint64_t now = now_();
        dt_ = static_cast<float>(now - last_) / 1000;
        const bool jumped = who_.valid() && (!(me == who_) || dt_ > 2);
        last_ = now;
        keepBox(on, me);
        if (who_.valid() && !(me == who_)) exists(who_) ? sounds_.close() : sounds_.forget();  // the other character, or a loaded save
        else sounds_.step(closeBy(now));
        const bool card = box_.shown(), page = box_.turned();
        if (viewing_ && dt_ < 2 && (card || page)) sounds_.play(card ? Sounds::CARD : Sounds::PAGE);
        blur::step(on && closeBy(now));
        if (jumped && box_.event()) log("a press from before a pause is left out");
        if (cam_ && !viewing_ && now >= destroyAt_) destroyCamera();
        if (viewing_ || now < quietUntil_)
            for (uint32_t action : QUIET) PAD::DISABLE_CONTROL_ACTION(0, action, TRUE);
        if (viewing_) {
            const char* why = !on ? "turned off" : !(me == who_) ? "another player" : stopReason(me);
            if (why) end(why, me == who_ && dt_ < 2);
            else view();
        } else {
            if (!(me == who_) || PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) doneUntil_ = 0;
            who_ = me;
            if (now < doneUntil_) return box_.send(done_);
            if (on && !cam_ && now >= rest_) approach(me);
            else car_ = Id{};
            if (!car_) box_.send(Message{});
        }
    }

    // smooth: the camera goes back in an ease; else at once, as when the plugin goes.
    void end(const char* why, bool smooth) {
        if (g_shop.waiting()) {  // the money may be gone already
            if (playerPed() == who_) finish(g_shop.stop());
            else g_shop.forget();
        }
        if (box_.alive(now_())) box_.send(Message{});
        if (!viewing_) {
            if (!smooth) {
                destroyCamera();
                idle_.end(false);
                fade_.drop();
            }
            return;
        }
        viewing_ = paying_ = false;
        log(std::string("view ended: ") + why);
        CAM::RENDER_SCRIPT_CAMS(FALSE, smooth, smooth ? EASE_MS : 0, TRUE, FALSE, 0);
        if (smooth) destroyAt_ = now_() + EASE_MS + 100;
        else destroyCamera();
        if (exists(who_)) {
            ENTITY::FREEZE_ENTITY_POSITION(who_, FALSE);
            if (hidden_) ENTITY::SET_ENTITY_VISIBLE(who_, TRUE);
        }
        idle_.end(smooth);
        if (!smooth) fade_.drop();
        hidden_ = false;
        car_ = Id{};
        rest_ = now_() + 1000;
        quietUntil_ = now_() + 400;  // the button that ended it is still down
    }

    bool viewing() const { return viewing_; }
    // For the sign at the entrance: nothing else is shown, and the script is there
    bool idle() const { return !viewing_ && !cam_ && now_() >= doneUntil_; }
    // Which number the script knows this showroom's sign by; 0: it can't draw it now
    int signFor(const std::string& name) const { return box_.alive(now_()) ? numberOf(name, g_boxGame.names) : 0; }
    void sign(int which) { box_.sign(which); }
    void close() {
        blur::leave();
        sounds_.close();
        box_.close();
    }

private:
    static uint64_t now_() { return ticks(); }
    bool closeBy(uint64_t now) const { return nearAt_ && closeAt_ && now < closeAt_ + BOX_STAYS_MS; }
    // The script is only made ready near a showroom: its cameras are not in the game's way anywhere else.
    void keepBox(bool on, Ped me) {
        const uint64_t now = now_();
        if (on && me.valid() && now >= nearAsked_ + LOOK_MS) {
            nearAsked_ = now;
            const Point at = point(whereIs(me));
            for (const Showroom& r : g_rooms) {
                const float d = flat(r.at, at) - r.radius;
                if (d > NEARBY || !textsThere()) continue;
                nearAt_ = now;
                if (d <= CLOSE_BY) closeAt_ = now;
            }
        }
        if (viewing_ || now < doneUntil_) nearAt_ = closeAt_ = now;
        if (nearAt_ && (on || viewing_ || now < doneUntil_) && now < nearAt_ + BOX_STAYS_MS) {
            if (box_.alive(now) && !viewing_ && now >= doneUntil_ && g_boxGame.toldIn != language()) {
                log("the game's language is another one: the script is told anew");
                box_.close();
            } else if (box_.alive(now) && !viewing_ && now >= doneUntil_ && now >= namesAsked_ + 1000) {
                namesAsked_ = now;
                if (g_boxGame.names != letteredNames(g_rooms)) {
                    log("the list of showrooms is another one: the script is told anew");
                    box_.close();
                }
            }
            const bool open = box_.keep(now);
            if (!openSince_) openSince_ = now;
            if (box_.alive(now) || dt_ > 2) openSince_ = now;  // or a pause: the script gets its time again
            if (now > openSince_ + 15000 && !silentSaid_) {
                silentSaid_ = true;
                log(open ? "dealership_inspect.luau does not answer: is VISE there, and are its scripts on?" : "no box for dealership_inspect.luau");
                notice(::say(Words::noScript));
            }
        } else {
            box_.close();
            openSince_ = nearAt_ = 0;
        }
    }

    // Null while the view may go on.
    const char* stopReason(Ped me) const {
        const Entity car = entity(car_);
        if (!me.valid() || ENTITY::IS_ENTITY_DEAD(me)) return "the player died";
        if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return "the player got into a car";
        if (PLAYER::GET_PLAYER_WANTED_LEVEL(me) > 0) return "wanted";
        if (!exists(car)) return "the car is gone";
        const Point at = point(whereIs(me));
        if (!g_shop.waiting() && std::hypot(flat(at, stood_), at.z - stood_.z) > STRAYED) return "the player walked away";
        if (VEHICLE::GET_DRIVER_OF_VEHICLE(car).valid() || ENTITY::GET_ENTITY_SPEED(car) > 1) return "the car is driven away";
        if (g_game.inMission()) return "a mission is on";
        if (!CAM::DOES_CAM_EXIST(cam_)) return "the game took the camera";
        // These two are not proven: they count only when they said no as the view began
        if (!phoneAtFirst_ && phoneOut(me)) return "the phone is out";
        if (!darkAtFirst_ && CAM::IS_SCREEN_FADED_OUT()) return "the screen went dark";
        return nullptr;
    }
    static bool phoneOut(Ped me) { return PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) != FALSE; }

    void approach(Ped me) {
        if (now_() >= looked_ + LOOK_MS) {
            looked_ = now_();
            car_ = nearest();
        }
        if (car_ && !exists(entity(car_))) car_ = Id{};
        if (!box_.alive(now_())) return;
        const bool held = box_.event() == LOOK;
        if (!car_) {
            if (held) log("the button was held, but the car is no longer for sale from here");
            return;
        }
        Message m;
        m.mode = 1;
        box_.send(m);
        if (held) {
            log("the button was held");
            begin(me);
        }
    }

    Id nearest() {
        Point at;
        const bool may = g_game.player(at);
        if (autosaveRunning() == 1) return Id{};
        if (!may) {
            explain(false);
            return Id{};
        }
        if (!roomAt(g_rooms, at)) return Id{};
        const std::vector<Car> cars = g_game.around(at, REACH);
        const Car* best = nullptr;
        for (const Showroom& r : g_rooms) {  // the borders of two neighbours may overlap
            const Car* c = within(r, at) ? pickCar(cars, r, at) : nullptr;
            if (!c || (best && flat(c->at, at) >= flat(best->at, at))) continue;
            best = c;
            room_ = r;
        }
        if (!best) {
            explain(true);
            return Id{};
        }
        found_ = *best;
        return best->id;
    }

    // Beside a car that isn't for sale, in or near a showroom: the log says why once, and the car's parts.
    void explain(bool may) {
        const Ped me = playerPed();
        if (!me.valid() || PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return;
        const Point at = point(whereIs(me));
        const Showroom* closest = nullptr;
        for (const Showroom& r : g_rooms)
            if (flat(r.at, at) < r.radius + 100 && (!closest || flat(r.at, at) < flat(closest->at, at))) closest = &r;
        if (!closest) return;
        const std::vector<Car> cars = g_game.around(at, 3);
        const Car* best = nullptr;
        for (const Car& c : cars)
            if (!c.ours && (!best || flat(c.at, at) < flat(best->at, at))) best = &c;
        if (!best || best->occupied || best->speed > 0.3f) return;
        bool in = false;  // inside a border, whatever the height
        for (Showroom r : g_rooms) {
            r.at.z = 0;
            in = in || within(r, best->at);
        }
        const int why = !in ? 0 : !roomAt(g_rooms, best->at) ? 1 : !roomAt(g_rooms, at) ? 2 : may ? 1 : 3;
        static constexpr const char* WHY[] = {"it stands outside the border", "it stands on another level", "the player stands outside the border", "the player can't buy now"};
        const std::pair<Id, int> said{best->id, why};
        if (std::any_of(explained_.begin(), explained_.end(), [&](const auto& e) { return e.first == said.first && e.second == why; })) return;
        if (explained_.size() >= 100) explained_.clear();
        explained_.push_back(said);
        log(std::string("not for sale: ") + WHY[why] + "; " + std::to_string(static_cast<int>(flat(closest->at, best->at))) + " m from the middle of " + closest->name + ", whose border reaches " +
            std::to_string(static_cast<int>(closest->radius)) + " m; parts:" + RealGame::partsLine(entity(best->id)));
    }

    Point centre() const {
        Point c = point(whereIs(entity(car_)));
        c.z += 0.25f;
        return c;
    }

    // Everything the card says of the car. It doesn't change while it is looked at, but for the money.
    void learn() {
        const Entity car = entity(car_);
        const uint64_t model = modelOf(car);
        m_ = Message{};
        m_.name = vh::invoke<uint32_t>(NAME_OF, car);
        m_.make = vh::invoke<uint32_t>(MAKE_OF_MODEL, model);
        const int own = vh::invoke<int>(CLASS_OF, car);
        m_.kind = g_game.kind(model, own);
        const int others = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car);  // without the driver
        m_.seats = 0;  // the game's number counts more than the seats (a two-seater has 8 by it): the card leaves them out
        const int seats = vh::invoke<int>(SEATS_OF_MODEL, model);
        const float speed = VEHICLE::GET_VEHICLE_ESTIMATED_MAX_SPEED(car), pull = VEHICLE::GET_VEHICLE_ACCELERATION(car, 0);
        if (std::isfinite(speed) && speed > 1 && speed < 200) {
            m_.top = static_cast<int>(speed * 3.6f + 0.5f);
            m_.speed = std::min(100, static_cast<int>(speed / FASTEST * 100 + 0.5f));
        }
        if (std::isfinite(pull) && pull > 0.05f && pull < 0.8f) m_.pull = std::min(100, static_cast<int>(pull / QUICKEST * 100 + 0.5f));
        float mass = 0;
        if (vehicleHandlingGet(car, VH_HANDLING_MASS, &mass) && std::isfinite(mass) && mass > 50 && mass < 60000) m_.mass = static_cast<int>(mass / 10 + 0.5f) * 10;
        const auto who = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(0));
        m_.buyer = who == 0x072B3FF4 ? 1 : who == 0xD058819F ? 2 : 0;
        price_ = g_game.price(model);
        m_.price = shown(price_);
        char s[240];
        snprintf(s, sizeof s, "the car: model %016llX, make %08X, name %08X, class %d, passengers %d, seats of the model %d, %.1f m/s, acceleration %.3f, %.0f kg, price %lld",
                 static_cast<unsigned long long>(model), m_.make, m_.name, own, others, seats, speed, pull, mass, price_);
        log(s);
    }
    void count() {
        const long long bank = g_game.balance(Pay::bank), cash = g_game.balance(Pay::cash);
        m_.bank = shown(bank);
        m_.cash = shown(cash);
        m_.canBank = price_ > 0 && bank >= price_;
        m_.canCash = price_ > 0 && cash >= price_;
    }
    static uint32_t shown(long long money) { return static_cast<uint32_t>(std::clamp(money, 0ll, 0xFFFFFFFFll)); }

    void begin(Ped me) {
        const Point c = centre();
        orbit_.begin(c, point(CAM::GET_GAMEPLAY_CAM_COORD()));
        walls_ = 0;
        if (g_settings.walls) orbit_.place(room(c), point(ENTITY::GET_ENTITY_FORWARD_VECTOR(entity(car_))));
        const Pose p = orbit_.pose(c);
        cam_ = CAM::CREATE_CAMERA_WITH_PARAMS(joaat("DEFAULT_SCRIPTED_CAMERA"), vec(p.at.x, p.at.y, p.at.z), vec(p.pitch, 0, p.heading), 50.0f, TRUE, 2);
        if (!cam_) {
            rest_ = now_() + 3000;
            return log("the game made no camera");
        }
        CAM::SET_CAM_ACTIVE(cam_, TRUE);
        CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, EASE_MS, TRUE, FALSE, 0);
        ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);
        idle_.begin(me);
        viewing_ = true;
        who_ = owner_ = me;
        since_ = money_ = now_();
        stood_ = point(whereIs(me));
        phoneAtFirst_ = phoneOut(me);
        darkAtFirst_ = CAM::IS_SCREEN_FADED_OUT() != FALSE;
        learn();
        count();
        paying_ = false;
        exitHeld_ = 0;
        log("view began in " + room_.name);
    }

    void view() {
        turn();
        const Point c = centre();
        const Point nose = point(ENTITY::GET_ENTITY_FORWARD_VECTOR(entity(car_)));
        orbit_.step(dt_, g_settings.walls ? room(c) : Orbit::AWAY, &nose);
        const Pose p = orbit_.pose(c);
        CAM::SET_CAM_COORD(cam_, vec(p.at.x, p.at.y, p.at.z), FALSE);
        CAM::SET_CAM_ROT(cam_, vec(p.pitch, 0, p.heading), 2, FALSE);
        fade_.look(p.at, car_, c);
        if (now_() < since_ + EASE_MS) return;
        // He stays in the picture, but for the moment when the camera would look out of his head.
        const Point him = point(whereIs(who_));
        const float close = std::hypot(flat(him, p.at), him.z - p.at.z);
        if (hidden_ ? close > 1.4f : close < 1.1f) {
            hidden_ = !hidden_;
            ENTITY::SET_ENTITY_VISIBLE(who_, !hidden_);
        }
        answer();
    }

    // The right stick as the script sees it, or the look as the game does; A and D always work.
    void turn() {
        const float x = box_.x(), y = box_.y(), lr = PAD::GET_CONTROL_NORMAL(0, LOOK_LR), ud = PAD::GET_CONTROL_NORMAL(0, LOOK_UD);
        const float keys = (keyDown('D') ? 1.0f : 0.0f) - (keyDown('A') ? 1.0f : 0.0f), t = std::min(dt_, 0.1f);
        if (std::hypot(x, y) > 0.2f) orbit_.turn(x * 2.2f * t, y * 1.3f * t);
        else if (keys != 0) orbit_.turn(keys * 1.8f * t, 0);
        else if (std::hypot(lr, ud) > 0.001f) orbit_.turn(std::clamp(lr * 0.12f, -0.1f, 0.1f), std::clamp(-ud * 0.08f, -0.06f, 0.06f));
    }

    // How far the camera may stand before the first wall. Cars don't count (they are seen through), nor do leaves and thin things.
    // The same line test works in the user's Ober mod.
    float room(const Point& c) {
        static constexpr int MAP_AND_OBJECTS = 1 + 16;
        Point ends[Orbit::RAYS];
        orbit_.rays(c, ends);
        float free[Orbit::RAYS];
        for (int i = 0; i < Orbit::RAYS; i++) {
            const Point& to = ends[i];
            free[i] = 1;
            const int test = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(vec(c.x, c.y, c.z), vec(to.x, to.y, to.z), MAP_AND_OBJECTS, entity(car_), 4);
            if (!test) continue;
            alignas(16) uint32_t hit[16] = {};
            alignas(16) float end[16] = {}, normal[16] = {};
            alignas(16) uint64_t what[8] = {};
            const Hash state = SHAPETEST::GET_SHAPE_TEST_RESULT(test, reinterpret_cast<Any>(hit), reinterpret_cast<Any>(end), reinterpret_cast<Any>(normal), reinterpret_cast<Any>(what), FALSE);
            bool met = state == 2 && hit[0];
            const Entity thing{what[0], what[1]};
            if (met && thing.valid() && exists(thing) && (ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(thing, who_) || ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(thing, entity(car_)))) met = false;  // the bottle in the character's hand
            const float d = std::hypot(std::hypot(end[0] - c.x, end[1] - c.y), end[2] - c.z), whole = std::hypot(std::hypot(to.x - c.x, to.y - c.y), to.z - c.z);
            if (walls_ < (met ? 2 : 1)) {  // the first test, and the first thing met
                walls_ = met ? 2 : 1;
                char s[120];
                snprintf(s, sizeof s, "camera: test %d, state %u, hit %u, at %.2f m of %.2f", test, static_cast<unsigned>(state), hit[0], met ? d : 0.0f, whole);
                log(s);
            }
            if (met && std::isfinite(d) && d > 0.1f && d < whole) free[i] = d / whole;
        }
        const float open = Orbit::wall(free);
        if (open < 1 && walls_ < 3) {
            walls_ = 3;
            char s[120];
            snprintf(s, sizeof s, "camera: a wall, parts free %.2f %.2f %.2f %.2f %.2f %.2f %.2f", free[0], free[1], free[2], free[3], free[4], free[5], free[6]);
            log(s);
        }
        return Orbit::roomFor(open);
    }

    void answer() {
        const uint64_t now = now_();
        if (g_shop.waiting()) {  // nothing else counts until the money is settled
            const Say what = g_shop.step(now);
            if (what != Say::nothing) return settled(what);
            return tell();
        }
        if (!box_.alive(now)) return end("the script is silent", true);
        if (!keyDown(VK_BACK)) exitHeld_ = 0;  // the way out that needs no button of the game's
        else if (!exitHeld_) exitHeld_ = now;
        else if (now > exitHeld_ + 1000) return end("left with Backspace", true);
        if (now >= money_ + LOOK_MS) {
            money_ = now;
            count();
        }
        const int e = box_.event();
        if (e == BACK) {
            if (!paying_) return end("left", true);
            paying_ = false;
        } else if (e == BUY && !paying_) {
            paying_ = price_ > 0;
        } else if ((e == BY_BANK || e == BY_CASH) && paying_) {
            Deal deal;
            deal.car = found_;
            deal.car.id = car_;
            deal.price = price_;
            deal.room = room_;
            deal.from = e == BY_BANK ? Pay::bank : Pay::cash;
            done_ = m_;
            done_.mode = 4;
            done_.paidByBank = e == BY_BANK;
            const Say what = g_shop.buy(deal, now);
            if (what != Say::nothing) return settled(what);
        }
        tell();
    }
    void tell() {
        m_.mode = paying_ ? 3 : 2;
        m_.order = g_game.ordered();
        box_.send(m_);
    }
    void settled(Say what) {
        finish(what);
        if (what == Say::bought) return end("bought", true);
        paying_ = false;  // back to the card, with the message over it
        count();
    }
    void finish(Say what) {
        g_game.say(what);
        if (what == Say::bought) doneUntil_ = now_() + DONE_MS;
    }

    void destroyCamera() {
        if (!cam_) return;
        // With its player gone a save was loaded: the camera went too, and its number may be one of the game's own by now.
        if (exists(owner_) && CAM::DOES_CAM_EXIST(cam_)) {
            CAM::SET_CAM_ACTIVE(cam_, FALSE);
            CAM::DESTROY_CAM(cam_, FALSE);
        }
        cam_ = 0;
        log("camera gone");
    }

    static constexpr float FASTEST = 85, QUICKEST = 0.45f;  // what fills a bar: m/s, and the game's number for acceleration
    Box box_{g_boxGame};
    Orbit orbit_;
    Rest idle_;
    Fade fade_;
    Sounds sounds_;
    Showroom room_;
    Car found_;
    Message m_, done_;
    long long price_ = -1;
    Ped who_{}, owner_{};
    Id car_;
    std::vector<std::pair<Id, int>> explained_;  // the car, and why
    int cam_ = 0;
    int walls_ = 0;  // what the log has said of the camera's tests
    bool viewing_ = false, hidden_ = false, paying_ = false, silentSaid_ = false, phoneAtFirst_ = false, darkAtFirst_ = false;
    float dt_ = 0;
    uint64_t last_ = 0, looked_ = 0, rest_ = 0, since_ = 0, money_ = 0, destroyAt_ = 0, exitHeld_ = 0, nearAsked_ = 0, namesAsked_ = 0, nearAt_ = 0, closeAt_ = 0, openSince_ = 0, doneUntil_ = 0, quietUntil_ = 0;
    Point stood_;

public:
    Inspect() { g_game.listen(&box_); }
};
static Inspect g_look;
