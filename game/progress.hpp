#pragma once
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace tw {

enum class Zone { Village = 0, Market, Cliffs, Reef, Hill, Cove, Count };
inline const char* zoneName(Zone z) {
    static const char* n[] = {"Tidewell Village", "Market Street", "Fog Cliffs", "Coral Beach", "Twin Farms", "Pirate Cove"};
    return n[int(z)];
}

// Saved between runs: records and concept mastery.
struct Progress {
    int runs = 0, wins = 0, best = 0;
    std::map<std::string, int> mastery;   // concept -> 0..3

    void save(const std::string& path) const {
        std::ofstream f(path);
        f << "runs " << runs << "\nwins " << wins << "\nbest " << best << "\n";
        for (auto& [k, v] : mastery) f << "mastery " << k << " " << v << "\n";
    }
    bool load(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        std::string line;
        while (std::getline(f, line)) {
            std::istringstream s(line); std::string key; s >> key;
            if (key == "runs") s >> runs;
            else if (key == "wins") s >> wins;
            else if (key == "best") s >> best;
            else if (key == "mastery") { std::string k; int v; s >> k >> v; mastery[k] = v; }
        }
        return true;
    }
};

}  // namespace tw
