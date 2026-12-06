#include "story.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace tw {

namespace {
constexpr int kNights = 4;
// Who you fish with each night, and what they do (Bram is honest, Silas always hides).
const char* kPartner[kNights] = {"bram", "silas", "bram", "silas"};
const int kTheirMove[kNights] = {0, 1, 0, 1};   // 0 = share, 1 = hide
}  // namespace

Story::Story(World& w, Dialogue& d, PageView& p, TallyBoard& b, const std::string& path)
    : world_(w), dlg_(d), pages_(p), board_(b), telemetry_(path, std::ios::app) {}

void Story::log(const std::string& json) {
    if (telemetry_) telemetry_ << "{\"t\":" << SDL_GetTicks() << "," << json << "}\n" << std::flush;
}

std::string Story::stats() const {
    if (phase_ == Phase::Intro || (phase_ == Phase::Roam && night_ == 0)) return "";
    return "Your fish: " + std::to_string(myFish_) + "    Harbor total: " + std::to_string(villageFish_);
}

void Story::start() {
    log("\"event\":\"act_start\",\"act\":1");
    Page p1{"Wren,", "a page from Grandma Ysolde's journal",
            "If you are reading this, I have gone out to sea, and the harbor lantern has gone dark with me.\n\n"
            "Tidewell's lanterns don't burn on oil, little one. They burn on trust. When people stop trusting each "
            "other, the lights go out one by one.",
            "", -1, false};
    Page p2{"Five lanterns", "",
            "The Harbor. The Market. The Fog Cliffs. The Reef. The Hill.\n\n"
            "Each one went dark because of a quarrel, and every quarrel is a kind of game. Learn how the game works, "
            "and you will know how to light it again.\n\nStart at the harbor. Bram and Silas will show you why.",
            "", -1, false};
    pages_.show(p1);
    pages_.show(p2, [this] {
        phase_ = Phase::Roam;
        objective_ = "Talk to Pip in the square";
    });
}

void Story::debugJump(const std::string& scene) {
    phase_ = Phase::Roam;
    objective_ = "Talk to Pip in the square";
    if (scene == "net") {
        Actor& me = world_.actors[0];
        me.x = (world_.pierCol + 1) * kTile + 8; me.y = (world_.pierEndRow - 2) * kTile + 12;
        talkTo("bram");
    }
}

void Story::talkTo(const std::string& id) {
    if (dlg_.active() || pages_.active()) return;
    if (Actor* a = world_.find(id)) {   // face each other
        Actor& me = world_.actors[0];
        float dx = me.x - a->x, dy = me.y - a->y;
        a->dir = std::abs(dx) > std::abs(dy) ? (dx > 0 ? Dir::Right : Dir::Left) : (dy > 0 ? Dir::Down : Dir::Up);
        me.dir = std::abs(dx) > std::abs(dy) ? (dx > 0 ? Dir::Left : Dir::Right) : (dy > 0 ? Dir::Up : Dir::Down);
    }
    bool after = phase_ == Phase::Done;
    if (id == "pip") {
        if (after) { dlg_.say("Pip", "Child", "The lantern's glowing again! You did it, Wren!"); return; }
        dlg_.say("Pip", "Child", "Wren! You're the keeper now? Grandma Ysolde told me you'd come!");
        dlg_.say("Pip", "Child", "The harbor lantern went dark. Bram and Silas fight over the fishing net every single night.");
        dlg_.say("Pip", "Child", "They share one big net, but each keeps a tarp on their boat to hide fish under... and nobody trusts anybody.",
                 [this](int) { metPip_ = true; objective_ = "Go down to the pier and talk to Bram"; });
    } else if (id == "marta") {
        dlg_.say("Marta", "Woman", after ? "The harbor's calmer. Good. Now come to the market sometime... if you're honest."
                                         : "I bake for anyone who treats me fairly. Cheat me once, and you'll never taste my bread again. Ever.");
    } else if (id == "fennick") {
        dlg_.say("Fennick", "Inspector", after ? "Fascinating work at the harbor. I took notes. Many notes."
                                               : "I like to test people before I trust them. Poke them a little, see what they do. You learn so much!");
    } else if (id == "odo") {
        dlg_.say("Old Odo", "Master", after ? "One light is back. Four to go. Patience, keeper."
                                            : "When the fog rolls in, people mishear each other. A wise keeper forgives a mistake. Once. Maybe twice.");
    } else if (id == "bram" || id == "silas") {
        if (phase_ == Phase::Roam && night_ == 0) {
            phase_ = Phase::Net;
            board_.visible = true;
            objective_ = "Fish with Bram and Silas: night 1 of 4";
            log("\"event\":\"net_start\"");
            dlg_.say("Bram", "Villager2", "So you're Ysolde's grandkid. Fine. Help us with the net, then.");
            dlg_.say("Bram", "Villager2", "Here's how it works. Each night you fish with one of us. At dawn, each of you either puts ALL your fish in the shared basket...");
            dlg_.say("Silas", "Noble", "...or slips a few under your tarp. Nobody sees until the basket is opened. Ha!");
            dlg_.say("Bram", "Villager2", "Then the basket gets split. That board up there keeps score. It starts blank; you'll fill it in as you go.",
                     [this](int) { startNight(); });
        } else if (after) {
            if (id == "bram") dlg_.say("Bram", "Villager2", "Clever beats honest for one night. Over a whole season, though... we'll see. Meet me at the market.");
            else dlg_.say("Silas", "Noble", "Don't look at me like that. I simply play the game as it is, keeper.");
        }
    }
}

void Story::startNight() {
    const char* who = kPartner[night_];
    bool bram = std::string(who) == "bram";
    objective_ = "Fish with Bram and Silas: night " + std::to_string(night_ + 1) + " of " + std::to_string(kNights);
    std::string intro = bram ? (night_ == 0 ? "Tonight you're with me. I always put everything in. That's how it should be."
                                            : "Me again. Same as always from me: everything goes in the basket.")
                             : (night_ == 1 ? "My turn, little keeper. What will you do with your fish, hmm?"
                                            : "Last night together. Let's see if you've learned anything.");
    dlg_.say(bram ? "Bram" : "Silas", bram ? "Villager2" : "Noble", intro);
    dlg_.ask("Wren", "Boy", "Dawn. The basket is waiting. What do I do with my catch?",
             {"Put all my fish in the basket", "Hide some under my tarp"},
             [this](int c) { resolveNight(c); });
}

void Story::resolveNight(int me) {
    int them = kTheirMove[night_];
    const char* who = kPartner[night_];
    bool bram = std::string(who) == "bram";
    int mine = board_.you[me][them], theirs = board_.them[me][them];
    myFish_ += mine;
    villageFish_ += mine + theirs;
    world_.netFull = true;
    bool newCell = !board_.known[me][them];
    board_.known[me][them] = true;
    board_.lastMe = me; board_.lastThem = them; board_.flash = 1.5f;
    log("\"event\":\"net_choice\",\"night\":" + std::to_string(night_ + 1) + ",\"partner\":\"" + who +
        "\",\"me\":\"" + (me ? "hide" : "share") + "\",\"them\":\"" + (them ? "hide" : "share") + "\"");

    std::string name = bram ? "Bram" : "Silas", face = bram ? "Villager2" : "Noble";
    std::string result = std::string("The basket opens. ") + (me ? "You hid fish. " : "You shared everything. ") +
                         name + (them ? " hid fish too!" : " shared everything.") +
                         " You get " + std::to_string(mine) + ", " + name + " gets " + std::to_string(theirs) + ".";
    dlg_.say("", "", result + (newCell ? "  (A new square on the board fills in!)" : ""));
    std::string react;
    if (bram) react = me ? "...Hm. Two fish short. I saw the tarp move, kid." : "Fair and square. Three each. That's how a harbor stays fed.";
    else react = me ? "Hah! Nobody's fool, are you? One fish each, then." : "Oh dear. Five for me, nothing for you. Thank you, keeper!";
    dlg_.say(name, face, react, [this](int) {
        ++night_;
        if (night_ < kNights) startNight();
        else lesson();
    });
}

void Story::lesson() {
    phase_ = Phase::Lesson;
    objective_ = "Listen to what the board says";
    if (!board_.complete()) {
        dlg_.say("Fennick", "Inspector", "Pardon me! I've been watching every boat in the harbor all week. Let me fill in the squares you never tried.",
                 [this](int) { for (auto& row : board_.known) for (bool& k : row) k = true; });
    }
    dlg_.say("Silas", "Noble", "Now, keeper. Let me tell you a secret. Look at the board.",
             [this](int) { board_.compareColumn = 0; });
    dlg_.say("Silas", "Noble", "Say your partner SHARES. If you share too, you get 3. If you hide, you get 5. Hiding wins.",
             [this](int) { board_.compareColumn = 1; });
    dlg_.say("Silas", "Noble", "Say your partner HIDES. Share and you get 0. Hide and you get 1. Hiding wins AGAIN.",
             [this](int) { board_.compareColumn = -1; });
    dlg_.say("Silas", "Noble", "Whatever the other one does, hiding is better for YOU. Every time. That's just clever.");
    dlg_.say("Bram", "Villager2", "Clever. And when every boat's that clever, every basket ends up with 1 fish each instead of 3.");
    dlg_.say("Bram", "Villager2", "That's why Tidewell went hungry. That's why the lantern went out.");
    dlg_.ask("Wren", "Boy", "So what's the way out?",
             {"Everyone should just hide. It's the smart move", "We need a way to trust each other over time",
              "Throw Silas off the pier"},
             [this](int c) {
                 log("\"event\":\"reflection\",\"choice\":" + std::to_string(c));
                 if (c == 0) dlg_.say("Bram", "Villager2", "Then we all eat 1 fish a night, forever. Smart for each of us, dumb for all of us.");
                 if (c == 1) dlg_.say("Bram", "Villager2", "Over time... Aye. One night is easy to cheat. A whole season is a different game.");
                 if (c == 2) dlg_.say("Silas", "Noble", "Charming. You'd only need ANOTHER clever person to take my place, you know.");
                 dlg_.say("Fennick", "Inspector", "Before the lantern decides anything, a little puzzle for the new keeper. Humor me!",
                          [this](int) { quiz(); });
             });
}

void Story::quiz() {
    phase_ = Phase::Quiz;
    objective_ = "Answer Fennick's puzzles";
    auto answer = [this](int q, int pick, int right) {
        bool ok = pick == right;
        correct_ += ok;
        log("\"event\":\"quiz\",\"q\":" + std::to_string(q) + ",\"pick\":" + std::to_string(pick) +
            ",\"correct\":" + (ok ? "true" : "false"));
        return ok;
    };
    dlg_.ask("Fennick", "Inspector", "A sailor passing through fishes with Silas ONCE and will never come back. What does Silas do with his fish?",
             {"Puts them all in the basket", "Hides some under his tarp"},
             [this, answer](int c) {
                 dlg_.say("Fennick", "Inspector", answer(1, c, 1) ? "Exactly. No tomorrow, no reason to be nice." : "Hmm, are you sure? Look at the board again... hiding pays more whatever the sailor does.");
                 dlg_.ask("Fennick", "Inspector", "If EVERY boat in the harbor plays it 'clever', how many fish does each boat get per night?",
                          {"5 fish", "3 fish", "1 fish"},
                          [this, answer](int c2) {
                              dlg_.say("Fennick", "Inspector", answer(2, c2, 2) ? "One. Clever and hungry." : "Not quite. If everyone hides, the board says 1 each.");
                              dlg_.ask("Fennick", "Inspector",
                                       "Last one. Two students share a school project. Each can work hard or slack off. Slacking is easier whatever the "
                                       "other does, but if both slack, the project fails. Have you seen this before?",
                                       {"Yes, it's the harbor net all over again", "No, that's completely different"},
                                       [this, answer](int c3) {
                                           dlg_.say("Fennick", "Inspector", answer(3, c3, 0) ? "Ha! You see it now. Same game, different clothes."
                                                                                              : "Look closer: each one is tempted, and both lose if both give in. Same game, different clothes.",
                                                    [this](int) { finish(); });
                                       });
                          });
             });
}

void Story::finish() {
    phase_ = Phase::Done;
    board_.visible = false;
    log("\"event\":\"act_end\",\"act\":1,\"score\":" + std::to_string(correct_) + ",\"fish\":" + std::to_string(myFish_));
    Page card{"The Trap of the Clever", "journal page restored. Scholars call this the Prisoner's Dilemma",
              "Hiding was better for me no matter what my partner did. Scholars call that a dominant strategy.\n\n"
              "But when everybody follows it, everybody ends up worse off: 1 fish each instead of 3.\n\n"
              "What is smart for one can be foolish for all.",
              "", correct_, true};
    pages_.show(card, [this] {
        lightTarget_ = 1.0f;
        objective_ = "Harbor lantern relit! Next: the Market Lantern";
        dlg_.say("Bram", "Villager2", "Look at that... the lantern's burning again.");
        dlg_.say("Bram", "Villager2", "One night is easy to cheat. But we see each other EVERY day at the market. Maybe that changes things. Come find me there.");
    });
}

void Story::update(float dt) {
    if (board_.flash > 0) board_.flash = std::max(0.0f, board_.flash - dt);
    float& l = world_.lanternLight;
    l += (lightTarget_ - l) * std::min(1.0f, dt * 1.5f);
}

}  // namespace tw
