// Act 2: The Market Lantern (repeated games, reputation, Tit-for-Tat)
#include "acts/act.hpp"
#include "acts/tournament_view.hpp"
#include "sim/strategies.hpp"

namespace tw {
namespace {
constexpr int kDays = 5;

class Act2 : public Act {
public:
    using Act::Act;
    int id() const override { return 2; }
    Zone zone() const override { return Zone::Market; }
    std::string objective() const override {
        if (c.world.zone != Zone::Market) return "Follow the north road to Market Street";
        switch (phase_) {
            case P::Arrive: return "Talk to Bram in the market";
            case P::Days: return "Market day " + std::to_string(std::min(day_ + 1, kDays)) + " of 5";
            case P::Bet: return "Bet on the season tournament";
            default: return "Answer Fennick's puzzles";
        }
    }
    std::string stats() const override {
        if (phase_ == P::Arrive) return "";
        return "Coins: " + std::to_string(coins_) + "    Shells: " + std::to_string(c.prog.shells);
    }
    bool modal() const override { return (phase_ == P::Days && dayOpen_) || tv_.open; }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Market) return false;
        if (phase_ == P::Arrive && (who == "bram" || who == "marta" || who == "fennick" || who == "silas")) {
            phase_ = P::Days;
            c.log("\"event\":\"market_start\"");
            c.dlg.say("Bram", "Villager2", "Market's open again, thanks to you. Here's the thing: you'll trade with the same four of us EVERY day.");
            c.dlg.say("Marta", "Woman", "Each day you can deal fair with me... or cheat me. Remember what I told you about cheating, dear.");
            c.dlg.say("Fennick", "Inspector", "And we'll ALL remember what you did yesterday. That changes everything, you'll see.");
            c.dlg.say("Bram", "Villager2", "Fair deal both ways: 3 coins each. Cheat someone who's fair: you get 5, they get nothing. Both cheat: 1 each.",
                      [this](int) { openDay(); });
            return true;
        }
        return false;
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float) override {
        float dt = 1.0f / 60.0f;
        if (tv_.open) { tv_.draw(r, font, in, c, dt); return; }
        if (phase_ != P::Days || !dayOpen_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.55f});
        float pw = std::min(W * 0.95f, 320 * u), ph = std::min(H * 0.92f, 200 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "Market day " + std::to_string(day_ + 1) + " of " + std::to_string(kDays), W / 2, b.y + 7 * u, 12 * u, kInkC);
        textCentered(font, revealed_ ? "The stalls open. Here's what everyone did." : "Choose how you'll deal with each trader today.",
                     W / 2, b.y + 22 * u, 7 * u, {0.45f, 0.32f, 0.22f});
        float cw = (pw - 20 * u) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            Trader& t = traders_[size_t(i)];
            float x = b.x + 10 * u + i * cw, y = b.y + 36 * u;
            r.rect(x + 2 * u, y, cw - 4 * u, ph - 70 * u, {0.93f, 0.85f, 0.68f}, 3 * u);
            auto face = c.assets.faces.find(t.face);
            float fs = std::min(cw * 0.45f, 34 * u);
            if (face != c.assets.faces.end()) r.sprite(face->second, {0, 0, 38, 38}, x + (cw - fs) / 2, y + 4 * u, fs, fs);
            textCentered(font, t.name, x + cw / 2, y + fs + 6 * u, 8 * u, kInkC);
            // memory: what they remember you did
            textCentered(font, "remembers:", x + cw / 2, y + fs + 17 * u, 5.5f * u, {0.5f, 0.4f, 0.3f});
            for (size_t k = 0; k < t.mine.size(); ++k) {
                float dx = x + cw / 2 - t.mine.size() * 3.5f * u + k * 7 * u;
                r.rect(dx, y + fs + 25 * u, 5 * u, 5 * u, t.mine[k] == sim::Move::Share ? kShareC : kHideC, 2.5f * u);
            }
            float by = y + fs + 34 * u;
            if (!revealed_) {
                if (button(r, font, in, {x + 6 * u, by, cw - 12 * u, 15 * u}, "Fair deal", pick_[size_t(i)] == 0 ? kShareC : Color{0.82f, 0.9f, 0.8f})) pick_[size_t(i)] = 0;
                if (button(r, font, in, {x + 6 * u, by + 18 * u, cw - 12 * u, 15 * u}, "Cheat", pick_[size_t(i)] == 1 ? kHideC : Color{0.95f, 0.82f, 0.8f})) pick_[size_t(i)] = 1;
            } else {
                bool theyShared = t.theirs.back() == sim::Move::Share;
                textCentered(font, theyShared ? "dealt fair" : "CHEATED", x + cw / 2, by, 8 * u, theyShared ? Color{0.2f, 0.55f, 0.25f} : Color{0.7f, 0.2f, 0.15f});
                textCentered(font, "you +" + std::to_string(t.lastGain), x + cw / 2, by + 13 * u, 7.5f * u, kInkC);
                textCentered(font, t.mood(), x + cw / 2, by + 25 * u, 6 * u, {0.45f, 0.32f, 0.22f});
            }
        }
        float by = b.y + ph - 26 * u;
        bool all = pick_[0] >= 0 && pick_[1] >= 0 && pick_[2] >= 0 && pick_[3] >= 0;
        if (!revealed_) {
            if (button(r, font, in, {W / 2 - 50 * u, by, 100 * u, 18 * u}, "Open the stalls", kGoldC, all)) reveal();
        } else if (button(r, font, in, {W / 2 - 50 * u, by, 100 * u, 18 * u}, day_ + 1 < kDays ? "Next day" : "End of the week", kGoldC)) {
            dayOpen_ = false;
            if (++day_ < kDays) dayComment();
            else afterDays();
        }
    }

private:
    enum class P { Arrive, Days, Bet, Quiz };
    struct Trader {
        std::string id, name, face, strategyName;
        std::unique_ptr<sim::Strategy> strat;
        std::vector<sim::Move> mine, theirs;   // mine = what Wren did to them
        int lastGain = 0;
        std::string mood() const {
            if (theirs.empty()) return "";
            if (strategyName == "Grudger" && std::find(mine.begin(), mine.end(), sim::Move::Hoard) != mine.end()) return "\"Never again.\"";
            if (strategyName == "Always Hoard") return "\"Heh heh.\"";
            return mine.back() == sim::Move::Share ? "\"Pleasure!\"" : "\"I'll remember that.\"";
        }
    };
    P phase_ = P::Arrive;
    int day_ = 0, coins_ = 0;
    bool dayOpen_ = false, revealed_ = false;
    std::array<int, 4> pick_{-1, -1, -1, -1};
    std::vector<Trader> traders_;
    TournamentView tv_;
    std::mt19937 rng_{11};

    void openDay() {
        if (traders_.empty()) {
            auto add = [&](const char* id, const char* name, const char* face, const char* strat) {
                Trader t; t.id = id; t.name = name; t.face = face; t.strategyName = strat; t.strat = sim::makeByName(strat);
                traders_.push_back(std::move(t));
            };
            add("bram", "Bram", "Villager2", "Copycat");
            add("marta", "Marta", "Woman", "Grudger");
            add("fennick", "Fennick", "Inspector", "Detective");
            add("silas", "Silas", "Noble", "Always Hoard");
        }
        pick_ = {-1, -1, -1, -1};
        revealed_ = false; dayOpen_ = true;
    }

    void reveal() {
        sim::Payoffs pay;
        for (int i = 0; i < 4; ++i) {
            Trader& t = traders_[size_t(i)];
            sim::Move me = pick_[size_t(i)] == 0 ? sim::Move::Share : sim::Move::Hoard;
            sim::Move them = t.strat->decide(t.theirs, t.mine, rng_);
            t.lastGain = pay.get(me, them);
            coins_ += t.lastGain;
            t.mine.push_back(me); t.theirs.push_back(them);
            c.log("\"event\":\"market_trade\",\"day\":" + std::to_string(day_ + 1) + ",\"with\":\"" + t.id + "\",\"me\":\"" +
                  (me == sim::Move::Share ? "fair" : "cheat") + "\",\"them\":\"" + (them == sim::Move::Share ? "fair" : "cheat") + "\"");
        }
        revealed_ = true;
        c.sfx("Sounds/Bonus/Coin3.wav");
    }

    bool cheated(const Trader& t) const { return std::find(t.mine.begin(), t.mine.end(), sim::Move::Hoard) != t.mine.end(); }

    void dayComment() {
        const Trader& marta = traders_[1];
        const Trader& fen = traders_[2];
        const Trader& silas = traders_[3];
        if (day_ == 1) c.dlg.say("Bram", "Villager2", "Notice something? I do whatever YOU did to me yesterday. Be fair, I'm fair. Cheat me, and I cheat you back... once.");
        else if (day_ == 2 && cheated(marta)) c.dlg.say("Marta", "Woman", "You cheated me. I told you. My bread is closed to you. Forever.");
        else if (day_ == 2) c.dlg.say("Marta", "Woman", "Still honest with me, dear. Good. Keep it that way.");
        else if (day_ == 3 && !cheated(fen)) c.dlg.say("Fennick", "Inspector", "I cheated you on day two and you never hit back... so why would I stop? Pushovers get pushed!");
        else if (day_ == 3) c.dlg.say("Fennick", "Inspector", "You hit back when I tested you. Very well. I'll behave myself from now on.");
        else if (day_ == 4 && silas.mine.back() == sim::Move::Share) c.dlg.say("Silas", "Noble", "Still dealing fair with me? I'll never stop cheating you, you know. Never.");
        else c.dlg.say("Pip", "Child", "One more market day, Wren!");
        c.dlg.say("", "", "A new morning at the market.", [this](int) { openDay(); });
    }

    void afterDays() {
        const Trader& bram = traders_[0];
        const Trader& silas = traders_[3];
        int silasCheats = 0, bramFair = 0;
        for (size_t d = 1; d < silas.mine.size(); ++d) silasCheats += silas.mine[d] == sim::Move::Hoard;
        for (size_t d = 1; d < bram.mine.size(); ++d) bramFair += bram.mine[d] == sim::Move::Share;
        adapted_ = (silasCheats >= 3 ? 1 : 0) + (bramFair >= 3 ? 1 : 0);
        c.log("\"event\":\"market_adapt\",\"silas_cheats\":" + std::to_string(silasCheats) + ",\"bram_fair\":" + std::to_string(bramFair));
        c.dlg.say("Bram", "Villager2", "A week of trading. You made " + std::to_string(coins_) + " coins. Notice who was worth trusting?");
        c.dlg.say("Bram", "Villager2", "In a single night, cheating pays. Over a whole season, how you treat people comes back to you.");
        c.dlg.say("Fennick", "Inspector", "Shall we find out who REALLY does best? I'll run a whole season of everyone trading with everyone. 12 days each!");
        c.dlg.say("Fennick", "Inspector", "Place a bet with your shells. Pick who you think ends the season richest.", [this](int) {
            phase_ = P::Bet;
            tv_.start("Season Tournament", "Everyone trades with everyone for 12 days. Who ends the season with the most coins?",
                      {{"Copycat", "Bram", "Villager2"}, {"Always Hoard", "Silas", "Noble"}, {"Always Share", "Pip", "Child"},
                       {"Grudger", "Marta", "Woman"}, {"Detective", "Fennick", "Inspector"}},
                      12, 0.0, 21, [this](bool right, int pick) {
                          predicted_ = right;
                          c.log("\"event\":\"prediction\",\"act\":2,\"pick\":" + std::to_string(pick) + ",\"correct\":" + (right ? "true" : "false"));
                          lesson();
                      });
        });
    }

    void lesson() {
        phase_ = P::Quiz;
        auto& w = tv_.entries[size_t(tv_.winner)];
        c.dlg.say("Fennick", "Inspector", w.villager + " wins the season! Silas grabs a lot early on, then everybody stops trusting him.");
        c.dlg.say("Bram", "Villager2", "Nice first, never fooled twice. Start fair, then copy what they did. Scholars call that Tit-for-Tat.");
        quiz({{"Fennick", "Inspector", "Silas cheats everyone, every single day. After a few days, what happens to him?",
               {"He gets richer and richer", "Nobody deals fair with him anymore, so he earns little"}, 1,
               "Right. Cheating pays once; reputation costs forever.", "Think again: once people remember, they stop dealing fair with him."},
              {"Fennick", "Inspector", "Why did cheating win at the HARBOR but not at the MARKET?",
               {"Because the market people are nicer", "Because at the market we meet again tomorrow"}, 1,
               "Yes! When the future matters, trust can grow.", "Nicer? Hardly. It's that tomorrow exists. The future changes the game."},
              {"Fennick", "Inspector", "Two neighbours lend each other tools every weekend. One never returns them. What's the smart move for the other?",
               {"Keep lending forever", "Stop lending until they return things", "Steal their whole shed"}, 1,
               "Fair first, then copy. Tit-for-Tat, neighbour edition.", "Be nice first, but don't be a pushover: copy what they do."}},
             [this](int score) {
                 int stars = std::min(3, (score >= 2 ? 1 : 0) + adapted_ + (predicted_ ? 1 : 0));
                 complete("Tomorrow Matters", "journal page restored. Scholars call this a repeated game",
                          "When we meet again and again, how I treat people today comes back tomorrow.\n\n"
                          "The best trader was the one who started fair, never forgave cheating straight away, and never cheated first. "
                          "Scholars call that strategy Tit-for-Tat.\n\nReputation is worth more than one clever trick.",
                          stars, {"repeated", "titfortat"}, [this] {
                              c.dlg.say("Old Odo", "Master", "Two lanterns. Well done. But the fog is rolling in over the eastern cliffs, keeper...");
                              c.dlg.say("Old Odo", "Master", "Meet me there. Take the east road from the village square.");
                          });
             });
    }

    int adapted_ = 0;
    bool predicted_ = false;
};
}  // namespace

std::unique_ptr<Act> makeAct2(Ctx& c) { return std::make_unique<Act2>(c); }

}  // namespace tw
