#pragma once
#include "sim/strategies.hpp"
#include <map>

namespace tw::sim {

struct MatchResult { int scoreA = 0, scoreB = 0; std::vector<Move> movesA, movesB; };

// noise: probability an intended move is flipped (Fog Nights)
MatchResult playMatch(Strategy& a, Strategy& b, const Payoffs& p, int rounds, double noise, std::mt19937& rng);

// Round-robin; returns total score per strategy name.
std::map<std::string, int> roundRobin(const std::vector<std::string>& names, const Payoffs& p,
                                      int rounds, double noise, unsigned seed);

// Evolution (Tidewell Evolves): population counts per strategy; each generation
// everyone plays everyone, the worst `replace` die and the best `replace` reproduce.
using Population = std::map<std::string, int>;
Population evolve(Population pop, const Payoffs& p, int rounds, double noise,
                  int generations, int replace, unsigned seed);

// Shared Reef: tragedy of the commons. Returns fish stock after `seasons`.
// stock regrows logistically; each of the players takes `catches[i]` per season.
double simulateReef(double stock, double capacity, double growth,
                    const std::vector<double>& catches, int seasons);

}  // namespace tw::sim
