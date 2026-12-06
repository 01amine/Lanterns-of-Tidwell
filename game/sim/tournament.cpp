#include "sim/tournament.hpp"
#include <algorithm>

namespace tw::sim {

MatchResult playMatch(Strategy& a, Strategy& b, const Payoffs& p, int rounds, double noise, std::mt19937& rng) {
    a.reset(); b.reset();
    MatchResult r;
    std::bernoulli_distribution flip(noise);
    auto flipIf = [&](Move m) { return (noise > 0 && flip(rng)) ? (m == Move::Share ? Move::Hoard : Move::Share) : m; };
    for (int i = 0; i < rounds; ++i) {
        Move ma = flipIf(a.decide(r.movesA, r.movesB, rng));
        Move mb = flipIf(b.decide(r.movesB, r.movesA, rng));
        r.scoreA += p.get(ma, mb);
        r.scoreB += p.get(mb, ma);
        r.movesA.push_back(ma);
        r.movesB.push_back(mb);
    }
    return r;
}

std::map<std::string, int> roundRobin(const std::vector<std::string>& names, const Payoffs& p,
                                      int rounds, double noise, unsigned seed) {
    std::mt19937 rng(seed);
    std::map<std::string, int> total;
    for (auto& n : names) total[n] = 0;
    for (size_t i = 0; i < names.size(); ++i)
        for (size_t j = i + 1; j < names.size(); ++j) {
            auto a = makeByName(names[i]); auto b = makeByName(names[j]);
            auto r = playMatch(*a, *b, p, rounds, noise, rng);
            total[names[i]] += r.scoreA;
            total[names[j]] += r.scoreB;
        }
    return total;
}

Population evolve(Population pop, const Payoffs& p, int rounds, double noise,
                  int generations, int replace, unsigned seed) {
    std::mt19937 rng(seed);
    for (int g = 0; g < generations; ++g) {
        std::vector<std::string> agents;
        for (auto& [n, c] : pop) for (int k = 0; k < c; ++k) agents.push_back(n);
        if (agents.size() < 2) break;
        std::vector<int> score(agents.size(), 0);
        for (size_t i = 0; i < agents.size(); ++i)
            for (size_t j = i + 1; j < agents.size(); ++j) {
                auto a = makeByName(agents[i]); auto b = makeByName(agents[j]);
                auto r = playMatch(*a, *b, p, rounds, noise, rng);
                score[i] += r.scoreA; score[j] += r.scoreB;
            }
        std::vector<size_t> idx(agents.size());
        for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        std::shuffle(idx.begin(), idx.end(), rng);  // random tie-breaking
        std::stable_sort(idx.begin(), idx.end(), [&](size_t x, size_t y) { return score[x] > score[y]; });
        int k = std::min<int>(replace, (int)agents.size() / 2);
        for (int i = 0; i < k; ++i) {
            pop[agents[idx[idx.size() - 1 - i]]]--;
            pop[agents[idx[i]]]++;
        }
        for (auto it = pop.begin(); it != pop.end();) it = it->second <= 0 ? pop.erase(it) : std::next(it);
    }
    return pop;
}

double simulateReef(double stock, double capacity, double growth,
                    const std::vector<double>& catches, int seasons) {
    for (int s = 0; s < seasons; ++s) {
        stock += growth * stock * (1.0 - stock / capacity);
        for (double c : catches) stock -= std::min(c, stock);
        if (stock <= 0.0) return 0.0;
    }
    return stock;
}

}  // namespace tw::sim
