// The game's own blur, as its cards have it. The game keeps one blurred picture of the screen and makes it anew each frame
// while anybody is counted as using it (strong after 0.3 s). Here somebody asks for the picture; he is counted as long as he
// keeps asking. Nothing about addresses in here: game_blur_test runs it on made-up memory.
#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>

struct GameBlur {
    static constexpr ULONGLONG FORGET_MS = 500;  // a hitch is shorter
    volatile long* users = nullptr;         // how many show the blur
    const volatile float* strength = nullptr;  // 0: not made now
    void* const volatile* target = nullptr;    // what the picture is drawn on; its picture is at +8
    std::atomic<ULONGLONG> asked{0};
    std::atomic<bool> counted{false};

    // The game's picture, or null while it isn't ready. Any thread.
    void* picture(ULONGLONG now) {
        asked = now;
        return counted ? read() : nullptr;
    }
    // Each frame
    void tick(ULONGLONG now) {
        const ULONGLONG last = asked;  // may be a little after NOW: another thread asks
        if (!last || now >= last + FORGET_MS) release();
        else if (!counted.exchange(true)) InterlockedIncrement(users);
    }
    void release() {
        if (counted.exchange(false)) InterlockedDecrement(users);
    }

private:
    void* read() const {
        __try {
            if (!(*strength > 0)) return nullptr;
            void* t = *target;
            return t ? *reinterpret_cast<void**>(static_cast<char*>(t) + 8) : nullptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }
};