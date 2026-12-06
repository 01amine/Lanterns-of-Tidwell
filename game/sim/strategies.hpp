#pragma once
#include <memory>
#include <string>
#include <vector>
#include <random>

namespace tw::sim {

enum class Move { Share, Hoard };  // Cooperate / Defect, in Tidewell words

// Payoffs for row player: [my][their]. Classic PD: T > R > P > S.
struct Payoffs {
    int reward = 3;      // both share
    int temptation = 5;  // I hoard, they share
    int sucker = 0;      // I share, they hoard
    int punishment = 1;  // both hoard
    int get(Move me, Move them) const;
};

class Strategy {
public:
    virtual ~Strategy() = default;
    virtual std::string name() const = 0;
    virtual Move decide(const std::vector<Move>& mine, const std::vector<Move>& theirs, std::mt19937& rng) = 0;
    virtual void reset() {}
};

// The villagers of Tidewell
std::unique_ptr<Strategy> makeCopycat();      // tit-for-tat
std::unique_ptr<Strategy> makeAlwaysShare();
std::unique_ptr<Strategy> makeAlwaysHoard();
std::unique_ptr<Strategy> makeGrudger();      // grim trigger
std::unique_ptr<Strategy> makeDetective();    // probes then exploits
std::unique_ptr<Strategy> makeForgiver();     // tit-for-two-tats
std::unique_ptr<Strategy> makeRandom();
std::unique_ptr<Strategy> makeByName(const std::string& n);
std::vector<std::string> allStrategyNames();

}  // namespace tw::sim
