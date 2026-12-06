// Act 1: The Harbor Lantern (Prisoner's Dilemma, dominant strategy)
#include "acts/act.hpp"

namespace tw {
namespace {
constexpr int kNights = 4;
const char* kPartner[kNights] = {"bram", "silas", "bram", "silas"};
const int kTheirMove[kNights] = {0, 1, 0, 1};

class Act1 : public Act {
public:
    using Act::Act;
    int id() const override { return 1; }
    Zone zone() const override { return Zone::Village; }
    std::string objective() const override {
        if (phase_ == P::Roam) return metPip_ ? "Go down to the pier and talk to Bram" : "Talk to Pip in the square";
        if (phase_ == P::Net) return "Fish with Bram and Silas: night " + std::to_string(std::min(night_ + 1, kNights)) + " of 4";
        if (phase_ == P::Lesson) return "Listen to what the board says";
        return "Answer Fennick's puzzles";
    }
    std::string stats() const override {
        if (phase_ == P::Roam) return "";
        return "Your fish: " + std::to_string(myFish_) + "    Harbor total: " + std::to_string(harbor_);
    }
    bool focus(float& fx, float& fy) const override {
        if (phase_ == P::Roam || c.world.zone != Zone::Village) return false;
        fx = (c.world.pierCol + 1.5f) * kTile; fy = c.world.pierEndRow * kTile;
        return true;
    }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Village) return false;
        if (who == "pip" && phase_ == P::Roam) {
            c.dlg.say("Pip", "Child", "Wren! You're the keeper now? Grandma Ysolde told me you'd come!");
            c.dlg.say("Pip", "Child", "The harbor lantern went dark. Bram and Silas fight over the fishing net every single night.");
            c.dlg.say("Pip", "Child", "They share one big net, but each keeps a tarp on their boat to hide fish under... and nobody trusts anybody.",
                      [this](int) { metPip_ = true; });
            return true;
        }
        if ((who == "bram" || who == "silas") && phase_ == P::Roam) {
            phase_ = P::Net;
            c.board = TallyBoard{};
            c.board.visible = true;
            c.log("\"event\":\"net_start\"");
            c.dlg.say("Bram", "Villager2", "So you're Ysolde's grandkid. Fine. Help us with the net, then.");
            c.dlg.say("Bram", "Villager2", "Each night you fish with one of us. At dawn, each of you either puts ALL your fish in the shared basket...");
            c.dlg.say("Silas", "Noble", "...or slips a few under your tarp. Nobody sees until the basket is opened. Ha!");
            c.dlg.say("Bram", "Villager2", "Then the basket gets split. That board keeps score. It starts blank; you'll fill it in as you go.",
                      [this](int) { night(); });
            return true;
        }
        return false;
    }

private:
    enum class P { Roam, Net, Lesson, Quiz };
    P phase_ = P::Roam;
    bool metPip_ = false;
    int night_ = 0, myFish_ = 0, harbor_ = 0;

    void night() {
        bool bram = std::string(kPartner[night_]) == "bram";
        std::string intro = bram ? (night_ == 0 ? "Tonight you're with me. I always put everything in. That's how it should be."
                                                : "Me again. Same as always from me: everything goes in the basket.")
                                 : (night_ == 1 ? "My turn, little keeper. What will you do with your fish, hmm?"
                                                : "Last night together. Let's see if you've learned anything.");
        c.dlg.say(bram ? "Bram" : "Silas", bram ? "Villager2" : "Noble", intro);
        c.dlg.ask("Wren", "Boy", "Dawn. The basket is waiting. What do I do with my catch?",
                  {"Put all my fish in the basket", "Hide some under my tarp"}, [this](int m) { resolve(m); });
    }

    void resolve(int me) {
        int them = kTheirMove[night_];
        bool bram = std::string(kPartner[night_]) == "bram";
        int mine = c.board.you[me][them], theirs = c.board.them[me][them];
        myFish_ += mine; harbor_ += mine + theirs;
        c.world.netFull = true;
        bool fresh = !c.board.known[me][them];
        c.board.known[me][them] = true;
        c.board.lastMe = me; c.board.lastThem = them; c.board.flash = 1.5f;
        c.sfx("Sounds/Bonus/Coin2.wav");
        c.log("\"event\":\"net_choice\",\"night\":" + std::to_string(night_ + 1) + ",\"partner\":\"" + kPartner[night_] +
              "\",\"me\":\"" + (me ? "hide" : "share") + "\"");
        std::string name = bram ? "Bram" : "Silas", face = bram ? "Villager2" : "Noble";
        c.dlg.say("", "", std::string("The basket opens. ") + (me ? "You hid fish. " : "You shared everything. ") + name +
                              (them ? " hid fish too!" : " shared everything.") + " You get " + std::to_string(mine) + ", " + name +
                              " gets " + std::to_string(theirs) + "." + (fresh ? "  (A new square on the board fills in!)" : ""));
        std::string react = bram ? (me ? "...Hm. Two fish short. I saw the tarp move, kid." : "Fair and square. Three each. That's how a harbor stays fed.")
                                 : (me ? "Hah! Nobody's fool, are you? One fish each, then." : "Oh dear. Five for me, nothing for you. Thank you, keeper!");
        c.dlg.say(name, face, react, [this](int) { if (++night_ < kNights) night(); else lesson(); });
    }

    void lesson() {
        phase_ = P::Lesson;
        if (!c.board.complete())
            c.dlg.say("Fennick", "Inspector", "Pardon me! I've watched every boat in the harbor all week. Let me fill in the squares you never tried.",
                      [this](int) { for (auto& row : c.board.known) for (bool& k : row) k = true; });
        c.dlg.say("Silas", "Noble", "Now, keeper. Let me tell you a secret. Look at the board.", [this](int) { c.board.compareColumn = 0; });
        c.dlg.say("Silas", "Noble", "Say your partner SHARES. If you share too, you get 3. If you hide, you get 5. Hiding wins.", [this](int) { c.board.compareColumn = 1; });
        c.dlg.say("Silas", "Noble", "Say your partner HIDES. Share and you get 0. Hide and you get 1. Hiding wins AGAIN.", [this](int) { c.board.compareColumn = -1; });
        c.dlg.say("Silas", "Noble", "Whatever the other one does, hiding is better for YOU. Every time. That's just clever.");
        c.dlg.say("Bram", "Villager2", "Clever. And when every boat's that clever, every basket ends up with 1 fish each instead of 3.");
        c.dlg.say("Bram", "Villager2", "That's why Tidewell went hungry. That's why the lantern went out.");
        c.dlg.ask("Wren", "Boy", "So what's the way out?",
                  {"Everyone should just hide. It's the smart move", "We need a way to trust each other over time", "Throw Silas off the pier"},
                  [this](int ch) {
                      c.log("\"event\":\"reflection\",\"act\":1,\"choice\":" + std::to_string(ch));
                      if (ch == 0) c.dlg.say("Bram", "Villager2", "Then we all eat 1 fish a night, forever. Smart for each of us, dumb for all of us.");
                      if (ch == 1) c.dlg.say("Bram", "Villager2", "Over time... Aye. One night is easy to cheat. A whole season is a different game.");
                      if (ch == 2) c.dlg.say("Silas", "Noble", "Charming. You'd only need ANOTHER clever person to take my place, you know.");
                      c.dlg.say("Fennick", "Inspector", "Before the lantern decides anything, a little puzzle for the new keeper. Humor me!", [this](int) { ask(); });
                  });
    }

    void ask() {
        phase_ = P::Quiz;
        quiz({{"Fennick", "Inspector", "A sailor passing through fishes with Silas ONCE and will never come back. What does Silas do with his fish?",
               {"Puts them all in the basket", "Hides some under his tarp"}, 1,
               "Exactly. No tomorrow, no reason to be nice.", "Look at the board again: hiding pays more whatever the sailor does."},
              {"Fennick", "Inspector", "If EVERY boat in the harbor plays it 'clever', how many fish does each boat get per night?",
               {"5 fish", "3 fish", "1 fish"}, 2, "One. Clever and hungry.", "Not quite. If everyone hides, the board says 1 each."},
              {"Fennick", "Inspector", "Two students share a school project. Slacking is easier whatever the other does, but if both slack, the project fails. Seen this before?",
               {"Yes, it's the harbor net all over again", "No, that's completely different"}, 0,
               "Ha! Same game, different clothes.", "Look closer: each is tempted, and both lose if both give in. Same game, different clothes."}},
             [this](int score) {
                 c.board.visible = false;
                 complete("The Trap of the Clever", "journal page restored. Scholars call this the Prisoner's Dilemma",
                          "Hiding was better for me no matter what my partner did. Scholars call that a dominant strategy.\n\n"
                          "But when everybody follows it, everybody ends up worse off: 1 fish each instead of 3.\n\n"
                          "What is smart for one can be foolish for all.",
                          score, {"dilemma", "dominant"}, [this] {
                              c.dlg.say("Bram", "Villager2", "Look at that... the lantern's burning again.");
                              c.dlg.say("Bram", "Villager2", "One night is easy to cheat. But we see each other EVERY day at the market, up the north road. Maybe that changes things.");
                              c.dlg.say("Pip", "Child", "The market's opening again! Follow the road north, Wren!");
                          });
             });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct1(Ctx& c) { return std::make_unique<Act1>(c); }

}  // namespace tw
