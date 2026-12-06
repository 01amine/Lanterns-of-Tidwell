// Act 5: The Hill Lantern (Stag Hunt / coordination / Nash equilibria, then Chicken / commitment)
#include "acts/act.hpp"
#include "sim/games.hpp"
#include <cmath>

namespace tw {
namespace {
constexpr int kHunts = 4, kRaces = 3;

class Act5 : public Act {
public:
    using Act::Act;
    int id() const override { return 5; }
    Zone zone() const override { return Zone::Hill; }
    std::string objective() const override {
        if (c.world.zone != Zone::Hill) return "Take the west road to the Twin Farms";
        switch (phase_) {
            case P::Arrive: return "Talk to Kael or Juno";
            case P::Hunt: return "Hunt with Juno: day " + std::to_string(std::min(hunt_ + 1, kHunts)) + " of 4";
            case P::Race: return "The bridge race against Kael";
            default: return "Answer Fennick's puzzles";
        }
    }
    bool modal() const override { return raceOpen_; }
    bool focus(float& fx, float& fy) const override {
        if (phase_ != P::Hunt || c.world.zone != Zone::Hill) return false;
        fx = 18 * kTile; fy = 14 * kTile; return true;
    }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Hill || phase_ != P::Arrive) return false;
        if (who == "kael" || who == "juno" || who == "pip") {
            phase_ = P::Hunt;
            c.log("\"event\":\"hill_start\"");
            c.board = TallyBoard{};
            c.board.title = "Hunting board";
            c.board.rowL[0] = "you: boar"; c.board.rowL[1] = "you: hares";
            c.board.colL[0] = "Juno: boar"; c.board.colL[1] = "Juno: hares";
            c.board.themWord = "Juno";
            auto g = sim::stagHunt();
            for (int r = 0; r < 2; ++r) for (int k = 0; k < 2; ++k) { c.board.you[r][k] = g.pay[r][k][0]; c.board.them[r][k] = g.pay[r][k][1]; }
            c.board.visible = true;
            c.dlg.say("Juno", "Cavegirl2", "The Great Boar is back in the woods. It feeds BOTH farms for a week, but it takes two hunters to bring it down.");
            c.dlg.say("Kael", "Hunter", "Or you catch hares on your own. Small, but safe. You always bring something home.");
            c.dlg.say("Juno", "Cavegirl2", "The worst thing is to go after the boar alone. You come home with nothing.");
            c.dlg.say("Pip", "Child", "Wren, you hunt with Juno! There's a flag on the hilltop. You could raise it to tell her your plan...",
                      [this](int) { startHunt(); });
            return true;
        }
        return false;
    }

    void update(float dt) override {
        if (!raceOpen_ || !racing_) return;
        raceT_ += dt;
        if (!kaelSwerved_ && raceT_ >= kaelSwerveAt_) { kaelSwerved_ = true; c.sfx("Sounds/Menu/Move3.wav"); }
        if (raceT_ >= kRaceTime) finishRace();
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float t) override {
        if (!raceOpen_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.5f});
        float pw = std::min(W * 0.95f, 320 * u), ph = std::min(H * 0.9f, 175 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "The Bridge: race " + std::to_string(std::min(race_ + 1, kRaces)) + " of " + std::to_string(kRaces),
                     W / 2, b.y + 6 * u, 11 * u, kInkC);
        // river lane
        float ly = b.y + 40 * u, lh = 46 * u, lx = b.x + 10 * u, lw = pw - 20 * u;
        r.rect(lx, ly, lw, lh, {0.45f, 0.78f, 0.88f}, 4 * u);
        for (int i = 0; i < 8; ++i) r.rect(lx + std::fmod(t * 20 + i * 47, lw - 10 * u), ly + 6 * u + (i % 3) * 14 * u, 8 * u, 1.2f * u, {1, 1, 1, 0.5f});
        float mid = lx + lw / 2;
        r.rect(mid - 6 * u, ly - 4 * u, 12 * u, lh + 8 * u, {0.62f, 0.42f, 0.25f}, 2 * u);   // the narrow bridge arch
        float prog = std::min(1.0f, raceT_ / kRaceTime);
        float bw = 50 * u, bh = 20 * u, laneY = ly + lh / 2 - bh / 2;
        float myX = lx + prog * (lw / 2 - bw), myY = laneY + (mySwerved_ ? lh * 0.42f * std::min(1.0f, (raceT_ - mySwerveAt_) * 3) : 0);
        float kX = lx + lw - bw - prog * (lw / 2 - bw), kY = laneY - (kaelSwerved_ ? lh * 0.42f * std::min(1.0f, (raceT_ - kaelSwerveAt_) * 3) : 0);
        r.sprite(c.assets.boat, {0, 0, 80, 32}, myX, myY, bw, bh);
        r.sprite(c.assets.boat, {0, 0, 80, 32}, kX, kY, bw, bh, {1.0f, 0.85f, 0.85f}, true);
        font.draw("you", myX + bw * 0.35f, myY - 9 * u, 6 * u, kInkC);
        font.draw("Kael", kX + bw * 0.35f, kY - 9 * u, 6 * u, kInkC);
        if (iThrewOars_) font.draw("(no oars!)", myX, myY + bh + 1 * u, 5.5f * u, kHideC);
        if (kaelThrewOars_) font.draw("(no oars!)", kX, kY + bh + 1 * u, 5.5f * u, kHideC);
        if (crashed_) for (int i = 0; i < 10; ++i) r.rect(mid - 20 * u + i * 4 * u, ly + lh / 2 - 12 * u + std::sin(i * 2.3f) * 8 * u, 5 * u, 5 * u, {1, 1, 1, 0.9f}, 2.5f * u);
        float by = b.y + ph - 50 * u;
        textWrapped(font, note_, b.x + 12 * u, ly + lh + 6 * u, 7 * u, pw - 24 * u, {0.45f, 0.3f, 0.2f});
        by = b.y + ph - 24 * u;
        if (!racing_ && !raceDone_) {
            if (button(r, font, in, {W / 2 - 125 * u, by, 120 * u, 18 * u}, "Throw away my oars", kHideC, !iThrewOars_)) {
                iThrewOars_ = true; c.sfx("Sounds/Menu/Accept2.wav");
                note_ = "You hurl your oars into the river. Kael sees it: you CAN'T swerve now.";
            }
            if (button(r, font, in, {W / 2 + 5 * u, by, 120 * u, 18 * u}, "Start the race!", kGoldC)) startRace();
        } else if (racing_) {
            bool canSwerve = !iThrewOars_ && !mySwerved_;
            if (button(r, font, in, {W / 2 - 60 * u, by, 120 * u, 18 * u}, canSwerve ? "SWERVE!  (space)" : (mySwerved_ ? "swerved" : "no oars..."),
                       {0.6f, 0.85f, 0.95f}, canSwerve) || (canSwerve && in.interact)) {
                mySwerved_ = true; mySwerveAt_ = raceT_; c.sfx("Sounds/Menu/Move1.wav");
            }
        } else if (button(r, font, in, {W / 2 - 50 * u, by, 100 * u, 18 * u}, "Continue", kGoldC)) {
            raceOpen_ = false;
            nextRace();
        }
    }

private:
    enum class P { Arrive, Hunt, Race, Quiz };
    static constexpr float kRaceTime = 4.0f;
    P phase_ = P::Arrive;
    int hunt_ = 0, race_ = 0, myBoar_ = 0, flags_ = 0, bothBoar_ = 0, raceScore_ = 0, commitWins_ = 0;
    int lastMe_ = -1, lastJuno_ = -1;
    bool raceOpen_ = false, racing_ = false, raceDone_ = false, crashed_ = false;
    bool iThrewOars_ = false, kaelThrewOars_ = false, mySwerved_ = false, kaelSwerved_ = false;
    float raceT_ = 0, kaelSwerveAt_ = 99, mySwerveAt_ = 0;
    std::string note_;
    std::mt19937 rng_{9};

    void startHunt() {
        c.dlg.ask("Wren", "Boy", "Morning on the hill. Do I raise the flag first?",
                  {"Raise the flag (\"I'm going for the boar!\")", "Leave it down"}, [this](int f) {
                      bool flag = f == 0;
                      flags_ += flag;
                      if (flag) c.sfx("Sounds/Menu/Accept3.wav");
                      c.dlg.ask("Wren", "Boy", "What do I hunt today?", {"The Great Boar (needs both of us)", "Hares (safe, alone)"},
                                [this, flag](int me) { resolveHunt(me, flag); });
                  });
    }

    void resolveHunt(int me, bool flag) {
        // Juno starts cautious; she joins the boar if she trusts you'll come (flag raised, or you both went boar last time).
        int juno = 1;
        if (hunt_ > 0 && (flag || (lastMe_ == 0 && lastJuno_ == 0))) juno = 0;
        if (hunt_ == 0 && flag) juno = 0;
        auto g = sim::stagHunt();
        int mine = g.pay[me][juno][0], hers = g.pay[me][juno][1];
        myBoar_ += me == 0; bothBoar_ += me == 0 && juno == 0;
        c.board.known[me][juno] = true; c.board.lastMe = me; c.board.lastThem = juno; c.board.flash = 1.5f;
        lastMe_ = me; lastJuno_ = juno;
        c.log("\"event\":\"stag_hunt\",\"day\":" + std::to_string(hunt_ + 1) + ",\"flag\":" + (flag ? "true" : "false") +
              ",\"me\":\"" + (me == 0 ? "boar" : "hares") + "\",\"juno\":\"" + (juno == 0 ? "boar" : "hares") + "\"");
        std::string what = me == 0 && juno == 0 ? "Together you bring down the Great Boar! A feast for both farms."
                         : me == 0 ? "You face the boar alone... it escapes. Juno went after hares."
                         : juno == 0 ? "Juno faces the boar alone and comes home empty-handed. You caught hares."
                                     : "You both catch hares. Small, but safe.";
        auto next = [this](int) { if (++hunt_ < kHunts) startHunt(); else huntLesson(); };
        std::string line = what + "  You get " + std::to_string(mine) + ", Juno gets " + std::to_string(hers) + ".";
        if (me == 1 && juno == 0) { c.dlg.say("", "", line); c.dlg.say("Juno", "Cavegirl2", "I trusted you'd come! Next time I'm not sure I will...", next); }
        else c.dlg.say("", "", line, next);
    }

    void huntLesson() {
        c.dlg.say("Fennick", "Inspector", "Let me fill in the rest of the board.", [this](int) { for (auto& row : c.board.known) for (bool& k : row) k = true; });
        c.dlg.say("Fennick", "Inspector", "Look closely. If you BOTH hunt the boar, would either of you want to switch to hares alone? No: you'd drop from 4 to 2.",
                  [this](int) { c.board.compareColumn = 0; });
        c.dlg.say("Fennick", "Inspector", "And if you BOTH hunt hares, would either want to try the boar alone? No again: from 2 to 0.",
                  [this](int) { c.board.compareColumn = 1; });
        c.dlg.say("Fennick", "Inspector", "Two different resting points where nobody wants to change alone. Scholars call each one a Nash equilibrium.",
                  [this](int) { c.board.compareColumn = -1; });
        c.dlg.say("Juno", "Cavegirl2", "The boar is better for both of us. We just need to TRUST the other one will come. That flag helped.");
        c.dlg.say("Kael", "Hunter", "Hmph. Trust. Fine. But there's one more thing to settle: the bridge. Only one boat fits under it.");
        c.dlg.say("Kael", "Hunter", "We race at it from both ends. Whoever swerves is the chicken. If nobody swerves... we both crash.",
                  [this](int) {
                      c.board.visible = false;
                      phase_ = P::Race;
                      race_ = 0;
                      openRace();
                  });
    }

    void openRace() {
        racing_ = raceDone_ = crashed_ = mySwerved_ = kaelSwerved_ = iThrewOars_ = false;
        kaelThrewOars_ = race_ == 2;   // last race: Kael commits first
        raceT_ = 0; kaelSwerveAt_ = 99;
        note_ = race_ == 0 ? "Swerve and you lose face. Don't, and maybe Kael swerves... or you both crash."
              : race_ == 1 ? "Tip: before the race, you can throw your oars away. Then you CAN'T swerve, and Kael knows it."
                           : "Kael throws HIS oars into the river first! He can't swerve now. What will you do?";
        raceOpen_ = true;
    }

    void startRace() {
        racing_ = true;
        std::uniform_real_distribution<float> U(1.6f, 3.6f);
        if (kaelThrewOars_) kaelSwerveAt_ = 99;
        else if (iThrewOars_) kaelSwerveAt_ = 0.9f;            // you're committed: he backs down
        else kaelSwerveAt_ = race_ == 0 ? 3.3f : U(rng_);
        note_.clear();
    }

    void finishRace() {
        racing_ = false; raceDone_ = true;
        auto g = sim::chicken();
        int me = mySwerved_ ? 0 : 1, kael = kaelSwerved_ ? 0 : 1;
        int mine = g.pay[me][kael][0];
        raceScore_ += mine;
        crashed_ = me == 1 && kael == 1;
        if (iThrewOars_ && kael == 0) commitWins_++;
        c.sfx(crashed_ ? "Sounds/Menu/Cancel2.wav" : "Sounds/Bonus/Coin.wav");
        c.log("\"event\":\"chicken\",\"race\":" + std::to_string(race_ + 1) + ",\"oars\":" + (iThrewOars_ ? "true" : "false") +
              ",\"me\":\"" + (me ? "straight" : "swerve") + "\",\"kael\":\"" + (kael ? "straight" : "swerve") + "\"");
        note_ = crashed_ ? "CRASH! Neither of you swerved. Both boats smashed. (" + std::to_string(mine) + ")"
              : me == 0 && kael == 0 ? "You both swerved. Nobody wins, nobody's hurt. (" + std::to_string(mine) + ")"
              : me == 0 ? "You swerved; Kael went straight through. He grins. (" + std::to_string(mine) + ")"
                        : "Kael swerved! You sail under the bridge. (+" + std::to_string(mine) + ")";
    }

    void nextRace() {
        if (++race_ < kRaces) { openRace(); return; }
        phase_ = P::Quiz;
        c.dlg.say("Kael", "Hunter", "When you threw your oars away, I HAD to swerve. Crashing is the worst thing for both of us.");
        c.dlg.say("Fennick", "Inspector", "That's a commitment: by giving up your own choices, you change what the other person will do. Clever and dangerous.");
        c.dlg.say("Fennick", "Inspector", "And when BOTH commit... crash. So never try to out-stubborn someone who already threw away their oars.");
        quiz({{"Fennick", "Inspector", "You and a friend want to meet at a festival, but your phones are dead. You'd both rather meet than not. This is most like...",
               {"The boar hunt: we need to coordinate", "The harbor: cheating always pays"}, 0,
               "Yes: no conflict, just a need to coordinate. Any signal helps.", "No temptation to cheat here. You just need to coordinate, like the boar hunt."},
              {"Fennick", "Inspector", "Both of you hunting hares: is it a 'resting point' (Nash equilibrium)?",
               {"Yes: nobody gains by switching alone", "No: hares are always bad"}, 0,
               "Right. Safe, worse than the boar, but stable.", "It is: going boar alone gets you 0, so nobody switches alone."},
              {"Fennick", "Inspector", "Kael has ALREADY thrown away his oars. What's your smart move?",
               {"Go straight anyway", "Swerve"}, 1,
               "Yes. When the other is truly committed, crashing helps nobody.", "He can't swerve. Going straight means a crash."}},
             [this](int score) {
                 int stars = std::min(3, (score >= 2 ? 1 : 0) + (bothBoar_ >= 2 ? 1 : 0) + (commitWins_ >= 1 ? 1 : 0));
                 complete("Safe or Great?", "journal page restored. Scholars call these the Stag Hunt and the game of Chicken",
                          "Sometimes there are several stable outcomes (Nash equilibria), a safe one and a great one. Trust and signals help us reach the great one.\n\n"
                          "And sometimes the one who commits first (throwing away the oars) wins. But if both commit, everyone crashes.",
                          stars, {"coordination", "nash", "commitment"}, [this] {
                              c.dlg.say("Juno", "Cavegirl2", "Five lanterns lit... Wren, a ship was seen in Pirate Cove. Past Coral Beach, to the east.");
                              c.dlg.say("Kael", "Hunter", "They say the captain has Ysolde's compass.");
                          });
             });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct5(Ctx& c) { return std::make_unique<Act5>(c); }

}  // namespace tw
