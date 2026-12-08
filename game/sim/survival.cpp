#include "sim/survival.hpp"
#include <algorithm>

namespace tw::sim {

double Threat::expected() const {
    double e = 0;
    for (auto [s, pr] : dist) e += s * pr;
    return e;
}

double Threat::probHeld(double defense) const {
    double h = 0;
    for (auto [s, pr] : dist) if (s <= defense) h += pr;
    return h;
}

int Threat::sample(std::mt19937& rng) const {
    double u = std::uniform_real_distribution<double>(0, 1)(rng), acc = 0;
    for (auto [s, pr] : dist) { acc += pr; if (u < acc) return s; }
    return dist.back().first;
}

Threat stormThreat() { return {"Storm", {{6, 0.6}, {10, 0.3}, {14, 0.1}}}; }
Threat floodThreat() { return {"Flood", {{9, 0.5}, {13, 0.35}, {17, 0.15}}}; }
Threat tsunamiThreat() { return {"Tsunami", {{11, 0.4}, {15, 0.4}, {20, 0.2}}}; }

double evStay(const Threat& t, double defense, double win, double lose) {
    double p = t.probHeld(defense);
    return p * win + (1 - p) * lose;
}

std::array<std::array<double, 2>, 2> PublicGoods::matrix() const {
    int othersAll = (n - 1) * endow;
    return {{{payoff(endow, othersAll), payoff(endow, 0)}, {payoff(0, othersAll), payoff(0, 0)}}};
}

bool PublicGoods::keepIsDominant() const {
    auto m = matrix();
    return m[1][0] > m[0][0] && m[1][1] > m[0][1];
}

void Suspicion::clue(int j, double a, double b) {
    for (size_t k = 0; k < p_.size(); ++k) p_[k] *= int(k) == j ? a : b;
    normalize();
}

void Suspicion::clear(int j) { p_[size_t(j)] = 0; normalize(); }

int Suspicion::mostLikely(int exclude) const {
    int best = -1;
    for (int k = 0; k < size(); ++k)
        if (k != exclude && (best < 0 || p_[size_t(k)] > p_[size_t(best)])) best = k;
    return best;
}

void Suspicion::normalize() {
    double s = 0;
    for (double v : p_) s += v;
    if (s <= 0) return;
    for (double& v : p_) v /= s;
}

Game2x2 floodGates() {
    Game2x2 g; g.name = "Flood gates";
    g.pay[0][0] = {6, 6}; g.pay[0][1] = {0, 3};
    g.pay[1][0] = {3, 0}; g.pay[1][1] = {3, 3};
    return g;
}

double gateThreshold(const Game2x2& g) {
    // Gate pays q*a + (1-q)*b, house pays q*c + (1-q)*d; indifferent at q*.
    double a = g.pay[0][0][0], b = g.pay[0][1][0], c = g.pay[1][0][0], d = g.pay[1][1][0];
    return (d - b) / ((a - b) - (c - d));
}

}  // namespace tw::sim
