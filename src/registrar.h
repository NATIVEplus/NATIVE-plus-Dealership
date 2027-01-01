// The game's side of registering a bought car (papers.h says what happens when, story.h calls the story's own functions).
// The checks before it and the order are those of regtry 0.4, which was tried in the game on 29.12.2026.
#pragma once
#include "deal.h"
#include "papers.h"
#include "story.h"

static constexpr uint32_t HER_INVENTORY = 0xC0000002, LUCIA_NAME = 0xD058819F, LUCIA_SHORT = 0x2FE5AF54, JASON_NAME = 0x072B3FF4, JASON_SHORT = 0x257E5BAC;
static constexpr int CAR_NUMBER = 0x45EEBD7D;  // the number the game puts on a car it knows

class RealPapers : public PapersGame {
public:
    Seat seat(Id& car) override {
        const char* why = "";
        const Seat s = look(car, why);
        const bool waits = s == Seat::wait || s == Seat::later;
        if (waits && why != why_) log(std::string("papers: waiting, ") + why);  // literals: the same text is the same place
        why_ = waits ? why : "";
        if (s == Seat::ready) {
            who_ = playerPed();
            buyer_ = character();
        }
        return s;
    }
    bool loaded() override {
        const Ped me = playerPed();
        if (!who_.valid()) who_ = me;  // after a reload of the plugins there may have been no player yet
        return who_.valid() && me.valid() && !(me == who_) && !exists(who_);
    }
    void keep(const Kept& k) override {
        char s[120];
        snprintf(s, sizeof s, "%d %llX %llX %X %X %X %X", static_cast<int>(k.phase), static_cast<unsigned long long>(k.car.a), static_cast<unsigned long long>(k.car.b), k.number, k.equipped, k.tracked, buyer_);
        SetEnvironmentVariableA(STATE, k.phase == Phase::idle ? nullptr : s);  // in the game's process: Insert forgets this file's own memory
    }
    Kept kept() {
        char was[120] = {};
        const DWORD n = GetEnvironmentVariableA(STATE, was, sizeof was);
        int phase = 0;
        unsigned long long a = 0, b = 0;
        uint32_t buyer = LUCIA_NAME;  // up to 2.8.0 it was only ever she, and nothing was written of it
        Kept k;
        if (!n || n >= sizeof was || sscanf_s(was, "%d %llX %llX %X %X %X %X", &phase, &a, &b, &k.number, &k.equipped, &k.tracked, &buyer) < 6 || phase <= 0 || phase > 3) return {};
        buyer_ = buyer == JASON_NAME ? JASON_NAME : LUCIA_NAME;
        k.phase = static_cast<Phase>(phase);
        k.car = {a, b};
        who_ = character() == buyer_ ? playerPed() : Ped{};  // the other one: loaded() takes the right one when they are back
        if (k.phase == Phase::broken) story::g_broken = true;
        return k;
    }
    bool broken() override { return story::g_broken; }
    void close(Id car, bool registered) override {
        const Entity e = entity(car);
        if (exists(e) && !entityOwnerSet(e, DONE)) log("papers: the car could not be marked");
        closed_ = car;
        trail(registered ? "papers: closed, registered" : "papers: closed, NOT registered");
    }
    void note(const std::string& line) override { trail(line); }
    void say(Paper what) override {
#ifdef DEALER_SELFTEST
        log("SELFTEST paper " + std::to_string(static_cast<int>(what)));
#endif
        if (what != Paper::done) trail("papers: the player is told " + std::to_string(static_cast<int>(what)));
        switch (what) {
            case Paper::done: return notice(::say(Words::registered));
            case Paper::failed: return notice(::say(Words::notDone));
            case Paper::half: return notice(::say(Words::half));
            case Paper::wait: return notice(::say(Words::wait));
            case Paper::away: return notice(::say(Words::away));
            case Paper::broken: return notice(::say(Words::broken));
        }
    }

#ifdef DEALER_SELFTEST  // 17: it works; 18: the game never confirms; 19: the story goes on following the old car; 22: only half; 20: it works for Jason; 21: a call goes wrong
    bool herself() override { return true; }
    uint32_t number(Id) override { return 7; }
    bool holdSaves() override {
        if (!held_) log("SELFTEST saves held");
        return held_ = true;
    }
    void freeSaves() override {
        if (held_) log("SELFTEST saves free");
        held_ = false;
    }
    Reading own() override {
        Reading o;
        o.read = true;
        o.equipped = granted_ && fakeCase() != 18 && fakeCase() != 22 ? 7 : 3;
        o.tracked = granted_ && (fakeCase() == 17 || fakeCase() == 20 || fakeCase() == 22) ? 7 : 3;
        return o;
    }
    bool grant(Id car, bool& asked) override {
        log("SELFTEST granted " + std::to_string(car.a) + (buyer_ == JASON_NAME ? " to Jason" : " to Lucia"));
        story::g_broken = fakeCase() == 21;
        return asked = granted_ = true;
    }

private:
    Seat look(Id& car, const char*&) {
        if (fakeCase() < 17 || !g_bought || closed_) return Seat::none;
        car = {55, 1};
        return Seat::ready;
    }
    static uint32_t character() { return fakeCase() == 20 ? JASON_NAME : LUCIA_NAME; }
    bool held_ = false, granted_ = false;
#else
    bool herself() override { return character() == buyer_; }
    uint32_t number(Id car) override {
        const int n = DECORATOR::DECOR_GET_INT(entity(car), CAR_NUMBER);
        return n == -1 ? 0 : static_cast<uint32_t>(n);
    }
    // What is asked for meanwhile is not made afterwards either: the game saves again by itself.
    bool holdSaves() override {
        const uint32_t waiting = holdGameSaves(10000);
        if (waiting == 0xFFFFFFFFu) return false;
        if (waiting) dropHeldSaves(waiting);
        return true;
    }
    void freeSaves() override {
        holdSaves();
        holdGameSaves(0);
    }
    // It searches the scripts' memory three times: the log says how long it took.
    Reading own() override {
        Reading o;
        if (!known()) return o;
        const uint64_t began = ticks();
        const story::Own s = story::own(image(), buyer_);
        o.read = s.read;
        o.equipped = s.equipped;
        o.tracked = s.tracked;
        char line[120];
        snprintf(line, sizeof line, "papers: read %d, equipped %08X, tracked %08X, in %d ms", s.read, o.equipped, o.tracked, static_cast<int>(ticks() - began));
        const bool same = o.read == last_.read && o.equipped == last_.equipped && o.tracked == last_.tracked;
        last_ = o;
        same ? log(line) : trail(line);
        return o;
    }
    bool grant(Id car, bool& asked) override {
        asked = false;
        char line[60];
        snprintf(line, sizeof line, "papers: asking for %08X, for %s", number(car), buyer_ == JASON_NAME ? "Jason" : "Lucia");
        trail(line);
        return known() && exists(entity(car)) && story::grant(image(), buyer_, car.a, car.b, asked);
    }

private:
    static uintptr_t image() { return reinterpret_cast<uintptr_t>(getGameBase()); }
    static bool known() { return story::supported(image(), getGameVersion()); }
    static uint32_t inventory() { return vh::invoke<uint32_t>(INVENTORY_OF, playerPed()); }
    // Which of the two the player is, as the story itself has them; 0: neither, or not for certain just now.
    static uint32_t character() {
        const Ped me = playerPed();
        if (!me.valid() || !exists(me) || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CAM::IS_SCREEN_FADED_OUT()) return 0;
        const auto is = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(0));
        const uint32_t who = is == LUCIA_NAME || is == LUCIA_SHORT ? LUCIA_NAME : is == JASON_NAME || is == JASON_SHORT ? JASON_NAME : 0;
        if (!who || !(PERSCHAR::_GET_PERSCHAR_PED_INDEX(PERSCHAR::VI_GET_PERSISTENT_CHARACTER(who)) == me)) return 0;
        const uint32_t has = inventory();
        if (who == LUCIA_NAME) return has == HER_INVENTORY ? who : 0;
        static uint32_t said = HER_INVENTORY;  // the number of his is not known yet: the log tells it, whatever it is, and only hers is refused
        if (has != said) {
            char line[60];
            snprintf(line, sizeof line, "papers: Jason's inventory is %08X", said = has);
            log(line);
        }
        return has != HER_INVENTORY ? who : 0;
    }
    // The cheap questions first: this runs each second.
    Seat look(Id& car, const char*& why) {
        const Id before = sat_;
        sat_ = {};
        const Ped me = playerPed();
        if (!me.valid() || !PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return Seat::none;
        const Entity e = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        char owner[64] = {};
        if (!e.valid() || entityOwnerGet(e, owner, sizeof owner) <= 0 || std::string(owner) != OWNER) return Seat::none;
        car = idOf(e);
        if (car == closed_) return Seat::none;  // though it could not be marked
        const auto wait = [&](const char* what) {
            why = what;
            return Seat::wait;
        };
        if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(e, -1) != me) return wait("the player is not at the wheel");
        // Asked while she was still getting in, the story went on following the old car: she must have sat there for a moment
        if (PED::IS_PED_GETTING_INTO_A_VEHICLE(me)) return wait("she is still getting in");
        const uint64_t now = ticks();
        if (before != car || now - looked_ > 1500) satAt_ = now;  // not looked at for a while: she may have been out of it
        sat_ = car;
        looked_ = now;
        if (now - satAt_ < SEATED_MS) return wait("she has only just sat down");
        if (ENTITY::IS_ENTITY_DEAD(me) || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CAM::IS_SCREEN_FADED_OUT()) return wait("not in free roam");
        if (!character()) return wait("the player is neither Lucia nor Jason");
        if (autosaveRunning() != 0) return wait("the game may be saving");
        bool ticking = false;
        if (!storyTicks(ticking)) return wait("it can't be told whether a mission is on");
        if (!ticking) {
            why = "a mission is on";
            return Seat::later;  // asking searches the scripts' memory
        }
        return Seat::ready;
    }
    Reading last_;  // what was read before
    Id sat_;  // the car she sits in, and since when
    uint64_t satAt_ = 0, looked_ = 0;
#endif
    static constexpr uint64_t SEATED_MS = 2500;
    static constexpr char STATE[] = "MODDEV_DEALERSHIP_PAPERS";
    Ped who_{};  // who was at the wheel
    uint32_t buyer_ = LUCIA_NAME;  // and which of the two: the car is registered for this one
    Id closed_;
    const char* why_ = "";
};
static RealPapers g_papersGame;
static Papers g_papers(g_papersGame);
