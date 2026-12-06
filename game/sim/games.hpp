#pragma once
#include <array>
#include <random>
#include <string>
#include <vector>

namespace tw::sim {

// Generic symmetric-or-not 2x2 game: pay[row][col] = {row player, column player}.
struct Game2x2 {
    std::string name;
    std::array<std::array<std::array<int, 2>, 2>, 2> pay{};
    // Pure-strategy Nash equilibria as (row, col) pairs.
    std::vector<std::pair<int, int>> pureEquilibria() const;
    // Is action `a` strictly dominant for the row player?
    bool rowDominant(int a) const;
};

Game2x2 stagHunt();   // 0 = hunt boar together, 1 = catch rabbits alone
Game2x2 chicken();    // 0 = swerve, 1 = go straight

// Learns the player's habits (order-2 n-gram) and guesses their next choice out of k options.
class PatternPredictor {
public:
    explicit PatternPredictor(int options) : k_(options) {}
    int predict(std::mt19937& rng) const;
    void observe(int choice);
private:
    int k_;
    std::vector<int> history_;
};

// Centipede chest: each turn the mover can TAKE (ending the game) or PASS (pot grows).
// Returns the subgame-perfect move at every node: true = take.
std::vector<bool> centipedeBackwardInduction(int turns, int startPot, int growth);
// Payoff to the player who takes at turn t (0-based): they get the bigger share of the pot.
std::pair<int, int> centipedeSplit(int turn, int startPot, int growth);   // {taker, other}

// Reef with several fishers and an optional catch limit / fine.
struct ReefGame {
    double stock = 100, capacity = 100, growth = 0.35;
    double limit = 1e9;     // per-boat catch limit (if a rule is adopted)
    double fine = 0;        // fish paid per unit caught over the limit
    // One season: each boat requests catches[i]; returns what each boat actually keeps.
    std::vector<double> season(const std::vector<double>& catches);
    bool collapsed() const { return stock < 1.0; }
};

}  // namespace tw::sim
