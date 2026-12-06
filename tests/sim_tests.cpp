#include "sim/tournament.hpp"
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

    std::printf(failures ? "%d failure(s)\n" : "all sim tests passed\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
