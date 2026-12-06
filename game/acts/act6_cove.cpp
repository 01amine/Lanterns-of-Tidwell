// Finale: Captain Rook (ultimatum game, backward induction, mixed strategies)
#include "acts/act.hpp"
#include "sim/games.hpp"

namespace tw {
namespace {
constexpr int kGuessRounds = 15, kCentTurns = 6, kCentStart = 4, kCentGrowth = 4;

class Act6 : public Act {
public:
    using Act::Act;
    int id() const override { return 6; }
    Zone zone() const override { return Zone::Cove; }
    std::string objective() const override {
        if (c.world.zone != Zone::Cove) return "Find Pirate Cove, east of Coral Beach";
        switch (phase_) {
            case P::Arrive: return "Confront Captain Rook";
            case P::Split: return "Split the treasure with Rook";
            case P::Chest: return "Open the centipede chest";
            case P::Coves: return "Hide the compass where Rook won't look";
            default: return "Answer Fennick's last puzzles";
        }
    }
    bool modal() const override { return open_; }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Cove || phase_ != P::Arrive) return false;
        if (who == "rook" || who == "bones" || who == "fennick") {
            phase_ = P::Split;
            c.log("\"event\":\"cove_start\"");
            c.dlg.say("Captain Rook", "OldMan2", "Arr! The little lantern-keeper. Aye, I have Ysolde's compass. Won it fair and square... mostly.");
            c.dlg.say("Captain Rook", "OldMan2", "Pirates settle things with games. First: I've got 10 gold coins. I propose a split. Accept it and we both keep our shares.");
            c.dlg.say("Captain Rook", "OldMan2", "Refuse it, and I toss ALL the coins in the sea. Nobody gets anything.", [this](int) { offer(0); });
            return true;
        }
        return false;
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float t) override {
        if (!open_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.05f, 0.03f, 0.02f, 0.5f});
        float pw = std::min(W * 0.94f, 300 * u), ph = std::min(H * 0.9f, 180 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "Hide the compass: round " + std::to_string(std::min(round_ + 1, kGuessRounds)) + " of " + std::to_string(kGuessRounds),
                     W / 2, b.y + 6 * u, 10 * u, kInkC);
        textCentered(font, "Rook has found it " + std::to_string(found_) + " times.  Keep it under 7 to win!", W / 2, b.y + 20 * u, 7 * u,
                     found_ >= 6 ? kHideC : Color{0.45f, 0.32f, 0.22f});
        float cw = (pw - 40 * u) / 3;
        const char* names[3] = {"Left cave", "Middle cave", "Right cave"};
        for (int i = 0; i < 3; ++i) {
            Box cave{b.x + 10 * u + i * (cw + 10 * u), b.y + 36 * u, cw, 70 * u};
            r.sprite(c.assets.house, {48, 128, 47, 32}, cave.x + cw * 0.1f, cave.y, cw * 0.8f, cw * 0.8f * 32 / 47);
            bool lastHide = !history_.empty() && history_.back() == i, lastLook = !looks_.empty() && looks_.back() == i;
            if (lastLook) r.rect(cave.x + cw / 2 - 5 * u, cave.y - 4 * u, 10 * u, 10 * u, kHideC, 5 * u, 3 * u);
            if (lastHide) r.rect(cave.x + cw / 2 - 3 * u, cave.y + cw * 0.5f, 6 * u, 6 * u, kGoldC, 3 * u, 3 * u * (1 + std::sin(t * 6)));
            if (round_ < kGuessRounds && button(r, font, in, {cave.x, cave.y + 52 * u, cw, 16 * u}, names[i], {0.9f, 0.78f, 0.55f})) hide(i);
        }
        // the trail of your past choices: patterns are visible to Rook... and to you
        float hx = b.x + 12 * u, hy = b.y + ph - 50 * u;
        font.draw("your hiding spots:", hx, hy, 6 * u, {0.5f, 0.38f, 0.26f});
        for (size_t k = 0; k < history_.size(); ++k) {
            bool caught = looks_[k] == history_[k];
            r.rect(hx + 70 * u + k * 9 * u, hy + 1 * u, 7 * u, 7 * u, caught ? kHideC : kShareC, 2 * u);
            font.draw(std::to_string(history_[k] + 1), hx + 72 * u + k * 9 * u, hy + 1 * u, 5.5f * u, {1, 1, 1});
        }
        if (!note_.empty()) textCentered(font, note_, W / 2, b.y + ph - 38 * u, 7 * u, kInkC);
        if (round_ >= kGuessRounds && button(r, font, in, {W / 2 - 50 * u, b.y + ph - 24 * u, 100 * u, 18 * u}, "Continue", kGoldC)) {
            open_ = false;
            endCoves();
        }
    }

private:
    enum class P { Arrive, Split, Chest, Coves, Quiz };
    P phase_ = P::Arrive;
    bool open_ = false;
    int accepted9_ = 0, fairOffer_ = 0, centTurn_ = 0, centGain_ = 0, round_ = 0, found_ = 0, attempts_ = 0;
    bool tookEarly_ = false;
    std::vector<int> history_, looks_;
    std::string note_;
    sim::PatternPredictor predictor_{3};
    std::mt19937 rng_{13};

    void offer(int i) {
        const int mine[3] = {5, 3, 1};
        c.dlg.ask("Captain Rook", "OldMan2", "Offer " + std::to_string(i + 1) + ": " + std::to_string(10 - mine[i]) + " coins for me, " +
                                                 std::to_string(mine[i]) + " for you. Well?",
                  {"Accept", "Refuse (all the coins go in the sea)"}, [this, i, mine](int ch) {
                      c.log("\"event\":\"ultimatum_respond\",\"offer\":" + std::to_string(mine[i]) + ",\"accept\":" + (ch == 0 ? "true" : "false"));
                      if (i == 2 && ch == 0) accepted9_ = 1;
                      if (ch == 0) c.dlg.say("Captain Rook", "OldMan2", mine[i] >= 5 ? "A fair split. Boring, but fair." : "Ha! A coin is better than no coin, eh?");
                      else c.dlg.say("Captain Rook", "OldMan2", "SPLASH. You'd rather I get nothing than get more than you? ...Interesting.");
                      if (i < 2) { offer(i + 1); return; }
                      c.dlg.say("Fennick", "Inspector", "A purely 'rational' pirate accepts ANY coin, since 1 is more than 0. But real people punish unfair offers.");
                      c.dlg.say("Captain Rook", "OldMan2", "Now YOU propose a split, to my first mate Bones. 10 coins. How many do you give him?");
                      c.dlg.ask("Wren", "Boy", "How many coins do I offer Bones?", {"1 coin (I keep 9)", "3 coins (I keep 7)", "5 coins (half each)"},
                                [this](int o) {
                                    const int give[3] = {1, 3, 5};
                                    bool bonesAccepts = give[o] >= 3;
                                    fairOffer_ = o >= 1;
                                    c.log("\"event\":\"ultimatum_propose\",\"give\":" + std::to_string(give[o]) + ",\"accepted\":" + (bonesAccepts ? "true" : "false"));
                                    c.dlg.say("Bones", "Skeleton", bonesAccepts ? "Rattle rattle. Fair enough. I accept." : "ONE coin? Into the sea with all of it! Rattle!");
                                    c.dlg.say("Fennick", "Inspector", "So a smart proposer offers enough to avoid an insult. Fairness is part of the game.",
                                              [this](int) { chestIntro(); });
                                });
                  });
    }

    void chestIntro() {
        phase_ = P::Chest;
        c.dlg.say("Captain Rook", "OldMan2", "Next, the centipede chest! It holds " + std::to_string(kCentStart) + " gold. We take turns. On your turn, TAKE: you grab most of it and the game ends.");
        c.dlg.say("Captain Rook", "OldMan2", "Or PASS: the chest grows by " + std::to_string(kCentGrowth) + " and it's my turn. After " + std::to_string(kCentTurns) +
                                                 " turns we split what's left evenly. You go first.",
                  [this](int) { centTurn_ = 0; centStep(); });
    }

    void centStep() {
        auto [take, other] = sim::centipedeSplit(centTurn_, kCentStart, kCentGrowth);
        int pot = take + other;
        if (centTurn_ >= kCentTurns) {
            centGain_ = pot / 2;
            c.dlg.say("", "", "Nobody took. The chest is split evenly: " + std::to_string(pot / 2) + " each.", [this](int) { chestLesson(); });
            return;
        }
        bool myTurn = centTurn_ % 2 == 0;
        if (myTurn) {
            c.dlg.ask("Captain Rook", "OldMan2", "The chest holds " + std::to_string(pot) + " gold. TAKE gets you " + std::to_string(take) + " (I get " +
                                                     std::to_string(other) + "). Or PASS?",
                      {"Take it now", "Pass (the chest grows)"}, [this, take, other](int ch) {
                          c.log("\"event\":\"centipede\",\"turn\":" + std::to_string(centTurn_) + ",\"take\":" + (ch == 0 ? "true" : "false"));
                          if (ch == 0) {
                              tookEarly_ = centTurn_ == 0; centGain_ = take;
                              c.dlg.say("", "", "You take " + std::to_string(take) + ". Rook gets " + std::to_string(other) + ".", [this](int) { chestLesson(); });
                          } else { centTurn_++; centStep(); }
                      });
        } else {
            bool rookTakes = centTurn_ >= 3;   // Rook trusts a little, then grabs
            if (rookTakes) {
                centGain_ = other;
                c.dlg.say("Captain Rook", "OldMan2", "My turn... I TAKE! " + std::to_string(take) + " for me, " + std::to_string(other) + " for you. Arr!",
                          [this](int) { chestLesson(); });
            } else c.dlg.say("Captain Rook", "OldMan2", "I... pass. Let it grow.", [this](int) { centTurn_++; centStep(); });
        }
    }

    void chestLesson() {
        c.dlg.say("Fennick", "Inspector", "Here's the trick: think from the END. On the last turn, whoever moves will surely take. Knowing that, the one before should take first...");
        c.dlg.say("Fennick", "Inspector", "...and so on, all the way back to turn one. Thinking backwards from the end is called backward induction.");
        c.dlg.say("Fennick", "Inspector", "Funny thing: real people often pass a few times anyway, and end up richer. Trust is strange like that.");
        c.dlg.say("Captain Rook", "OldMan2", "Last game, for the compass itself. Each round you hide it in one of my three caves, and I search one.");
        c.dlg.say("Captain Rook", "OldMan2", "If I find it fewer than 7 times in 15, it's yours. But I'm VERY good at reading people. Arr.",
                  [this](int) { phase_ = P::Coves; startCoves(); });
    }

    void startCoves() {
        round_ = 0; found_ = 0; history_.clear(); looks_.clear(); note_.clear();
        predictor_ = sim::PatternPredictor(3);
        attempts_++;
        open_ = true;
    }

    void hide(int cave) {
        int look = predictor_.predict(rng_);
        predictor_.observe(cave);
        history_.push_back(cave); looks_.push_back(look);
        bool caught = look == cave;
        found_ += caught;
        round_++;
        c.sfx(caught ? "Sounds/Menu/Cancel.wav" : "Sounds/Menu/Accept.wav");
        note_ = caught ? "Rook searched the same cave. FOUND!" : "Rook searched the wrong cave.";
        if (round_ == 6 && found_ >= 3) note_ = "Rook: \"You're predictable, keeper! I see your pattern.\"";
        c.log("\"event\":\"cove_hide\",\"round\":" + std::to_string(round_) + ",\"cave\":" + std::to_string(cave) + ",\"caught\":" + (caught ? "true" : "false"));
    }

    void endCoves() {
        if (found_ >= 7) {
            c.dlg.say("Captain Rook", "OldMan2", "Found it " + std::to_string(found_) + " times! You hide like clockwork, keeper.");
            c.dlg.say("Fennick", "Inspector", "He's spotting your habits. Don't THINK about where to hide. Be like a dice roll: no pattern at all.");
            c.dlg.say("Captain Rook", "OldMan2", "Try again, if you dare!", [this](int) { startCoves(); });
            return;
        }
        c.dlg.say("Captain Rook", "OldMan2", "Only " + std::to_string(found_) + " times?! You're as unpredictable as the sea. The compass is yours.");
        c.dlg.say("Fennick", "Inspector", "When someone is trying to read you, the best plan is to be truly random. Scholars call that a mixed strategy.");
        phase_ = P::Quiz;
        quiz({{"Fennick", "Inspector", "A football striker always shoots to the left corner. What will a good goalkeeper do?",
               {"Dive left every time", "Guess randomly"}, 0,
               "Exactly, which is why great strikers mix it up.", "If the striker is predictable, the keeper just dives left. Be unpredictable!"},
              {"Fennick", "Inspector", "In the centipede chest, what does the player on the very LAST turn do?",
               {"Take", "Pass"}, 0, "Take, of course. Then reason backwards from there.", "Passing on the last turn gains nothing. They take."},
              {"Fennick", "Inspector", "Someone offers you 1 coin out of 100, take it or nobody gets anything. A strictly 'rational' robot would...",
               {"Accept: 1 is more than 0", "Refuse: it's insulting"}, 0,
               "Right, though many humans refuse unfair offers. That's useful to know!", "A robot would accept: 1 beats 0. Humans often refuse, though."}},
             [this](int score) {
                 int stars = std::min(3, (score >= 2 ? 1 : 0) + (attempts_ == 1 ? 1 : 0) + fairOffer_);
                 complete("Be Unpredictable", "journal page restored. Ultimatum, backward induction and mixed strategies",
                          "Fairness matters: people would rather get nothing than accept an insult.\n\n"
                          "To plan a long game, think backwards from the end.\n\n"
                          "And when someone is trying to read you, the smartest move is a truly random one.",
                          stars, {"ultimatum", "backward", "mixed"}, [this] { ending(); });
             });
    }

    void ending() {
        Page letter{"My dear Wren,", "the last page of Grandma Ysolde's journal",
                    "I never got lost at sea. I left on Rook's ship on purpose, to see whether Tidewell could keep its own light without me.\n\n"
                    "Six lanterns, six lessons: tomorrow matters, forgive a little, care for what you share, trust enough to hunt the boar, "
                    "think ahead, and never be too predictable.\n\nYou are the keeper now. I'm coming home.",
                    "", -1, false};
        c.pages.show(letter, [this] {
            c.world.addActor("ysolde", "Grandma Ysolde", "OldWoman", 16, 13, Dir::Right);
            c.dlg.say("Grandma Ysolde", "OldWoman", "Look at you, keeper. Every lantern in Tidewell burning bright.");
            c.dlg.say("Grandma Ysolde", "OldWoman", "Fennick has a little toy for you back in the village square. He calls it 'Tidewell Evolves'. Go and play with the rules of the world.");
            c.prog.flags.insert("ysolde_home");
            c.save();
        });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct6(Ctx& c) { return std::make_unique<Act6>(c); }

}  // namespace tw
