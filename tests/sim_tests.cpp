#include "sim/tournament.hpp"
#include "sim/games.hpp"
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

using namespace tw::sim;

int main() {
    Payoffs p;
    // Hoarding is a dominant strategy in the one-shot game
    CHECK(p.get(Move::Hoard, Move::Share) > p.get(Move::Share, Move::Share));
    CHECK(p.get(Move::Hoard, Move::Hoard) > p.get(Move::Share, Move::Hoard));
    // ...yet mutual sharing beats mutual hoarding (the dilemma)
    CHECK(p.get(Move::Share, Move::Share) > p.get(Move::Hoard, Move::Hoard));

    std::mt19937 rng(1);
    {   auto a = makeCopycat(), b = makeAlwaysHoard();
        auto r = playMatch(*a, *b, p, 10, 0.0, rng);
        CHECK(r.scoreA == p.sucker + 9 * p.punishment);      // exploited only in round 1
        CHECK(r.scoreB == p.temptation + 9 * p.punishment); }
    {   auto a = makeCopycat(), b = makeCopycat();
        auto r = playMatch(*a, *b, p, 10, 0.0, rng);
        CHECK(r.scoreA == 10 * p.reward); }
    {   auto a = makeDetective(), b = makeAlwaysShare();
        auto r = playMatch(*a, *b, p, 10, 0.0, rng);
        CHECK(r.scoreA > r.scoreB); }          // Detective exploits pushovers

    // Evolution without noise: cheaters die out when Copycats are numerous
    Population pop{{"Copycat", 15}, {"Always Hoard", 5}, {"Always Share", 5}};
    auto end = evolve(pop, p, 10, 0.0, 30, 3, 7);
    CHECK(end.count("Always Hoard") == 0);
    CHECK(end["Copycat"] > 0);

    // Few rounds: the future doesn't matter, cheaters take over
    auto shortGame = evolve(Population{{"Copycat", 10}, {"Always Hoard", 10}}, p, 1, 0.0, 20, 3, 7);
    CHECK(shortGame.count("Copycat") == 0);

    // Tragedy of the commons
    CHECK(simulateReef(100, 100, 0.4, {2, 2, 2, 2}, 50) > 50);   // sustainable
    CHECK(simulateReef(100, 100, 0.4, {8, 8, 8, 8}, 50) == 0);   // collapse

    // Stag Hunt: two pure equilibria and no dominant action
    auto sh = stagHunt();
    CHECK(sh.pureEquilibria().size() == 2);
    CHECK(!sh.rowDominant(0) && !sh.rowDominant(1));
    // Chicken: the two equilibria are the asymmetric ones
    auto ch = chicken();
    auto ce = ch.pureEquilibria();
    CHECK(ce.size() == 2 && ce[0].first != ce[0].second && ce[1].first != ce[1].second);
    // Prisoner's dilemma as a 2x2: hiding is dominant, one equilibrium
    Game2x2 pd; pd.pay[0][0] = {3, 3}; pd.pay[0][1] = {0, 5}; pd.pay[1][0] = {5, 0}; pd.pay[1][1] = {1, 1};
    CHECK(pd.rowDominant(1) && pd.pureEquilibria().size() == 1);

    // Pattern predictor beats a repetitive player, not a random one
    {   PatternPredictor pp(3); std::mt19937 r2(3); int hits = 0;
        for (int i = 0; i < 90; ++i) { int c = i % 3; hits += pp.predict(r2) == c; pp.observe(c); }
        CHECK(hits > 70);
        PatternPredictor pr(3); int rh = 0; std::uniform_int_distribution<int> d(0, 2);
        for (int i = 0; i < 300; ++i) { int c = d(r2); rh += pr.predict(r2) == c; pr.observe(c); }
        CHECK(rh < 130); }

    // Centipede: backward induction says take immediately
    CHECK(centipedeBackwardInduction(6, 4, 4)[0]);

    // Reef: a catch limit with a fine keeps the reef alive
    {   ReefGame free_; for (int s = 0; s < 20; ++s) free_.season({9, 9, 9, 9});
        ReefGame ruled; ruled.limit = 2; ruled.fine = 2;
        for (int s = 0; s < 20; ++s) ruled.season({2, 2, 2, 2});
        CHECK(free_.collapsed() && !ruled.collapsed()); }

    std::printf(failures ? "%d failure(s)\n" : "all sim tests passed\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
