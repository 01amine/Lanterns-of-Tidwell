// Act 4: The Reef Lantern (tragedy of the commons, rules and enforcement)
#include "acts/act.hpp"
#include "sim/games.hpp"
#include <numeric>

namespace tw {
namespace {
constexpr int kSeasons = 8;
const char* kFam[4] = {"You", "Nell", "Tobin", "Gus"};

class Act4 : public Act {
public:
    using Act::Act;
    int id() const override { return 4; }
    Zone zone() const override { return Zone::Reef; }
    std::string objective() const override {
        if (c.world.zone != Zone::Reef) return "Take the south-east road to Coral Beach";
        switch (phase_) {
            case P::Arrive: return "Talk to the reef families";
            case P::Fish: return round_ == 0 ? "Fish the reef: season " + std::to_string(std::min(season_ + 1, kSeasons)) + " of 8"
                                             : "Fish with your new rule: season " + std::to_string(std::min(season_ + 1, kSeasons)) + " of 8";
            default: return "Answer Fennick's puzzles";
        }
    }
    bool modal() const override { return open_; }
    void update(float dt) override {
        float target = float(reef_.stock / reef_.capacity);
        c.world.reefHealth += (target - c.world.reefHealth) * std::min(1.0f, dt * 2);
    }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Reef || phase_ != P::Arrive) return false;
        if (who == "nell" || who == "tobin" || who == "gus" || who == "fennick") {
            phase_ = P::Fish;
            c.log("\"event\":\"reef_start\"");
            c.dlg.say("Nell", "Villager3", "Four families, one reef. Each season every boat decides how many nets to cast.");
            c.dlg.say("Gus", "Caveman2", "The reef grows back... slowly. Fish too hard and there's nothing left to grow back.");
            c.dlg.say("Tobin", "Villager4", "But if I hold back and Nell doesn't, she just gets MY fish. So why would I hold back?");
            c.dlg.say("Fennick", "Inspector", "Watch the coral, keeper. It tells the truth.", [this](int) { startRound(); });
            return true;
        }
        return false;
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float) override {
        if (!open_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        float pw = std::min(W * 0.62f, 210 * u), ph = std::min(H * 0.9f, 180 * u);
        Box b{W - pw - 8 * u, (H - ph) / 2, pw, ph};   // side panel so the reef stays visible
        panel(r, b, u);
        textCentered(font, (round_ == 0 ? "Season " : "Ruled season ") + std::to_string(std::min(season_ + 1, kSeasons)) + " / 8",
                     b.x + pw / 2, b.y + 6 * u, 10 * u, kInkC);
        if (round_ == 1) textCentered(font, ruleName(), b.x + pw / 2, b.y + 19 * u, 6 * u, {0.5f, 0.35f, 0.2f});
        // reef health bar
        float hp = float(reef_.stock / reef_.capacity);
        float bx = b.x + 10 * u, by = b.y + 28 * u, bw = pw - 20 * u;
        font.draw("Reef health", bx, by, 6.5f * u, kInkC);
        r.rect(bx, by + 9 * u, bw, 7 * u, {0.75f, 0.68f, 0.55f}, 3 * u);
        r.rect(bx, by + 9 * u, bw * hp, 7 * u, hp > 0.5f ? Color{0.3f, 0.7f, 0.75f} : (hp > 0.2f ? kGoldC : kHideC), 3 * u);
        // families
        float ty = by + 22 * u;
        for (int i = 0; i < 4; ++i) {
            std::string line = std::string(kFam[i]) + ": " + std::to_string(int(total_[size_t(i)])) + " fish";
            if (!lastCatch_.empty()) line += "   (cast " + std::to_string(int(lastAsk_[size_t(i)])) + ")";
            font.draw(line, bx, ty + i * 10 * u, 7 * u, i == 0 ? Color{0.2f, 0.45f, 0.6f} : kInkC);
        }
        if (!note_.empty()) textWrapped(font, note_, bx, ty + 44 * u, 6.5f * u, bw, {0.55f, 0.3f, 0.2f});
        float cy = b.y + ph - 44 * u;
        if (season_ < kSeasons && !reef_.collapsed()) {
            font.draw("How many nets will you cast?", bx, cy, 7 * u, kInkC);
            float nb = (bw - 6 * 2 * u) / 7.0f;
            for (int n = 0; n <= 6; ++n)
                if (button(r, font, in, {bx + n * (nb + 2 * u), cy + 11 * u, nb, 15 * u}, std::to_string(n),
                           n <= 2 ? kShareC : (n <= 4 ? kGoldC : kHideC)))
                    cast(n);
        } else if (button(r, font, in, {b.x + pw / 2 - 45 * u, cy + 10 * u, 90 * u, 17 * u}, "Continue", kGoldC)) {
            open_ = false;
            endRound();
        }
    }

private:
    enum class P { Arrive, Fish, Quiz };
    P phase_ = P::Arrive;
    bool open_ = false;
    int round_ = 0, season_ = 0, rule_ = 0, collapseSeason_ = -1;
    sim::ReefGame reef_;
    std::array<double, 4> total_{};
    std::vector<double> lastCatch_, lastAsk_;
    std::vector<int> myCasts_;
    std::string note_;
    double firstRoundFish_ = 0;

    std::string ruleName() const {
        return rule_ == 0 ? "No rules" : (rule_ == 1 ? "Rule: max 2 nets (no fine)" : "Rule: max 2 nets, cheaters pay a fine");
    }

    void startRound() {
        reef_ = sim::ReefGame{};
        reef_.growth = 0.35;
        if (round_ == 1 && rule_ > 0) { reef_.limit = 2; reef_.fine = rule_ == 2 ? 3 : 0; }
        season_ = 0; total_ = {}; lastCatch_.clear(); note_.clear(); collapseSeason_ = -1;
        open_ = true;
    }

    void cast(int n) {
        myCasts_.push_back(n);
        double avgOthers = lastAsk_.empty() ? 3 : (lastAsk_[1] + lastAsk_[2] + lastAsk_[3]) / 3.0;
        double nell = 5, tobin = std::round(avgOthers), gus = 3;
        if (!lastAsk_.empty() && (lastAsk_[0] > 4 || lastAsk_[1] > 4)) gus = 4;
        if (round_ == 1 && rule_ == 2) nell = tobin = gus = 2;                  // the fine makes cheating pointless
        if (round_ == 1 && rule_ == 1) { tobin = 2; gus = 2; }                   // Nell ignores a rule nobody enforces
        lastAsk_ = {double(n), nell, tobin, gus};
        lastCatch_ = reef_.season(lastAsk_);
        for (int i = 0; i < 4; ++i) total_[size_t(i)] += std::max(0.0, lastCatch_[size_t(i)]);
        season_++;
        c.sfx(reef_.collapsed() ? "Sounds/Menu/Cancel.wav" : "Sounds/Bonus/Coin2.wav");
        c.log("\"event\":\"reef_cast\",\"round\":" + std::to_string(round_) + ",\"season\":" + std::to_string(season_) +
              ",\"nets\":" + std::to_string(n) + ",\"stock\":" + std::to_string(int(reef_.stock)));
        if (reef_.collapsed() && collapseSeason_ < 0) { collapseSeason_ = season_; note_ = "The reef is dead. Grey coral, no fish. Nobody catches anything any more."; }
        else if (reef_.stock < 40) note_ = "The coral is turning grey...";
        else note_.clear();
    }

    void endRound() {
        if (round_ == 0) {
            firstRoundFish_ = total_[0];
            bool died = collapseSeason_ > 0;
            c.dlg.say("Gus", "Caveman2", died ? "It's gone. We fished the reef to death in " + std::to_string(collapseSeason_) + " seasons."
                                              : "The reef barely survived. Everyone grabbed what they could.");
            c.dlg.say("Nell", "Villager3", "Don't look at me! If I'd held back, Tobin would've taken my share anyway.");
            c.dlg.say("Fennick", "Inspector", "Everyone did what was best for themselves, and the shared reef paid the price. A classic.");
            c.dlg.ask("Wren", "Boy", "We need a rule for the reef. What do I propose?",
                      {"No rules: everyone fishes as they like", "Max 2 nets each (on your honour)", "Max 2 nets each, cheaters pay a fine"},
                      [this](int ch) {
                          rule_ = ch;
                          c.log("\"event\":\"reef_rule\",\"rule\":" + std::to_string(ch));
                          const char* reply[] = {"Same as before, then. Let's see if it ends the same way.",
                                                 "On our honour? Hmm. Let's see if everyone keeps their word.",
                                                 "A fine for cheaters? Then holding back is actually worth it. Let's try."};
                          c.dlg.say("Gus", "Caveman2", reply[ch], [this](int) { round_ = 1; c.world.reefHealth = 1; startRound(); });
                      });
        } else {
            bool alive = !reef_.collapsed();
            c.dlg.say("Fennick", "Inspector", alive ? (reef_.stock > 50 ? std::string("The reef lives, and it is healthy! It will keep feeding all four families next year, and the year after.") : std::string("The reef survived... barely. Look how grey it is. One more year like this and it is gone."))
                                                    : std::string("Gone again. A rule nobody enforces is just a polite suggestion."));
            if (rule_ == 1) c.dlg.say("Nell", "Villager3", "What? Nobody was checking! If I don't take them, someone else will.");
            lesson(alive);
        }
    }

    void lesson(bool alive) {
        phase_ = P::Quiz;
        double avg = myCasts_.empty() ? 0 : std::accumulate(myCasts_.begin(), myCasts_.end(), 0.0) / double(myCasts_.size());
        quiz({{"Fennick", "Inspector", "A town park gets trashed because each person thinks 'my one wrapper won't matter'. That's like...",
               {"The reef", "The bridge", "Nothing we've seen"}, 0,
               "Yes: a shared thing, ruined by everyone's small selfish choice.", "It's the reef again: shared, and ruined bit by bit."},
              {"Fennick", "Inspector", "Why did '2 nets on your honour' fail when the fine version worked?",
               {"Because without a fine, cheating still pays", "Because 2 is an unlucky number"}, 0,
               "Exactly. Rules need teeth.", "Not luck: without a fine, breaking the rule still paid off."},
              {"Fennick", "Inspector", "If every family fishes a little less, what happens to each family's catch over many seasons?",
               {"Everyone ends up with more", "Everyone ends up with less"}, 0,
               "More. The reef keeps giving.", "Think about the coral: a living reef keeps feeding everyone."}},
             [this, alive, avg](int score) {
                 int stars = std::min(3, (score >= 2 ? 1 : 0) + (rule_ == 2 ? 1 : 0) + ((alive && avg <= 3.5) ? 1 : 0));
                 complete("The Shared Field", "journal page restored. Scholars call this the tragedy of the commons",
                          "When something belongs to everyone, each person is tempted to take a little more, and together we destroy it.\n\n"
                          "Good intentions aren't enough. Shared things survive when there are fair rules, and when breaking them costs something.\n\n"
                          "Take care of what we share, or nobody will have it.",
                          stars, {"commons", "rules"}, [this] {
                              c.dlg.say("Gus", "Caveman2", "Four lanterns. Now, if you could do something about the Twin Farms...");
                              c.dlg.say("Gus", "Caveman2", "Kael and Juno haven't spoken in months. The farm road is west of the village square.");
                          });
             });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct4(Ctx& c) { return std::make_unique<Act4>(c); }

}  // namespace tw
