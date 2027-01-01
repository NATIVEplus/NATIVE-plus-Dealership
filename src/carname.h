// What the game calls a car. Which of its functions gives a label that has words isn't known for sure, so each is asked.
#pragma once
#include <cstdio>
#include <string>
#include "natives.h"

// TEXT gives a label's words, empty when it has none. RAW gets what the functions answered, for the log.
inline std::string carName(Entity car, uint64_t model, std::string (*text)(uint32_t), std::string& raw) {
    const uint64_t answers[] = {vh::invoke<uint32_t>(0x987CB4E695EEC1BFull, car),     // VEHICLE::_GET_VEHICLE_NAME_HASH
                                vh::invoke<uint64_t>(0x18E48FD30685E9FAull, model),   // GET_DISPLAY_NAME_FROM_VEHICLE_MODEL
                                vh::invoke<uint32_t>(0x2DAD857725B788D7ull, car)};    // ENTITY::_GET_ENTITY_LABEL_HASH
    char s[80];
    snprintf(s, sizeof s, "%llX %llX %llX", static_cast<unsigned long long>(answers[0]), static_cast<unsigned long long>(answers[1]),
             static_cast<unsigned long long>(answers[2]));
    raw = s;
    for (uint64_t a : answers) {
        const uint32_t label = static_cast<uint32_t>(a);  // what is above it may be left over from something else
        if (!label) continue;
        const std::string words = text(label);
        if (!words.empty()) return words;
    }
    return "";
}
