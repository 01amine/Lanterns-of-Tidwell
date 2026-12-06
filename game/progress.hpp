#pragma once
#include <array>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>

namespace tw {

enum class Zone { Village = 0, Market, Cliffs, Reef, Hill, Cove, Count };
inline const char* zoneName(Zone z) {
    static const char* n[] = {"Tidewell Village", "Market Street", "Fog Cliffs", "Coral Beach", "Twin Farms", "Pirate Cove"};
    return n[int(z)];
}

// Acts: 1 Harbor, 2 Market, 3 Fog, 4 Reef, 5 Hill, 6 Finale (Cove), 7 Epilogue
constexpr int kActs = 7;

struct Progress {
    std::array<bool, kActs + 1> done{};
    std::array<int, kActs + 1> stars{};
    int shells = 5;
    Zone zone = Zone::Village;
    float x = -1, y = -1;
    std::set<std::string> flags;
    std::map<std::string, int> mastery;   // concept -> 0..3

    bool has(const std::string& f) const { return flags.count(f) > 0; }
    int currentAct() const { for (int a = 1; a <= kActs; ++a) if (!done[size_t(a)]) return a; return kActs + 1; }

    void save(const std::string& path) const {
        std::ofstream f(path);
        f << "shells " << shells << "\nzone " << int(zone) << "\npos " << x << " " << y << "\n";
        for (int a = 1; a <= kActs; ++a) f << "act " << a << " " << done[size_t(a)] << " " << stars[size_t(a)] << "\n";
        for (auto& fl : flags) f << "flag " << fl << "\n";
        for (auto& [k, v] : mastery) f << "mastery " << k << " " << v << "\n";
    }
    bool load(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream s(line); std::string key; s >> key;
            if (key == "shells") s >> shells;
            else if (key == "zone") { int z; s >> z; zone = Zone(z); }
            else if (key == "pos") s >> x >> y;
            else if (key == "act") { int a, d, st; s >> a >> d >> st; if (a >= 1 && a <= kActs) { done[size_t(a)] = d; stars[size_t(a)] = st; } }
            else if (key == "flag") { std::string fl; s >> fl; flags.insert(fl); }
            else if (key == "mastery") { std::string k; int v; s >> k >> v; mastery[k] = v; }
        }
        return true;
    }
};

}  // namespace tw
