#include "sim/strategies.hpp"
#include <stdexcept>

namespace tw::sim {

int Payoffs::get(Move me, Move them) const {
    if (me == Move::Share) return them == Move::Share ? reward : sucker;
    return them == Move::Share ? temptation : punishment;
}

namespace {
using H = std::vector<Move>;

struct Copycat : Strategy {
    std::string name() const override { return "Copycat"; }
    Move decide(const H&, const H& t, std::mt19937&) override { return t.empty() ? Move::Share : t.back(); }
};
struct AlwaysShare : Strategy {
    std::string name() const override { return "Always Share"; }
    Move decide(const H&, const H&, std::mt19937&) override { return Move::Share; }
};
struct AlwaysHoard : Strategy {
    std::string name() const override { return "Always Hoard"; }
    Move decide(const H&, const H&, std::mt19937&) override { return Move::Hoard; }
};
struct Grudger : Strategy {
    std::string name() const override { return "Grudger"; }
    Move decide(const H&, const H& t, std::mt19937&) override {
        for (Move m : t) if (m == Move::Hoard) return Move::Hoard;
        return Move::Share;
    }
};
struct Detective : Strategy {
    std::string name() const override { return "Detective"; }
    Move decide(const H&, const H& t, std::mt19937&) override {
        static const Move opening[4] = {Move::Share, Move::Hoard, Move::Share, Move::Share};
        if (t.size() < 4) return opening[t.size()];
        bool retaliated = false;
        for (size_t i = 0; i < 4; ++i) if (t[i] == Move::Hoard) retaliated = true;
        if (!retaliated) return Move::Hoard;           // exploit pushovers
        return t.back();                               // otherwise act as Copycat
    }
};
struct Forgiver : Strategy {
    std::string name() const override { return "Forgiver"; }
    Move decide(const H&, const H& t, std::mt19937&) override {
        size_t n = t.size();
        if (n >= 2 && t[n - 1] == Move::Hoard && t[n - 2] == Move::Hoard) return Move::Hoard;
        return Move::Share;
    }
};
struct RandomS : Strategy {
    std::string name() const override { return "Random"; }
    Move decide(const H&, const H&, std::mt19937& r) override {
        return std::bernoulli_distribution(0.5)(r) ? Move::Share : Move::Hoard;
    }
};
}  // namespace

std::unique_ptr<Strategy> makeCopycat() { return std::make_unique<Copycat>(); }
std::unique_ptr<Strategy> makeAlwaysShare() { return std::make_unique<AlwaysShare>(); }
std::unique_ptr<Strategy> makeAlwaysHoard() { return std::make_unique<AlwaysHoard>(); }
std::unique_ptr<Strategy> makeGrudger() { return std::make_unique<Grudger>(); }
std::unique_ptr<Strategy> makeDetective() { return std::make_unique<Detective>(); }
std::unique_ptr<Strategy> makeForgiver() { return std::make_unique<Forgiver>(); }
std::unique_ptr<Strategy> makeRandom() { return std::make_unique<RandomS>(); }

std::vector<std::string> allStrategyNames() {
    return {"Copycat", "Always Share", "Always Hoard", "Grudger", "Detective", "Forgiver", "Random"};
}

std::unique_ptr<Strategy> makeByName(const std::string& n) {
    if (n == "Copycat") return makeCopycat();
    if (n == "Always Share") return makeAlwaysShare();
    if (n == "Always Hoard") return makeAlwaysHoard();
    if (n == "Grudger") return makeGrudger();
    if (n == "Detective") return makeDetective();
    if (n == "Forgiver") return makeForgiver();
    if (n == "Random") return makeRandom();
    throw std::invalid_argument("unknown strategy: " + n);
}

}  // namespace tw::sim
