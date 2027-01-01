// The mod's text files. No game in here.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "shop.h"

struct Settings {
    bool enabled = true;
    bool waink = true;   // the dealership's row in the scan card
    bool walls = true;   // the camera stops at walls
    bool signs = true;   // a showroom greets with its sign at each visit
};

inline std::string trim(const std::string& s) {
    const char* blank = " \t\r\n";
    const size_t a = s.find_first_not_of(blank);
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(blank) - a + 1);
}
// The lines that say something: no notes (#), no empty ones, no mark at the file's start.
inline std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text.rfind("\xEF\xBB\xBF", 0) == 0 ? text.substr(3) : text);
    for (std::string l; std::getline(in, l);) {
        l = trim(l);
        if (!l.empty() && l[0] != '#') out.push_back(l);
    }
    return out;
}
inline std::vector<std::string> parts(const std::string& line, char by) {
    std::vector<std::string> out;
    std::istringstream in(line);
    for (std::string p; std::getline(in, p, by);) out.push_back(trim(p));
    return out;
}
inline bool number(const std::string& s, double& out) {
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return !s.empty() && !*end && std::isfinite(out) && std::fabs(out) < 1e9;
}

inline Settings readSettings(const std::string& text) {
    Settings s;
    for (const std::string& l : lines(text)) {
        const size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim(l.substr(0, eq)), value = trim(l.substr(eq + 1));
        if (key == "enabled") s.enabled = value != "0";
        if (key == "waink") s.waink = value != "0";
        if (key == "signs") s.signs = value != "0";
        if (key == "stops") s.walls = value != "0";  // "walls" was the unproven one, off at first: left out
    }
    return s;
}
inline std::string writeSettings(const Settings& s) {
    std::ostringstream o;
    o << "# Автосалоны: настройки. После правки перезапустите игру.\n"
         "# 1 мод включён, 0 выключен\nenabled="
      << (s.enabled ? 1 : 0) << "\n# 1 показывать в карточке WAiNK строку «Стоимость в салоне», 0 нет\nwaink=" << (s.waink ? 1 : 0)
      << "\n# 1 камера осмотра не проходит сквозь стены, 0 проходит\nstops=" << (s.walls ? 1 : 0)
      << "\n# 1 вывеска автосалона при каждом въезде, 0 без неё\nsigns=" << (s.signs ? 1 : 0) << "\n";
    return o.str();
}

// How far the corners reach from the showroom's own point
inline float reachOf(const Showroom& r) {
    float most = 0;
    for (const Point& c : r.corners) most = std::fmax(most, flat(r.at, c));
    return most + EDGE;
}
// name | x | y | z | radius | x y, x y, x y: the corners of a border the user drew, where there is one
inline std::vector<Showroom> readShowrooms(const std::string& text) {
    std::vector<Showroom> out;
    for (const std::string& l : lines(text)) {
        const std::vector<std::string> p = parts(l, '|');
        double v[4] = {0, 0, 0, 45};
        bool ok = p.size() >= 4 && !p[0].empty();
        for (size_t i = 1; ok && i < p.size() && i < 5; i++) ok = number(p[i], v[i - 1]);
        if (!ok) continue;
        Showroom r{p[0], {static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])}, static_cast<float>(v[3]), {}};
        if (p.size() >= 6)
            for (const std::string& corner : parts(p[5], ',')) {
                const size_t gap = corner.find(' ');
                double x = 0, y = 0;
                if (gap == std::string::npos || !number(trim(corner.substr(0, gap)), x) || !number(trim(corner.substr(gap)), y)) {
                    r.corners.clear();  // damaged: the circle counts
                    break;
                }
                r.corners.push_back({static_cast<float>(x), static_cast<float>(y), r.at.z});
            }
        if (r.corners.size() < 3 || r.corners.size() > 100) r.corners.clear();
        if (!r.corners.empty()) r.radius = reachOf(r);
        else if (p.size() >= 6) r.radius = std::fmin(300.0f, std::fmax(5.0f, r.radius));  // its corners are damaged
        else if (r.radius < 5 || r.radius > 300) continue;
        out.push_back(r);
    }
    return out;
}

// A showroom's line in the file
inline std::string showroomLine(const Showroom& r) {
    std::string name;
    for (char c : r.name) name += c == '|' || c == '\n' || c == '\r' ? ' ' : c;
    char s[120];
    std::snprintf(s, sizeof s, " | %.1f | %.1f | %.1f | %.0f", r.at.x, r.at.y, r.at.z, r.radius);
    std::string line = name + s;
    for (size_t i = 0; i < r.corners.size(); i++) {
        std::snprintf(s, sizeof s, "%s%.1f %.1f", i ? ", " : " | ", r.corners[i].x, r.corners[i].y);
        line += s;
    }
    return line;
}
// What the scan card said of each model: key in hex | cost to register | name
inline std::map<uint64_t, long long> readLearned(const std::string& text) {
    std::map<uint64_t, long long> out;
    for (const std::string& l : lines(text)) {
        const std::vector<std::string> p = parts(l, '|');
        double n = 0;
        if (p.size() < 2 || p[0].size() != 16 || p[0].find_first_not_of("0123456789ABCDEF") != std::string::npos || !number(p[1], n) || n < 1 || n > 50000000) continue;
        out[std::strtoull(p[0].c_str(), nullptr, 16)] = static_cast<long long>(n);  // the newest counts
    }
    return out;
}
// A cost the card gave for MODEL. The first one counts at once; another than the known one only when it comes twice, because
// the card doesn't say which car it is about. True when KNOWN has changed.
class Learner {
public:
    bool heard(std::map<uint64_t, long long>& known, uint64_t model, long long cost) {
        const auto k = known.find(model);
        const auto d = doubt_.find(model);
        if (k != known.end() && k->second != cost && (d == doubt_.end() || d->second != cost)) {
            doubt_[model] = cost;
            return false;
        }
        doubt_.erase(model);
        if (k != known.end() && k->second == cost) return false;
        known[model] = cost;
        return true;
    }

private:
    std::map<uint64_t, long long> doubt_;
};
inline std::string learnedLine(uint64_t model, long long cost, const std::string& name) {
    char s[60];
    std::snprintf(s, sizeof s, "%016llX | %lld | ", static_cast<unsigned long long>(model), cost);
    return s + name;
}

// model | price. The first line for a model counts.
inline std::map<std::string, long long> readPrices(const std::string& text) {
    std::map<std::string, long long> out;
    for (const std::string& l : lines(text)) {
        const std::vector<std::string> p = parts(l, '|');
        double n = 0;
        if (p.size() >= 2 && !p[0].empty() && number(p[1], n) && n >= 1 && n <= 50000000) out.emplace(p[0], static_cast<long long>(n));
    }
    return out;
}

// A model's key from its name: the low 64 bits of MurmurHash3 x64_128, seed 0, as tools/model_key.py makes it.
inline uint64_t modelKey(std::string name) {
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    const auto turn = [](uint64_t x, int r) { return (x << r) | (x >> (64 - r)); };
    const auto mix = [](uint64_t k) {
        k ^= k >> 33;
        k *= 0xFF51AFD7ED558CCDull;
        k ^= k >> 33;
        k *= 0xC4CEB9FE1A85EC53ull;
        return k ^ (k >> 33);
    };
    constexpr uint64_t A = 0x87C37B91114253D5ull, B = 0x4CF5AD432745937Full;
    uint64_t h1 = 0, h2 = 0;
    const size_t n = name.size();
    for (size_t at = 0; at < n; at += 16) {
        uint64_t k[2] = {};
        const size_t part = n - at < 16 ? n - at : 16;
        std::memcpy(k, name.data() + at, part);
        h1 ^= turn(k[0] * A, 31) * B;
        if (part == 16) h1 = (turn(h1, 27) + h2) * 5 + 0x52DCE729;
        h2 ^= turn(k[1] * B, 33) * A;
        if (part == 16) h2 = (turn(h2, 31) + h1) * 5 + 0x38495AB5;
    }
    h1 ^= n;
    h2 ^= n;
    h1 += h2;
    h2 += h1;
    return mix(h1) + mix(h2);
}

// As a text in the script's language: whatever is in the user's files, it stays a text.
inline std::string quoted(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (static_cast<unsigned char>(c) < 32) continue;
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + "\"";
}
