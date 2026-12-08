#pragma once
#include "sim/games.hpp"
#include <random>
#include <string>
#include <utility>
#include <vector>

// Pure rules of "Last Tide": no rendering, unit tested.
namespace tw::sim {

// A disaster whose strength is random: a discrete probability distribution.
struct Threat {
    std::string name;
    std::vector<std::pair<int, double>> dist;   // {strength, probability}; probabilities sum to 1
    double expected() const;                     // E[strength]
    double probHeld(double defense) const;       // P(strength <= defense)
    int sample(std::mt19937& rng) const;
};
Threat stormThreat();
Threat floodThreat();
Threat tsunamiThreat();

// Expected value of a gamble: stay and win `win` if the defense holds, `lose` otherwise.
double evStay(const Threat& t, double defense, double win, double lose);

// Public-goods game (the shelter store). Everyone secretly gives 0..endow rations.
// The pot is multiplied and shared equally by all n players.
struct PublicGoods {
    int n = 7, endow = 3;
    double mult = 3.0;   // 1 < mult < n: giving helps the group but costs you
    double payoff(int mine, int othersTotal) const { return endow - mine + mult * (mine + othersTotal) / n; }
    // la matrice de gains: rows = you give all / give nothing,
    // columns = everyone else gives all / gives nothing. Entry = your payoff.
    std::array<std::array<double, 2>, 2> matrix() const;
    bool keepIsDominant() const;   // keeping beats giving whatever the others do
};

// Who is the saboteur? Hypotheses H_k = "player k is the saboteur" (exactly one).
// A clue about player j with likelihoods P(clue | j guilty) = a, P(clue | j innocent) = b
// updates every hypothesis by Bayes' rule.
class Suspicion {
public:
    explicit Suspicion(int n) : p_(size_t(n), 1.0 / n) {}
    void clue(int j, double a, double b);
    void clear(int j);                 // j exiled and proved innocent: P = 0
    double p(int j) const { return p_[size_t(j)]; }
    int mostLikely(int exclude = -1) const;
    int size() const { return int(p_.size()); }
private:
    std::vector<double> p_;
    void normalize();
};

// Clue likelihoods {P(clue | guilty), P(clue | innocent)}.
inline constexpr std::pair<double, double> kSeenNearBreak{0.9, 0.3};
inline constexpr std::pair<double, double> kSeenRepairing{0.3, 0.8};

// Flood round: seal the great gate together (needs everyone) or sandbag your own house.
// A Stag Hunt: gate = 0, house = 1.
Game2x2 floodGates();
// The probability that others go for the gate above which the gate is the better bet.
double gateThreshold(const Game2x2& g);

}  // namespace tw::sim
