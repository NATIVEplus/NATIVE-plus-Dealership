// The sounds of the WAiNK card, played by the game itself out of the scanner's own bank. The numbers were recorded with ListenProbe;
// what the functions read was seen in the game's code (build 1.0.2.1): a bank and a sound are counted places in fixed tables, a
// bank asked for twice is the same one with a count of 2, and the first 8 bytes behind each pointer are never read. Playing
// needs the 9th at an address divisible by 16.
#pragma once
#include "host.h"

class Sounds {
public:
    static constexpr uint32_t CARD = 0x3C151817, PAGE = 0x4538386B;

    // Once a loop: the bank is there while it is wanted, and sounds that are over are given back.
    void step(bool wanted) {
        const uint64_t now = ticks();
        for (size_t i = playing_.size(); i-- > 0;) {
            const Playing p = playing_[i];
            if (now < p.since + 500 || (now < p.since + 10000 && vh::invoke<BOOL>(IS_PLAYING, p.id))) continue;
            give(SOUND_CLEANUP, p.id);
            playing_.erase(playing_.begin() + static_cast<std::ptrdiff_t>(i));
        }
        if (!wanted) return close();
        if (bank_ < 0 && now >= retry_) {
            retry_ = now + 30000;
            bank_ = vh::invoke<int>(BANK_CREATE, BANK, FALSE);
            if (bank_ < 0 || bank_ >= BANKS) {
                bank_ = -1;
                return log("sounds: the game gave no bank");
            }
            log("sounds: bank " + std::to_string(bank_));
            asked_ = false;
            since_ = now;
        }
        if (bank_ >= 0 && !asked_ && now > since_ + 2000) {  // the scanner never had to ask
            asked_ = true;
            if (!loaded()) give(BANK_LOAD, bank_);
        }
    }
    void play(uint32_t sound) {
        if (bank_ < 0 || !loaded()) return tell("sounds: the bank isn't loaded yet");
        if (playing_.size() >= 8) return;
        Block made;
        made.put(0x10, 2);  // a new sound each time, as the scanner has it
        const int id = vh::invoke<int>(SOUND_CREATE, bank_, sound, made.at());
        if (id < 0 || id >= SOUNDS) return tell("sounds: the game made no sound");
        Block how;
        how.put(0x3C, 2);
        vh::invoke<void>(SOUND_PLAY, id, how.at());
        playing_.push_back({id, ticks()});
        tell("sounds: played");
    }
    void close() {
        for (const Playing& p : playing_) give(SOUND_CLEANUP, p.id);
        playing_.clear();
        if (bank_ >= 0) give(BANK_CLEANUP, bank_);
        bank_ = -1;
        retry_ = 0;
    }
    // A save was loaded: the places may be someone else's by now.
    void forget() {
        playing_.clear();
        bank_ = -1;
        retry_ = ticks() + 3000;
    }

private:
    static constexpr uint64_t BANK_CREATE = 0x75974C32670BA685ull, BANK_LOADED = 0x89AAC13D88289B4Eull, BANK_LOAD = 0xA8423A60990371F0ull, BANK_CLEANUP = 0x8CEF1452C8BFAFA2ull,
                              SOUND_CREATE = 0xEA8BDD2E7DA931BAull, SOUND_PLAY = 0x8EC3AB43B3C128B2ull, IS_PLAYING = 0xCC76678D9B79D22Dull, SOUND_CLEANUP = 0x06400395719392FDull;
    static constexpr uint32_t BANK = 0xD2C5BFBD;
    static constexpr int BANKS = 40, SOUNDS = 100;  // the game's tables
    struct Playing {
        int id;
        uint64_t since;
    };
    struct Block {
        alignas(16) uint8_t bytes[160] = {};
        Any at() { return reinterpret_cast<Any>(bytes + 8); }
        void put(size_t offset, int v) { memcpy(bytes + 16 + offset, &v, sizeof v); }  // counted from the 9th byte
    };
    static void give(uint64_t what, int id) { vh::invoke<void>(what, id); }
    bool loaded() const { return vh::invoke<BOOL>(BANK_LOADED, bank_) != FALSE; }
    void tell(const char* s) {
        if (s != said_) log(s);
        said_ = s;
    }
    std::vector<Playing> playing_;
    int bank_ = -1;
    bool asked_ = false;
    const char* said_ = nullptr;
    uint64_t retry_ = 0, since_ = 0;
};
