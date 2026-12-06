#include "sim/games.hpp"
#include <algorithm>
#include <map>

namespace tw::sim {

std::vector<std::pair<int, int>> Game2x2::pureEquilibria() const {
    std::vector<std::pair<int, int>> eq;
    for (int r = 0; r < 2; ++r)
        for (int c = 0; c < 2; ++c) {
            bool rowBest = pay[r][c][0] >= pay[1 - r][c][0];
            bool colBest = pay[r][c][1] >= pay[r][1 - c][1];
            if (rowBest && colBest) eq.push_back({r, c});
        }
    return eq;
}

bool Game2x2::rowDominant(int a) const {
    return pay[a][0][0] > pay[1 - a][0][0] && pay[a][1][0] > pay[1 - a][1][0];
}

Game2x2 stagHunt() {
    Game2x2 g; g.name = "Stag Hunt";
    g.pay[0][0] = {4, 4}; g.pay[0][1] = {0, 2};
    g.pay[1][0] = {2, 0}; g.pay[1][1] = {2, 2};
    return g;
}

Game2x2 chicken() {
    Game2x2 g; g.name = "Chicken";
    g.pay[0][0] = {2, 2}; g.pay[0][1] = {1, 4};
    g.pay[1][0] = {4, 1}; g.pay[1][1] = {-5, -5};
    return g;
}

int PatternPredictor::predict(std::mt19937& rng) const {
    std::vector<int> counts(size_t(k_), 0);
    size_t n = history_.size();
    if (n >= 2) {   // what followed the last two choices before?
        for (size_t i = 2; i < n; ++i)
            if (history_[i - 2] == history_[n - 2] && history_[i - 1] == history_[n - 1]) counts[size_t(history_[i])] += 3;
    }
    if (n >= 1)
        for (size_t i = 1; i < n; ++i)
            if (history_[i - 1] == history_[n - 1]) counts[size_t(history_[i])] += 1;
    int best = *std::max_element(counts.begin(), counts.end());
    std::vector<int> ties;
    for (int i = 0; i < k_; ++i) if (counts[size_t(i)] == best) ties.push_back(i);
    return ties[std::uniform_int_distribution<size_t>(0, ties.size() - 1)(rng)];
}

void PatternPredictor::observe(int c) { history_.push_back(c); }

std::pair<int, int> centipedeSplit(int turn, int startPot, int growth) {
    int pot = startPot + turn * growth;
    int taker = (pot * 3 + 3) / 4;   // ~75%
    return {taker, pot - taker};
}

std::vector<bool> centipedeBackwardInduction(int turns, int startPot, int growth) {
    // value[t] = {payoff to mover at t, payoff to the other} under optimal play from t on.
    std::vector<bool> take(size_t(turns), false);
    std::pair<int, int> next{0, 0};   // after the last turn, the pot is split evenly
    int finalPot = startPot + turns * growth;
    next = {finalPot / 2, finalPot - finalPot / 2};
    for (int t = turns - 1; t >= 0; --t) {
        auto [now, other] = centipedeSplit(t, startPot, growth);
        // If the mover passes, the next mover gets next.first and this mover gets next.second.
        if (now >= next.second) { take[size_t(t)] = true; next = {now, other}; }
        else next = {next.second, next.first};
    }
    return take;
}

std::vector<double> ReefGame::season(const std::vector<double>& catches) {
    stock += growth * stock * (1.0 - stock / capacity);
    std::vector<double> kept;
    for (double c : catches) {
        double take = std::min(c, stock);
        stock -= take;
        double over = std::max(0.0, take - limit);
        kept.push_back(take - over * fine);
    }
    if (stock < 0) stock = 0;
    return kept;
}

}  // namespace tw::sim
