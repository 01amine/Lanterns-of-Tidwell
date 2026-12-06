// Act 3: The Fog Lantern (noise, misunderstandings, forgiveness)
#include "acts/act.hpp"
#include "acts/tournament_view.hpp"
#include "sim/strategies.hpp"

namespace tw {
namespace {
constexpr int kRounds = 6;

class Act3 : public Act {
public:
    using Act::Act;
    int id() const override { return 3; }
    Zone zone() const override { return Zone::Cliffs; }
    std::string objective() const override {
        if (c.world.zone != Zone::Cliffs) return "Take the east road to the Fog Cliffs";
        switch (phase_) {
            case P::Arrive: return "Find Old Odo across the chasm";
            case P::Signals: return std::string("Signal across the fog with ") + (partner_ == 0 ? "Marta" : "Old Odo");
            case P::Bet: return "Predict the fog season";
            default: return "Answer Fennick's puzzles";
        }
    }
    bool modal() const override { return open_ || tv_.open; }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Cliffs || phase_ != P::Arrive) return false;
        if (who == "odo" || who == "marta" || who == "bram" || who == "fennick") {
            phase_ = P::Signals;
            c.log("\"event\":\"fog_start\"");
            c.dlg.say("Old Odo", "Master", "Welcome to the cliffs, keeper. Each night, keepers on both sides of the chasm signal each other with lanterns.");
            c.dlg.say("Old Odo", "Master", "Green means 'I'll share the catch with you'. Red means 'I'm keeping mine'. Same game as the market...");
            c.dlg.say("Old Odo", "Master", "...except for the fog. Sometimes it changes the colour on the way across. A green can arrive red.");
            c.dlg.say("Marta", "Woman", "Signal with me first, dear. And remember: one red from you and I'm done with you.",
                      [this](int) { startPartner(0); });
            return true;
        }
        return false;
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float t) override {
        if (tv_.open) { tv_.draw(r, font, in, c, 1.0f / 60.0f); return; }
        if (!open_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.03f, 0.05f, 0.09f, 0.55f});
        float pw = std::min(W * 0.94f, 300 * u), ph = std::min(H * 0.9f, 185 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u, false);
        std::string who = partner_ == 0 ? "Marta" : "Old Odo";
        textCentered(font, "Lantern signals with " + who + "  (night " + std::to_string(std::min(round_ + 1, kRounds)) + " of " + std::to_string(kRounds) + ")",
                     W / 2, b.y + 7 * u, 9 * u, {0.98f, 0.9f, 0.7f});
        auto lantern = [&](float x, float y, sim::Move m, bool fogged) {
            Color col = m == sim::Move::Share ? kShareC : kHideC;
            r.rect(x, y, 8 * u, 10 * u, col, 2.5f * u, 4 * u);
            if (fogged) r.rect(x - 3 * u, y - 2 * u, 14 * u, 6 * u, {0.92f, 0.94f, 1.0f, 0.85f}, 3 * u);
        };
        float lx = b.x + 70 * u, top = b.y + 30 * u;
        font.draw("you meant:", b.x + 10 * u, top + 2 * u, 6.5f * u, {0.95f, 0.88f, 0.75f});
        font.draw("arrived as:", b.x + 10 * u, top + 20 * u, 6.5f * u, {0.95f, 0.88f, 0.75f});
        font.draw(who + ":", b.x + 10 * u, top + 38 * u, 6.5f * u, {0.95f, 0.88f, 0.75f});
        for (size_t i = 0; i < intended_.size(); ++i) {
            float x = lx + i * 18 * u;
            lantern(x, top, intended_[i], false);
            lantern(x, top + 18 * u, arrived_[i], arrived_[i] != intended_[i]);
            lantern(x, top + 36 * u, theirs_[i], false);
        }
        if (!message_.empty()) textWrapped(font, message_, b.x + 12 * u, top + 56 * u, 7.5f * u, pw - 24 * u, {1.0f, 0.92f, 0.75f});
        float by = b.y + ph - 26 * u;
        if (round_ < kRounds) {
            if (button(r, font, in, {W / 2 - 105 * u, by, 100 * u, 18 * u}, "Green: I'll share", kShareC)) send(sim::Move::Share);
            if (button(r, font, in, {W / 2 + 5 * u, by, 100 * u, 18 * u}, "Red: I keep mine", kHideC)) send(sim::Move::Hoard);
        } else if (button(r, font, in, {W / 2 - 50 * u, by, 100 * u, 18 * u}, "Continue", kGoldC)) {
            open_ = false;
            finishPartner();
        }
        (void)t;
    }

private:
    enum class P { Arrive, Signals, Bet, Quiz };
    P phase_ = P::Arrive;
    bool open_ = false;
    int partner_ = 0, round_ = 0, flipsSeen_ = 0, forgaveOdo_ = 0, martaFeud_ = 0;
    std::unique_ptr<sim::Strategy> strat_;
    std::vector<sim::Move> intended_, arrived_, theirs_;
    std::string message_;
    TournamentView tv_;
    std::mt19937 rng_{5};
    bool predicted_ = false;

    void startPartner(int p) {
        partner_ = p; round_ = 0;
        intended_.clear(); arrived_.clear(); theirs_.clear(); message_.clear();
        strat_ = sim::makeByName(p == 0 ? "Grudger" : "Forgiver");
        open_ = true;
    }

    void send(sim::Move m) {
        // The fog flips your signal on a fixed night (so everyone sees it) and occasionally at random.
        int fogNight = partner_ == 0 ? 2 : 1;
        bool flip = round_ == fogNight || (round_ > fogNight + 1 && std::bernoulli_distribution(0.1)(rng_));
        sim::Move arrived = flip ? (m == sim::Move::Share ? sim::Move::Hoard : sim::Move::Share) : m;
        sim::Move them = strat_->decide(theirs_, arrived_, rng_);
        intended_.push_back(m); arrived_.push_back(arrived); theirs_.push_back(them);
        if (flip) { flipsSeen_++; c.sfx("Sounds/Menu/Cancel.wav"); } else c.sfx("Sounds/Menu/Move2.wav");
        c.log("\"event\":\"fog_signal\",\"partner\":" + std::to_string(partner_) + ",\"round\":" + std::to_string(round_ + 1) +
              ",\"meant\":\"" + (m == sim::Move::Share ? "share" : "keep") + "\",\"flipped\":" + (flip ? "true" : "false"));
        if (partner_ == 1 && round_ > 0 && arrived_[size_t(round_ - 1)] != intended_[size_t(round_ - 1)] && m == sim::Move::Share) forgaveOdo_ = 1;
        std::string who = partner_ == 0 ? "Marta" : "Odo";
        if (flip && m == sim::Move::Share) message_ = "The fog turned your green into RED! " + who + " thinks you betrayed them.";
        else if (flip) message_ = "The fog turned your red into green. Lucky you...";
        else if (them == sim::Move::Hoard && partner_ == 0) message_ = "Marta answers with red. She won't forgive, ever.";
        else if (them == sim::Move::Hoard) message_ = "Odo answers with red... once.";
        else message_ = who + " answers with green.";
        round_++;
    }

    void finishPartner() {
        if (partner_ == 0) {
            int reds = 0;
            for (auto m : theirs_) reds += m == sim::Move::Hoard;
            martaFeud_ = reds;
            c.dlg.say("Marta", "Woman", "You sent RED. I saw it with my own eyes. We're finished.");
            c.dlg.ask("Wren", "Boy", "But the fog changed my signal! What should Marta have done?",
                      {"Give me a second chance", "Exactly what she did: punish forever"}, [this](int ch) {
                          c.log("\"event\":\"reflection\",\"act\":3,\"choice\":" + std::to_string(ch));
                          c.dlg.say("Old Odo", "Master", ch == 0 ? "Yes. In the fog, mistakes happen. Someone who never forgives ends up at war with everyone."
                                                                 : "Then every accident becomes a war that never ends. Look how many reds she sent after one mistake.");
                          c.dlg.say("Old Odo", "Master", "Now signal with ME. I forgive one red. Two in a row, though, and I'll answer red.",
                                    [this](int) { startPartner(1); });
                      });
        } else {
            c.dlg.say("Old Odo", "Master", "See? When the fog flipped your signal, I let it go, and we went back to green.");
            c.dlg.say("Fennick", "Inspector", "A fog season, then! Everyone signals everyone for 20 nights, and the fog flips 1 signal in 10.");
            c.dlg.say("Fennick", "Inspector", "Bet your shells: who comes out ahead?", [this](int) {
                phase_ = P::Bet;
                tv_.start("Fog Season", "20 nights of signals, and 1 in 10 signals gets flipped by the fog. Who ends up with the most fish?",
                          {{"Copycat", "Bram", "Villager2"}, {"Grudger", "Marta", "Woman"}, {"Forgiver", "Old Odo", "Master"},
                           {"Always Hoard", "Silas", "Noble"}},
                          20, 0.1, 77, [this](bool right, int pick) {
                              predicted_ = right;
                              c.log("\"event\":\"prediction\",\"act\":3,\"pick\":" + std::to_string(pick) + ",\"correct\":" + (right ? "true" : "false"));
                              lesson();
                          });
            });
        }
    }

    void lesson() {
        phase_ = P::Quiz;
        c.dlg.say("Old Odo", "Master", "In clear weather, copying is enough. In fog, a little forgiveness keeps friendships from collapsing over accidents.");
        quiz({{"Fennick", "Inspector", "Your friend's text message arrives sounding rude. They're usually kind. Best move?",
               {"Be rude back, forever", "Assume it was a mistake, give them a chance"}, 1,
               "Exactly. Messages get garbled; forgiving one slip keeps the friendship.", "Careful: that's how one garbled message becomes a lifelong feud."},
              {"Fennick", "Inspector", "Why did Marta end up sending so many reds?",
               {"Because she never forgives, so one fog mistake started an endless feud", "Because she hates lanterns"}, 0,
               "Yes. A grudge plus noise equals war.", "Ha! No: she never forgives, and the fog gave her one 'betrayal'."},
              {"Fennick", "Inspector", "Is it smart to forgive EVERY red, always?",
               {"Yes, always forgive", "No: forgive a slip, but not someone who keeps doing it"}, 1,
               "Right. Forgive a little, not infinitely.", "Then Silas would cheat you forever. Forgive a slip, not a habit."}},
             [this](int score) {
                 int stars = std::min(3, (score >= 2 ? 1 : 0) + forgaveOdo_ + (predicted_ ? 1 : 0));
                 complete("Forgive a Little", "journal page restored. Scholars call this noise",
                          "In the real world, signals get garbled and accidents look like betrayals.\n\n"
                          "Never forgiving turns one mistake into a war. Forgiving a single slip (but not a habit) keeps cooperation alive.\n\n"
                          "Be clear, be kind, and don't be a pushover.",
                          stars, {"noise", "forgiveness"}, [this] {
                              c.dlg.say("Fennick", "Inspector", "Three lanterns! Next: Coral Beach. The reef families are fishing it bare...");
                              c.dlg.say("Fennick", "Inspector", "Take the road south-east from the village, past the crane.");
                          });
             });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct3(Ctx& c) { return std::make_unique<Act3>(c); }

}  // namespace tw
