// Last Tide: escalating disasters, a hidden saboteur, and the game theory to survive them.
#include "survival/match.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace tw {
namespace {

const InputState kNoInput{};
const Color kDim{0.45f, 0.32f, 0.22f}, kWhiteC{1, 1, 1}, kBlueC{0.45f, 0.72f, 0.95f}, kRed{0.9f, 0.25f, 0.2f};

std::string f1(double v) { char b[32]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
std::string pct(double v) { char b[32]; std::snprintf(b, sizeof b, "%d%%", int(std::lround(v * 100))); return b; }
std::string mmss(float s) { int t = std::max(0, int(std::ceil(s))); char b[16]; std::snprintf(b, sizeof b, "%d:%02d", t / 60, t % 60); return b; }

struct Villager { const char* id; const char* name; const char* face; const char* strat; const char* trait; };
// Each villager plays a classic repeated-game strategy.
const Villager kVillagers[6] = {
    {"bram", "Bram", "Villager2", "Copycat", "Copycat: does what the village did last time"},
    {"silas", "Silas", "Noble", "Always Hoard", "Always Hoard: never gives, always bets on the favourite"},
    {"pip", "Pip", "Child", "Always Share", "Always Share: trusts everyone, hates voting"},
    {"marta", "Marta", "Woman", "Grudger", "Grudger: cooperates until crossed once, then never forgives"},
    {"fennick", "Fennick", "Inspector", "Detective", "Detective: probes first, then decides by the numbers"},
    {"odo", "Old Odo", "Master", "Forgiver", "Forgiver: lets one mistake slide, punishes two"},
};
const char* kRoundName[3] = {"STORM", "FLOOD", "TSUNAMI"};

void bar(VkContext& r, float x, float y, float w, float h, float frac, Color col, float u) {
    r.rect(x, y, w, h, {0.1f, 0.08f, 0.06f, 0.75f}, h / 2);
    if (frac > 0.01f) r.rect(x + 1 * u, y + 1 * u, (w - 2 * u) * std::clamp(frac, 0.0f, 1.0f), h - 2 * u, col, (h - 2 * u) / 2);
}

}  // namespace

const sim::Threat& Match::threat() const {
    static const sim::Threat t[3] = {sim::stormThreat(), sim::floodThreat(), sim::tsunamiThreat()};
    return t[std::clamp(round_, 0, 2)];
}

int Match::alive() const { int n = 0; for (auto& p : ppl_) n += p.alive; return n; }

double Match::defense() const {
    double d = safety_ / 10.0 + shelter();
    if (round_ == 1 && decided_) d += gateSealed_ ? 6.0 : 0.4 * (alive() - gateCount_);
    if (exiledSab_) d += 2.0;
    return d;
}

void Match::push(const std::string& s, Color col) {
    feed_.push_front({s, col, 0});
    while (feed_.size() > 5) feed_.pop_back();
}

void Match::setPhase(P p) { phase_ = p; phaseT_ = 0; }

bool Match::modal() const {
    return started_ && (phase_ == P::Contribute || phase_ == P::Meeting || phase_ == P::Gate || phase_ == P::Decide);
}

// ---------------------------------------------------------------- setup
void Match::start(Options o) {
    opt_ = o;
    started_ = true;
    c.world.load(c.assets, Zone::Village, c.prog);
    ppl_.clear();
    Person me; me.id = "wren"; me.name = "You"; me.face = "Boy"; me.trait = "you";
    ppl_.push_back(std::move(me));
    for (auto& v : kVillagers) {
        Person p; p.id = v.id; p.name = v.name; p.face = v.face; p.trait = v.trait;
        p.strat = sim::makeByName(v.strat);
        ppl_.push_back(std::move(p));
        if (Actor* a = c.world.find(v.id)) { a->wander = false; a->talkable = true; }
    }
    st_ = {{"West sea wall", 14 * kTile, 19 * kTile}, {"East sea wall", 30 * kTile, 19 * kTile},
           {"Food store", 17 * kTile + 8, 8 * kTile}, {"Pier boats", 22 * kTile + 8, 19 * kTile + 8},
           {"Lighthouse bell", 28 * kTile + 8, 8 * kTile}};
    sus_ = sim::Suspicion(7);
    guess_ = sim::PatternPredictor(5);
    saboteur_ = o.role == 1 ? 0 : o.role == 0 ? 1 + int(rng_() % 6) : int(rng_() % 7);
    hearts_ = 2; score_ = 0; safety_ = 45; round_ = 0;
    exiledSab_ = evacuated_ = false; lastPlayerVote_ = -1; fennickHits_ = fennickTries_ = 0;
    feed_.clear();
    c.log("\"event\":\"run_start\",\"saboteur\":" + std::to_string(saboteur_));
    c.sfx("Jingles/Secret2.wav");
    setPhase(P::Intro);
    if (crew())
        c.pages.show({"You are CREW", "Last Tide: 3 disasters are coming",
                      "One of the 6 villagers is secretly a SABOTEUR who wants the town to drown.\n\n"
                      "Walk with WASD or click. Press E at glowing stations to do tasks, and repair the ones that turn red.\n\n"
                      "Watch who keeps turning up near broken stations. The suspicion panel uses Bayes' rule to turn those clues into probabilities.",
                      "Survive the Storm, the Flood and the Tsunami.", -1, false},
                     [this] { beginRound(); });
    else
        c.pages.show({"You are the SABOTEUR", "nobody knows... yet",
                      "Press E at a station to break it, but you'll be seen if any villager is close by. Wait until you're alone.\n\n"
                      "Give little to the shelter, blame others at meetings, and let the waves do the rest.\n\n"
                      "Careful: Fennick the Detective learns your habits. Be unpredictable.",
                      "Win if the town falls. Lose if you're voted out.", -1, false},
                     [this] { beginRound(); });
}

void Match::beginRound() {
    for (auto& s : st_) { s.broken = false; s.cooldown = 0; }
    for (size_t i = 1; i < ppl_.size(); ++i) { ppl_[i].target = -1; ppl_[i].work = 0; ppl_[i].idle = 0.5f + i * 0.4f; ppl_[i].sabotaging = false; }
    myGift_ = -1; totalGift_ = 0; gateCount_ = 0; gateSealed_ = false; decided_ = false; votedOut_ = -1; meetResult_.clear();
    working_ = -1; sabCd_ = 10 + float(rng_() % 6); playerSabCd_ = 4;
    timer_ = opt_.taskTime;
    c.world.flood = 0;
    const Color tints[3] = {{0.15f, 0.2f, 0.35f, 0.25f}, {0.1f, 0.18f, 0.32f, 0.35f}, {0.35f, 0.1f, 0.12f, 0.3f}};
    c.world.tint = tints[round_];
    c.world.fog = round_ != 1;
    const char* mus[3] = {"28 - Tension.ogg", "14 - Curse.ogg", "17 - Fight.ogg"};
    c.music(mus[round_]);
    const auto& th = threat();
    std::string fc;
    for (auto [s, p] : th.dist) fc += "  " + pct(p) + " chance of strength " + std::to_string(s) + "\n";
    const char* blurb[3] = {"Dark clouds over Tidewell. The first wave is small, if luck is with us.",
                            "The river is rising. This time the great gate matters.",
                            "The sea pulls back from the shore. Everyone knows what that means."};
    setPhase(P::Intro);
    c.pages.show({std::string("Round ") + std::to_string(round_ + 1) + "/3: " + kRoundName[round_], blurb[round_],
                  "Forecast (a probability distribution):\n" + fc + "Expected strength = " + f1(th.expected()) +
                      "\n\nYour defense = Safety/10 + Shelter" + (round_ == 1 ? " + Gate" : "") + ". You have " + mmss(opt_.taskTime) + " to prepare.",
                  "", -1, false},
                 [this] { setPhase(P::Tasks); c.sfx("Sounds/Alert/Alert2.wav"); push("Prepare! Do tasks at the glowing stations.", kGoldC); });
}

// ---------------------------------------------------------------- tasks phase
void Match::update(float dt, const InputState&, bool busy) {
    busy_ = busy;
    if (!started_) return;
    for (auto& f : feed_) f.age += dt;
    if (phase_ == P::Wave) {
        phaseT_ += dt;
        float level = held_ ? 1.5f : 5.0f;
        c.world.flood = level * std::min(1.0f, phaseT_ / 2.5f);
        if ((splashT_ -= dt) <= 0 && phaseT_ < 3.2f) {   // the wave crashing in along the waterline
            splashT_ = 0.08f;
            Actor& me = c.world.actors[0];
            float x = me.x + float(int(rng_() % 400) - 200), y = (c.world.seaRow + 1 - c.world.flood) * kTile;
            c.world.splashAt(x, y + float(rng_() % 10));
        }
        if (phaseT_ > 4.0f && !busy && phase_ == P::Wave) lesson();
        return;
    }
    if (busy) return;
    phaseT_ += dt;
    if (phase_ == P::Tasks) tasks(dt);
    else if (phase_ == P::Contribute && myGift_ < 0 && phaseT_ > 20) contribute(0);
    else if (phase_ == P::Meeting && votedOut_ == -1 && meetResult_.empty() && phaseT_ > 35) castVote(-1);
    else if (phase_ == P::Gate && !decided_ && phaseT_ > 20) chooseGate(1);
    else if (phase_ == P::Decide && !decided_ && phaseT_ > 20) decide(true);
}

void Match::tasks(float dt) {
    timer_ -= dt;
    int broken = 0;
    for (auto& s : st_) { broken += s.broken; if (s.cooldown > 0) s.cooldown -= dt; }
    safety_ = std::clamp(safety_ - dt * (0.45f + 0.8f * broken), 0.0f, 100.0f);
    playerSabCd_ -= dt;
    Actor& me = c.world.actors[0];
    swing_ -= dt;
    me.acting = working_ >= 0 || swing_ > 0;
    if (me.acting) me.anim += dt;
    if (working_ >= 0) {
        Station& s = st_[size_t(working_)];
        if (std::hypot(me.x - s.x, me.y - s.y) > 24) { working_ = -1; push("Job interrupted: stay at the station.", kDim); }
        else if ((workT_ += dt) >= (s.broken ? 2.0f : 1.4f)) { finishJob(0, working_); working_ = -1; }
    }
    aiTasks(dt);
    if (timer_ <= 0) {
        working_ = -1; me.acting = false;
        for (size_t i = 1; i < ppl_.size(); ++i) if (Actor* a = actor(int(i))) a->goX = a->goY = -1;
        c.sfx("Sounds/Alert/Alert.wav");
        setPhase(P::Contribute);
    }
}

void Match::aiTasks(float dt) {
    for (size_t idx = 1; idx < ppl_.size(); ++idx) {
        int i = int(idx);
        Person& p = ppl_[idx];
        Actor* a = actor(i);
        if (!p.alive || !a) continue;
        bool isSab = i == saboteur_ && !exiledSab_;
        if (isSab) sabCd_ -= dt;
        if (p.work > 0) {
            if ((p.work -= dt) <= 0) { finishJob(i, p.target); p.target = -1; p.idle = 0.6f + float(rng_() % 150) / 100.0f; }
            continue;
        }
        if (p.target >= 0) {
            Station& s = st_[size_t(p.target)];
            if (std::hypot(a->x - s.x, a->y - s.y) < 22) {
                a->goX = a->goY = -1;
                if (p.sabotaging) {
                    p.sabotaging = false;
                    if (!s.broken) breakStation(p.target, i);
                    sabCd_ = (round_ == 2 ? 13.0f : 18.0f) + float(rng_() % 700) / 100.0f;
                    p.target = -1; p.idle = 1.0f;
                } else if (s.broken || s.cooldown <= 0) p.work = 2.0f;
                else { p.target = -1; p.idle = 0.3f; }
            } else if (a->goX < 0) { a->goX = s.x + float(int(rng_() % 13) - 6); a->goY = s.y + float(int(rng_() % 7) - 3); }
            continue;
        }
        if ((p.idle -= dt) > 0) continue;
        int pick = -1;
        if (isSab && sabCd_ <= 0) {
            // A mixed strategy: strike a uniformly random intact station so nobody can guard the right one.
            std::vector<int> ok;
            for (int s = 0; s < int(st_.size()); ++s) if (!st_[size_t(s)].broken) ok.push_back(s);
            if (!ok.empty()) { pick = ok[rng_() % ok.size()]; p.sabotaging = true; }
        } else if (!crew() && p.id == "fennick" && rng_() % 3 != 0) {
            pick = guess_.predict(rng_);   // guard where the saboteur usually strikes
        } else {
            std::vector<int> broken, needed;
            for (int s = 0; s < int(st_.size()); ++s) {
                bool taken = false;
                for (auto& q : ppl_) if (&q != &p && q.target == s) taken = true;
                if (st_[size_t(s)].broken) broken.push_back(s);
                else if (st_[size_t(s)].cooldown <= 0 && !taken) needed.push_back(s);
            }
            if (!broken.empty() && (!isSab || rng_() % 10 < 3)) pick = broken[rng_() % broken.size()];
            else if (!needed.empty()) pick = needed[rng_() % needed.size()];
            else pick = int(rng_() % st_.size());
        }
        p.target = pick;
        Station& s = st_[size_t(pick)];
        a->goX = s.x + float(int(rng_() % 13) - 6); a->goY = s.y + float(int(rng_() % 7) - 3);
    }
}

void Match::finishJob(int who, int si) {
    if (si < 0) return;
    Station& s = st_[size_t(si)];
    Person& p = ppl_[size_t(who)];
    p.lastStation = si;
    bool fake = who == saboteur_;
    if (s.broken) {
        s.broken = false; s.cooldown = 10;
        p.repairs++;
        sus_.clue(who, sim::kSeenRepairing.first, sim::kSeenRepairing.second);
        safety_ = std::min(100.0f, safety_ + 4);
        push(p.name + (who == 0 ? " repaired the " : " repaired the ") + s.name + ".", kShareC);
        if (who == 0) c.sfx("Sounds/Menu/Accept3.wav");
    } else if (s.cooldown <= 0) {
        s.cooldown = 12;
        if (!fake) safety_ = std::min(100.0f, safety_ + (who == 0 ? 7.0f : 2.5f));
        if (who == 0) { c.sfx("Sounds/Bonus/Coin.wav"); push(std::string("Task done: ") + s.name + (fake ? " (faked)" : " +7 safety"), kGoldC); }
    }
}

void Match::breakStation(int si, int who) {
    Station& s = st_[size_t(si)];
    s.broken = true;
    c.sfx("Sounds/Elemental/Explosion2.wav");
    if (si < 2) for (int k = 0; k < 3; ++k) c.world.splashAt(s.x + float(k * 10 - 10), s.y + 18);   // sea pours through the wall
    // Witnesses: everyone within 80px is "seen nearby". The saboteur is only seen if someone else is close.
    bool watched = false;
    for (size_t j = 0; j < ppl_.size(); ++j) {
        if (int(j) == who || !ppl_[j].alive) continue;
        Actor* a = actor(int(j));
        if (a && std::hypot(a->x - s.x, a->y - s.y) < 90) watched = true;
    }
    std::vector<int> seen;
    for (size_t j = 0; j < ppl_.size(); ++j) {
        if (!ppl_[j].alive) continue;
        Actor* a = actor(int(j));
        if (!a) continue;
        bool near = std::hypot(a->x - s.x, a->y - s.y) < 80;
        if (int(j) == who ? watched : near) seen.push_back(int(j));
    }
    std::string names;
    for (int j : seen) {
        sus_.clue(j, sim::kSeenNearBreak.first, sim::kSeenNearBreak.second);
        ppl_[size_t(j)].seenAtBreaks++;
        names += (names.empty() ? "" : ", ") + ppl_[size_t(j)].name;
    }
    push(s.name + " SABOTAGED!", kRed);
    push(names.empty() ? "Nobody saw anything." : "Seen nearby: " + names, {1.0f, 0.7f, 0.6f});
    if (who == 0) {
        fennickTries_++;
        Person& f = ppl_[5];
        if (f.alive && f.target == si) { fennickHits_++; push("Fennick was waiting for you there...", kHideC); }
        guess_.observe(si);
    }
    c.log("\"event\":\"sabotage\",\"round\":" + std::to_string(round_) + ",\"station\":" + std::to_string(si) +
          ",\"by\":" + std::to_string(who) + ",\"seen\":" + (watched ? "true" : "false"));
}

bool Match::interact() {
    if (!started_ || phase_ != P::Tasks) return false;
    Actor& me = c.world.actors[0];
    int best = -1; float bd = 22;
    for (size_t s = 0; s < st_.size(); ++s) {
        float d = std::hypot(me.x - st_[s].x, me.y - st_[s].y);
        if (d < bd) { bd = d; best = int(s); }
    }
    if (best < 0) return false;
    Station& s = st_[size_t(best)];
    if (!crew()) {
        if (!s.broken && playerSabCd_ <= 0) { breakStation(best, 0); playerSabCd_ = 14; swing_ = 0.7f; return true; }
        if (s.broken) { push("Already broken. Move on before someone comes.", kDim); return true; }
        if (s.cooldown <= 0) { working_ = best; workT_ = 0; push("Faking a task while sabotage recharges...", kDim); return true; }
        push("Sabotage recharging: " + mmss(playerSabCd_), kDim);
        return true;
    }
    if (s.broken || s.cooldown <= 0) { working_ = best; workT_ = 0; c.sfx("Sounds/Menu/Move2.wav"); }
    else push(s.name + " is fine for now (" + mmss(s.cooldown) + ").", kDim);
    return true;
}

bool Match::talk(const std::string& id) {
    if (!started_) return false;
    for (size_t i = 1; i < ppl_.size(); ++i) {
        Person& p = ppl_[i];
        if (p.id != id) continue;
        std::string where;
        int st = p.lastStation;
        if (int(i) == saboteur_ && !exiledSab_ && rng_() % 2) st = int(rng_() % st_.size());   // lies half the time
        where = st < 0 ? "I only just got here. Busy, busy!" : "I was at the " + st_[size_t(st)].name + ". Check if you like.";
        c.dlg.say(p.name, p.face, phase_ == P::Tasks ? where : "Not now, keeper. We have a wave to beat.");
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- secret contribution (public goods)
void Match::contribute(int gift) {
    myGift_ = gift;
    totalGift_ = gift;
    ppl_[0].gave.push_back(gift);
    for (size_t i = 1; i < ppl_.size(); ++i) {
        Person& p = ppl_[i];
        if (!p.alive) { p.gave.push_back(-1); continue; }
        sim::Move m = p.strat->decide(p.mine, p.group, rng_);
        int g = m == sim::Move::Share ? 2 + int(rng_() % 2) : int(rng_() % 2);
        if (int(i) == saboteur_) g = int(rng_() % 2);
        p.mine.push_back(m);
        p.gave.push_back(g);
        totalGift_ += g;
    }
    double avg = double(totalGift_) / alive();
    sim::Move groupMove = avg >= 1.5 ? sim::Move::Share : sim::Move::Hoard;
    for (size_t i = 1; i < ppl_.size(); ++i) if (ppl_[i].alive) ppl_[i].group.push_back(groupMove);
    pg_.n = alive();
    int pts = int(std::lround(pg_.payoff(gift, totalGift_ - gift)));
    if (crew()) score_ += pts;
    c.log("\"event\":\"contribute\",\"round\":" + std::to_string(round_) + ",\"gift\":" + std::to_string(gift) +
          ",\"total\":" + std::to_string(totalGift_));
    c.sfx("Sounds/Bonus/Coin2.wav");
    if (round_ == 0)
        c.dlg.ask("Fennick", "Inspector", "Before the total is read out: look at the payoff matrix. Whatever the others do, which choice pays YOU more?",
                  {"Giving everything to the shelter", "Keeping my rations"}, [this](int pick) {
                      bool ok = pick == 1;
                      roundStars_[0] = ok ? 3 : 1;
                      c.master("dominant", roundStars_[0]); c.master("dilemma", roundStars_[0]); c.master("publicgoods", roundStars_[0]);
                      c.sfx(ok ? "Sounds/Menu/Accept.wav" : "Sounds/Menu/Cancel.wav");
                      c.dlg.say("Fennick", "Inspector", ok ? "Right: keeping is a DOMINANT strategy. Each ration you give comes back as only 3/7 of a ration to you. Yet if all keep, all get 3 instead of 9."
                                                           : "Check the rows: keeping beats giving in BOTH columns. That's a dominant strategy. And that's the trap: if everyone keeps, everyone gets 3 instead of 9.");
                  });
}

// ---------------------------------------------------------------- meeting and vote (Bayes)
void Match::startMeeting() {
    setPhase(P::Meeting);
    votedOut_ = -1; meetResult_.clear();
    if (exiledSab_) { meetResult_ = "The saboteur is gone. The village works in peace."; return; }
    c.sfx("Sounds/Alert/Alert3.wav");
    int grudge = -1, grudgeN = 0;
    for (size_t j = 0; j < ppl_.size(); ++j)
        if (ppl_[j].alive && ppl_[j].seenAtBreaks > grudgeN) { grudgeN = ppl_[j].seenAtBreaks; grudge = int(j); }
    for (size_t idx = 1; idx < ppl_.size(); ++idx) {
        int i = int(idx);
        Person& p = ppl_[idx];
        p.vote = -2;
        if (!p.alive) continue;
        // most likely saboteur from this villager's point of view (not themselves, not the dead)
        int most = -1;
        for (int j = 0; j < int(ppl_.size()); ++j)
            if (j != i && ppl_[size_t(j)].alive && (most < 0 || sus_.p(j) > sus_.p(most))) most = j;
        double pm = most >= 0 ? sus_.p(most) : 0;
        std::string nm = most >= 0 ? (most == 0 ? std::string("the keeper") : ppl_[size_t(most)].name) : "";
        auto vote = [&](int t, const std::string& say) { p.vote = t; p.line = say; if (!p.line.empty()) p.line[0] = char(std::toupper(p.line[0])); };
        if (i == saboteur_ && pm < 0.2) {
            vote(-1, "Hard to say. Let's not rush anything.");   // blends in when there's no evidence
        } else if (i == saboteur_) {   // blame-shift: point at the most suspicious innocent
            vote(most, nm + " was near the trouble. I'm sure of it. " + pct(pm) + "!");
        } else if (p.id == "pip") {
            if (pm > 0.6) vote(most, "I trust everyone... but " + nm + " is " + pct(pm) + " likely. Sorry!");
            else vote(-1, "I don't want to vote anyone out! Skip!");
        } else if (p.id == "silas") {
            vote(most, nm + ". I always back the favourite. " + pct(pm) + " is the best odds on the table.");
        } else if (p.id == "bram") {
            if (lastPlayerVote_ >= 0 && lastPlayerVote_ != i && ppl_[size_t(lastPlayerVote_)].alive)
                vote(lastPlayerVote_, "You pointed at " + ppl_[size_t(lastPlayerVote_)].name + " last time, keeper. I'll follow.");
            else if (pm > 0.4) vote(most, nm + " keeps turning up near broken things.");
            else vote(-1, "Not enough to go on. I'll skip.");
        } else if (p.id == "marta") {
            if (grudge >= 0 && grudge != i) vote(grudge, (grudge == 0 ? std::string("Keeper") : ppl_[size_t(grudge)].name) + ", you were seen at a sabotage. I don't forget.");
            else vote(-1, "Nobody's crossed me. Yet.");
        } else if (p.id == "fennick") {
            if (pm > 0.35) vote(most, "By Bayes' rule, " + nm + " is " + pct(pm) + " likely. Prior 1/7, updated by every clue. Enough for me.");
            else vote(-1, "Best guess is only " + pct(pm) + ". The evidence is too thin. Skip.");
        } else {   // odo
            if (most >= 0 && ppl_[size_t(most)].seenAtBreaks >= 2 && pm > 0.45) vote(most, "Once is chance. Twice is a pattern. " + nm + ".");
            else vote(-1, "Everyone deserves a second chance. Skip.");
        }
    }
}

void Match::castVote(int target) {
    lastPlayerVote_ = target;
    std::vector<int> count(ppl_.size(), 0);
    int skip = 0;
    if (target >= 0) count[size_t(target)]++; else skip++;
    for (size_t i = 1; i < ppl_.size(); ++i) {
        if (!ppl_[i].alive) continue;
        if (ppl_[i].vote >= 0) count[size_t(ppl_[i].vote)]++; else skip++;
    }
    int top = -1, topN = 0; bool tie = false;
    for (int j = 0; j < int(count.size()); ++j) {
        if (count[size_t(j)] > topN) { topN = count[size_t(j)]; top = j; tie = false; }
        else if (count[size_t(j)] == topN && topN > 0) tie = true;
    }
    if (target >= 0 && target == saboteur_) { int& b = c.prog.mastery["bayes"]; b = std::min(3, b + 1); }
    c.log("\"event\":\"vote\",\"round\":" + std::to_string(round_) + ",\"me\":" + std::to_string(target) +
          ",\"top\":" + std::to_string(top) + ",\"p\":" + f1(target >= 0 ? sus_.p(target) : 0));
    if (top < 0 || tie || topN <= skip) {
        votedOut_ = -3;
        meetResult_ = tie ? "A tie. Nobody is exiled." : "Most villagers skipped. Nobody is exiled.";
        return;
    }
    votedOut_ = top;
    Person& out = ppl_[size_t(top)];
    if (top == 0) { meetResult_ = "The village votes YOU out."; return; }
    out.alive = false;
    auto& acts = c.world.actors;
    acts.erase(std::remove_if(acts.begin() + 1, acts.end(), [&](const Actor& a) { return a.id == out.id; }), acts.end());
    if (top == saboteur_) {
        exiledSab_ = true;
        safety_ = std::min(100.0f, safety_ + 15);
        meetResult_ = out.name + " is exiled... and WAS the saboteur! (+15 safety, +2 defense)";
        c.sfx("Jingles/Success2.wav");
    } else {
        sus_.clear(top);
        safety_ = std::max(0.0f, safety_ - 10);
        meetResult_ = out.name + " is exiled... but was innocent. Morale drops (-10 safety). The odds shift to everyone else.";
        c.sfx("Jingles/GameOver2.wav");
    }
}

// ---------------------------------------------------------------- flood gates (stag hunt)
void Match::chooseGate(int g) {
    decided_ = true;
    ppl_[0].gate = g;
    gateCount_ = g == 0;
    int tot = 0, n = 0;
    for (auto& p : ppl_) if (!p.gave.empty() && p.gave.back() >= 0) { tot += p.gave.back(); n++; }
    double trust = n ? tot / (3.0 * n) : 0.5;   // what the village gave last round
    for (size_t i = 1; i < ppl_.size(); ++i) {
        Person& p = ppl_[i];
        if (!p.alive) continue;
        bool gate;
        if (int(i) == saboteur_) gate = false;
        else if (p.id == "pip" || p.id == "odo") gate = true;
        else if (p.id == "silas") gate = trust >= 0.6;
        else if (p.id == "bram") gate = myGift_ >= 2;
        else if (p.id == "marta") gate = std::find(p.group.begin(), p.group.end(), sim::Move::Hoard) == p.group.end();
        else gate = trust >= 0.5;
        p.gate = gate ? 0 : 1;
        gateCount_ += gate;
    }
    int need = alive() - 1;
    gateSealed_ = gateCount_ >= need;
    if (crew()) score_ += g == 0 ? (gateSealed_ ? 6 : 0) : 3;
    c.log("\"event\":\"gate\",\"me\":" + std::to_string(g) + ",\"count\":" + std::to_string(gateCount_) + ",\"sealed\":" + (gateSealed_ ? "true" : "false"));
    c.sfx(gateSealed_ ? "Sounds/Bonus/PowerUp1.wav" : "Sounds/Menu/Cancel2.wav");
}

// ---------------------------------------------------------------- tsunami decision (expected value)
void Match::decide(bool stay) {
    decided_ = true;
    evacuated_ = !stay;
    double p = threat().probHeld(defense()), ev = p * 30;
    int sc = (stay == (ev >= 12)) ? 3 : 1;
    c.master("ev", sc);
    roundStars_[2] = std::max(roundStars_[2], sc);
    c.log("\"event\":\"decide\",\"stay\":" + std::string(stay ? "true" : "false") + ",\"p\":" + f1(p));
}

// ---------------------------------------------------------------- the wave
void Match::runWave() {
    threatHit_ = threat().sample(rng_);
    held_ = evacuated_ || defense() >= threatHit_;
    if (!evacuated_ && !held_) hearts_ -= round_ == 2 ? 2 : 1;
    if (crew()) score_ += evacuated_ ? 12 : held_ ? (round_ == 2 ? 30 : 10) : 0;
    else if (!held_) score_ += 15;
    c.sfx("Sounds/Elemental/Water5.wav");
    splashT_ = 0;
    c.log("\"event\":\"wave\",\"round\":" + std::to_string(round_) + ",\"strength\":" + std::to_string(threatHit_) +
          ",\"defense\":" + f1(defense()) + ",\"held\":" + (held_ ? "true" : "false"));
    setPhase(P::Wave);
}

void Match::lesson() {
    setPhase(P::Lesson);
    double d = defense(), p = threat().probHeld(d);
    std::string res = evacuated_ ? "Everyone reached the hill. The town was left to the sea, but nobody was lost."
                    : held_ ? "The wave hit with strength " + std::to_string(threatHit_) + ". Your defense of " + f1(d) + " HELD."
                            : "The wave hit with strength " + std::to_string(threatHit_) + ". Your defense of " + f1(d) + " BROKE.";
    res += "\nBefore it hit, the chance of holding was " + pct(p) + ".";
    Page pg;
    if (round_ == 0) {
        auto m = pg_.matrix();
        pg = {"The Shelter Trap", "Prisoner's dilemma with 7 players: a public-goods game",
              res + "\n\nThe village gave " + std::to_string(totalGift_) + " of " + std::to_string(alive() * 3) + " rations. "
                    "In the payoff matrix, keeping beat giving in both columns (" + f1(m[1][0]) + " > " + f1(m[0][0]) + " and " + f1(m[1][1]) + " > " + f1(m[0][1]) +
                    "), so keeping is a dominant strategy. But all-give (" + f1(m[0][0]) + " each) beats all-keep (" + f1(m[1][1]) + " each).\n\nWhat is smart for one can be foolish for all.",
              "", roundStars_[0], true};
    } else if (round_ == 1) {
        pg = {"The Great Gate", "Stag Hunt: two Nash equilibria",
              res + "\n\n" + std::to_string(gateCount_) + " of " + std::to_string(alive()) + " went to the gate (" + std::to_string(alive() - 1) + " needed): " +
                    (gateSealed_ ? "SEALED." : "it failed.") +
                    "\n\nAll-at-the-gate and all-at-home are both Nash equilibria: nobody gains by switching alone. The gate is the better bet only if you think more than " +
                    pct(sim::gateThreshold(sim::floodGates())) + " will come. That's why trust (what people gave last round) decides which equilibrium you land in.",
              "", roundStars_[1], true};
    } else {
        pg = {"The Last Wave", "Expected value and mixed strategies",
              res + "\n\nStaying was worth " + pct(p) + " x 30 = " + f1(p * 30) + " points on average; evacuating was a sure 12. "
                    "Expected value = sum of (probability x payoff).\n\n" +
                    (crew() ? "The saboteur chose stations at random: a mixed strategy. When you can't predict someone, you can't guard against them."
                            : "Fennick predicted " + std::to_string(fennickHits_) + " of your " + std::to_string(fennickTries_) + " sabotages. Patterns get exploited; randomness (a mixed strategy) doesn't."),
              "", roundStars_[2], true};
        if (!crew()) c.master("mixed", fennickTries_ == 0 ? 1 : fennickHits_ * 2 < fennickTries_ ? 3 : 1);
        else c.master("mixed", 1);
    }
    c.sfx(held_ ? "Jingles/Success1.wav" : "Jingles/GameOver.wav");
    c.pages.show(pg, [this] {
        c.world.flood = 0;
        if (hearts_ <= 0) endRun(false, "The sea broke through. Tidewell has fallen.");
        else if (round_ == 2) endRun(true, evacuated_ ? "Everyone survived on the hill." : "Tidewell stands. All three waves held.");
        else { round_++; beginRound(); }
    });
}

void Match::endRun(bool crewWon, const std::string& why) {
    bool won = crew() ? crewWon : !crewWon;
    setPhase(P::Over);
    c.prog.runs++;
    if (won) c.prog.wins++;
    c.prog.best = std::max(c.prog.best, score_);
    c.save();
    std::string recap;
    for (size_t i = 1; i < ppl_.size(); ++i) {
        auto& p = ppl_[i];
        std::string g;
        for (int v : p.gave) g += v < 0 ? "-" : std::to_string(v);
        recap += p.name + (int(i) == saboteur_ ? " [SABOTEUR]" : "") + ": gave " + (g.empty() ? "-" : g) + ". " + p.trait + "\n";
    }
    c.log("\"event\":\"run_end\",\"won\":" + std::string(won ? "true" : "false") + ",\"score\":" + std::to_string(score_));
    c.audio.sfx(c.snd(won ? "Jingles/LevelUp1.wav" : "Jingles/GameOver3.wav"));
    c.pages.show({won ? "VICTORY" : "DEFEAT", why,
                  std::string(crew() ? "You were crew. " : "You were the saboteur. ") + "Score: " + std::to_string(score_) + "   Best: " + std::to_string(c.prog.best) +
                      "\n\nThe villagers, and the strategy each one played:\n" + recap,
                  "Each villager is a strategy from game theory. Play again: roles are random.", -1, won});
}

// ---------------------------------------------------------------- drawing
void Match::drawWorld(VkContext& r, Font& font, const Camera& cam, float t) {
    if (!started_ || phase_ == P::Over) return;
    const float z = cam.zoom;
    Actor& me = c.world.actors[0];
    for (size_t i = 0; i < st_.size(); ++i) {
        const Station& s = st_[i];
        float sx = (s.x - cam.x) * z, sy = (s.y - cam.y) * z;
        float pulse = 0.5f + 0.5f * std::sin(t * 5 + i);
        Color col = s.broken ? kRed : s.cooldown <= 0 ? kGoldC : Color{0.5f, 0.8f, 0.55f, 0.6f};
        float glow = phase_ == P::Tasks && (s.broken || s.cooldown <= 0) ? (3 + 3 * pulse) * z : 0;
        // station object (Cainos sheets, 32px art drawn at half size), feet at the station spot
        struct Art { const Texture* tex; Region ok, bad; };
        const Art art[5] = {{c.assets.structs, {32, 32, 64, 96}, {32, 160, 64, 96}},     // sea walls: intact / cracked
                            {c.assets.structs, {128, 32, 65, 96}, {128, 160, 65, 96}},
                            {c.assets.props, {160, 18, 32, 46}, {96, 76, 32, 49}},        // crate / burst-open chest
                            {c.assets.props, {162, 153, 28, 36}, {164, 288, 25, 27}},     // barrel / tipped pot
                            {c.assets.props, {352, 174, 32, 77}, {416, 194, 32, 57}}};    // bell pillar / broken pillar
        const Art& a = art[i];
        Region src = s.broken ? a.bad : a.ok;
        float scale = i < 2 ? 0.35f : 0.5f, w = src.w * scale * z, h = src.h * scale * z;
        float base = sy - 2 * z;
        r.rect(sx - 7 * z, base - 2 * z, 14 * z, 5 * z, col, 2.5f * z, glow);              // glowing pad shows the state
        r.sprite(a.tex, src, sx - w / 2, base - h, w, h, s.broken ? Color{1.0f, 0.6f, 0.55f} : Color{1, 1, 1});
        if (s.broken) textCentered(font, "!", sx, sy - 30 * z, 9 * z, kRed);
        if (std::hypot(me.x - s.x, me.y - s.y) < 40)
            textCentered(font, s.name + (s.broken ? " (BROKEN: E to repair)" : s.cooldown <= 0 ? " (E)" : ""), sx, sy + 4 * z, 4 * z, kWhiteC);
    }
    // work progress bars
    auto prog = [&](float wx, float wy, float f) {
        float sx = (wx - cam.x) * z, sy = (wy - cam.y) * z;
        bar(r, sx - 8 * z, sy - 26 * z, 16 * z, 3 * z, f, kGoldC, z / 3);
    };
    if (working_ >= 0) prog(me.x, me.y, workT_ / (st_[size_t(working_)].broken ? 2.0f : 1.4f));
    for (size_t i = 1; i < ppl_.size(); ++i)
        if (ppl_[i].work > 0) if (Actor* a = actor(int(i))) prog(a->x, a->y, 1 - ppl_[i].work / 2.0f);
}

void Match::drawSuspicion(VkContext& r, Font& font, float x, float y, float w, float u, bool big) {
    float rowH = (big ? 11 : 8) * u, sz = (big ? 7 : 5.5f) * u;
    for (size_t j = 0; j < ppl_.size(); ++j) {
        bool dead = !ppl_[j].alive;
        float p = float(sus_.p(int(j)));
        Color txt = big ? kInkC : kWhiteC;
        font.draw(ppl_[j].name, x, y, sz, dead ? Color{0.5f, 0.5f, 0.5f} : txt);
        float bx = x + w * 0.38f, bw = w * 0.42f;
        bar(r, bx, y + 1 * u, bw, sz * 0.8f, dead ? 0 : p, p > 0.4f ? kHideC : p > 0.2f ? kGoldC : kShareC, u * 0.5f);
        font.draw(dead ? "exiled" : pct(p), bx + bw + 3 * u, y, sz, dead ? Color{0.5f, 0.5f, 0.5f} : txt);
        y += rowH;
    }
}

void Match::drawMatrix(VkContext& r, Font& font, Box b, float u, const std::string rows[2], const std::string cols[2],
                       const double v[2][2], int hiRow, int hiCol, int dominantRow) {
    float lw = b.w * 0.34f, cw = (b.w - lw) / 2, hh = 11 * u, ch = (b.h - hh) / 2, sz = 6.5f * u;
    for (int cI = 0; cI < 2; ++cI) textCentered(font, cols[cI], b.x + lw + cw * (cI + 0.5f), b.y + 2 * u, sz, kDim);
    for (int rI = 0; rI < 2; ++rI) {
        float y = b.y + hh + rI * ch;
        textWrapped(font, rows[rI], b.x, y + ch / 2 - sz, sz, lw - 4 * u, rI == dominantRow ? Color{0.75f, 0.45f, 0.1f} : kInkC);
        for (int cI = 0; cI < 2; ++cI) {
            float x = b.x + lw + cI * cw;
            bool hi = rI == hiRow && cI == hiCol;
            r.rect(x + 1.5f * u, y + 1.5f * u, cw - 3 * u, ch - 3 * u, hi ? Color{1.0f, 0.9f, 0.6f} : Color{0.93f, 0.86f, 0.7f}, 3 * u, hi ? 4 * u : 0);
            textCentered(font, f1(v[rI][cI]), x + cw / 2, y + ch / 2 - 5 * u, 10 * u, kInkC);
        }
    }
}

void Match::drawHudTasks(VkContext& r, Font& font, float t) {
    float W = r.width(), u = uiScale(r);
    // top-left: round, timer, safety, hearts
    float x = 6 * u, y = 6 * u, pw = 150 * u;
    r.rect(x, y, pw, 44 * u, {0.06f, 0.05f, 0.05f, 0.7f}, 4 * u);
    font.draw(std::string("ROUND ") + std::to_string(round_ + 1) + "/3  " + kRoundName[round_], x + 6 * u, y + 4 * u, 8 * u, kGoldC);
    if (phase_ == P::Tasks) {
        Color tc = timer_ < 10 && std::fmod(t, 0.6f) < 0.3f ? kRed : kWhiteC;
        font.draw(mmss(timer_), x + pw - 30 * u, y + 4 * u, 9 * u, tc);
    }
    font.draw("Safety", x + 6 * u, y + 17 * u, 6 * u, kWhiteC);
    bar(r, x + 36 * u, y + 17 * u, pw - 44 * u, 7 * u, safety_ / 100.0f, safety_ > 50 ? kShareC : safety_ > 25 ? kGoldC : kHideC, u);
    font.draw("Town", x + 6 * u, y + 29 * u, 6 * u, kWhiteC);
    for (int h = 0; h < 2; ++h) r.rect(x + 36 * u + h * 10 * u, y + 29 * u, 7 * u, 7 * u, h < hearts_ ? kRed : Color{0.3f, 0.3f, 0.3f}, 3.5f * u);
    font.draw("Defense " + f1(defense()) + "  Score " + std::to_string(score_), x + 62 * u, y + 29 * u, 6 * u, {1.0f, 0.88f, 0.55f});
    // role reminder
    std::string role = crew() ? "CREW: E at glowing stations. Repair red ones. Talk to villagers to ask where they were."
                              : (playerSabCd_ > 0 ? "SABOTEUR: sabotage ready in " + mmss(playerSabCd_) : "SABOTEUR: sabotage READY. E at a station when nobody's near.");
    auto lines = font.wrap(role, 5.5f * u, pw - 10 * u);
    r.rect(x, y + 48 * u, pw, 4 * u + lines.size() * 7 * u, {0.06f, 0.05f, 0.05f, 0.6f}, 3 * u);
    float ly = y + 50 * u;
    for (auto& l : lines) { font.draw(l, x + 5 * u, ly, 5.5f * u, crew() ? kShareC : kHideC); ly += 7 * u; }
    // top-right: event feed and suspicion
    float fw = 120 * u, fx = W - fw - 6 * u, fy = 6 * u;
    r.rect(fx, fy, fw, 18 * u + 7 * 8 * u + 46 * u, {0.06f, 0.05f, 0.05f, 0.65f}, 4 * u);
    font.draw("Who is the saboteur?", fx + 5 * u, fy + 4 * u, 6 * u, kGoldC);
    font.draw("P(saboteur | clues)", fx + 5 * u, fy + 11 * u, 4.5f * u, {0.8f, 0.8f, 0.8f});
    drawSuspicion(r, font, fx + 5 * u, fy + 18 * u, fw - 10 * u, u, false);
    float ey = fy + 18 * u + 7 * 8 * u + 2 * u;
    for (auto& f : feed_) {
        Color col = f.col; col.a = std::max(0.35f, 1.0f - f.age / 20.0f);
        for (auto& l : font.wrap(f.text, 5 * u, fw - 10 * u)) { if (ey > fy + 18 * u + 7 * 8 * u + 44 * u) break; font.draw(l, fx + 5 * u, ey, 5 * u, col); ey += 6.5f * u; }
    }
}

void Match::drawUI(VkContext& r, Font& font, const InputState& inRaw, float t) {
    if (!started_ || phase_ == P::Over || phase_ == P::Intro) return;
    const InputState& in = busy_ ? kNoInput : inRaw;
    float W = r.width(), H = r.height(), u = uiScale(r);
    if (phase_ == P::Tasks || phase_ == P::Wave || phase_ == P::Lesson) {
        drawHudTasks(r, font, t);
        if (phase_ == P::Tasks && button(r, font, in, {W - 96 * u, H - 22 * u, 90 * u, 16 * u}, "Ring the bell: meet now", {0.95f, 0.6f, 0.4f})) timer_ = 0;
        if (phase_ == P::Wave) textCentered(font, std::string(kRoundName[round_]) + " strength " + std::to_string(threatHit_) + (held_ ? ": HELD!" : ": BROKEN THROUGH!"),
                                            W / 2, H * 0.4f, 16 * u, held_ ? kGoldC : kRed);
        return;
    }
    r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.55f});
    float pw = std::min(W * 0.96f, 330 * u), ph = std::min(H * 0.94f, 200 * u);
    Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
    panel(r, b, u);
    float timeLeft = 0;
    auto timerTxt = [&](float limit) { timeLeft = limit - phaseT_; font.draw(mmss(timeLeft), b.x + pw - 26 * u, b.y + 6 * u, 8 * u, timeLeft < 6 ? kHideC : kDim); };

    if (phase_ == P::Contribute) {
        textCentered(font, "The Shelter Store: secret contribution", W / 2, b.y + 6 * u, 10 * u, kInkC);
        textWrapped(font, "You have 3 rations. Each one you KEEP is a point for you. Each one you GIVE goes to the shelter, where the store is multiplied by 3 and shared by all " +
                              std::to_string(alive()) + ". Nobody sees what you give, only the total.",
                    b.x + 10 * u, b.y + 20 * u, 6 * u, pw * 0.5f - 14 * u, kDim);
        std::string rows[2] = {"you give 3", "you keep 3"}, cols[2] = {"others give all", "others keep all"};
        pg_.n = alive();
        auto m = pg_.matrix();
        double v[2][2] = {{m[0][0], m[0][1]}, {m[1][0], m[1][1]}};
        font.draw("Payoff matrix (your points)", b.x + pw * 0.52f, b.y + 20 * u, 6 * u, kInkC);
        bool revealed = myGift_ >= 0 && !c.dlg.active();
        drawMatrix(r, font, {b.x + pw * 0.52f, b.y + 28 * u, pw * 0.45f, 60 * u}, u, rows, cols, v, -1, -1, revealed || round_ > 0 ? 1 : -1);
        if (myGift_ < 0) {
            timerTxt(20);
            font.draw("How many rations do you give?  (keys 1-3)", b.x + 10 * u, b.y + 100 * u, 7 * u, kInkC);
            for (int g = 0; g <= 3; ++g) {
                bool pick = button(r, font, in, {b.x + 10 * u + g * 40 * u, b.y + 112 * u, 36 * u, 18 * u}, std::to_string(g), g == 0 ? kHideC : g == 3 ? kShareC : kGoldC);
                if (pick || (in.number == g && g > 0)) { contribute(g); break; }
            }
            if (button(r, font, in, {b.x + 10 * u, b.y + 134 * u, 156 * u, 14 * u}, "Keep everything (0)", {0.9f, 0.8f, 0.6f})) contribute(0);
        } else if (revealed) {
            int others = totalGift_ - myGift_;
            textWrapped(font, "You gave " + std::to_string(myGift_) + ". The village gave " + std::to_string(totalGift_) + " of " + std::to_string(alive() * 3) +
                                  " in total.\nShelter = 3 x " + std::to_string(totalGift_) + " / " + std::to_string(alive()) + " = " + f1(shelter()) + " defense.\nYour points: " +
                                  std::to_string(3 - myGift_) + " kept + " + f1(shelter()) + " shared = " + f1(pg_.payoff(myGift_, others)) + ".",
                        b.x + 10 * u, b.y + 98 * u, 6.5f * u, pw - 20 * u, kInkC);
            if (button(r, font, in, {W / 2 - 50 * u, b.y + ph - 24 * u, 100 * u, 16 * u}, "To the meeting", kGoldC) || in.interact) startMeeting();
        }
    } else if (phase_ == P::Meeting) {
        textCentered(font, "Emergency meeting", W / 2, b.y + 6 * u, 10 * u, kInkC);
        float lx = b.x + 10 * u, lw = pw * 0.42f;
        font.draw("P(saboteur | every clue so far)", lx, b.y + 20 * u, 6 * u, kInkC);
        drawSuspicion(r, font, lx, b.y + 30 * u, lw, u, true);
        textWrapped(font, "Starts at 1/7 each. Seen near a sabotage: x0.9 if guilty, x0.3 if innocent. Repairing: x0.3 vs x0.8. Then rescale to 100%.",
                    lx, b.y + 30 * u + 7 * 11 * u + 2 * u, 5 * u, lw, kDim);
        float rx = b.x + pw * 0.46f, rw = pw * 0.52f, ry = b.y + 20 * u;
        if (meetResult_.empty()) {
            timerTxt(35);
            for (size_t i = 1; i < ppl_.size(); ++i) {
                if (!ppl_[i].alive) continue;
                font.draw(ppl_[i].name + ":", rx, ry, 5.5f * u, kInkC);
                auto lines = font.wrap(ppl_[i].line, 5 * u, rw - 30 * u);
                for (auto& l : lines) { font.draw(l, rx + 30 * u, ry, 5 * u, kDim); ry += 6.5f * u; }
                ry += 1.5f * u;
            }
            font.draw(crew() ? "Your vote:" : "Your vote (blame someone!):", rx, ry + 2 * u, 6 * u, kInkC);
            float bx = rx, by = ry + 11 * u, bw = rw / 4 - 2 * u;
            int k = 0;
            for (size_t i = 1; i < ppl_.size(); ++i) {
                if (!ppl_[i].alive) continue;
                Box bb{bx + (k % 4) * (bw + 2 * u), by + (k / 4) * 15 * u, bw, 13 * u};
                if (button(r, font, in, bb, std::to_string(k + 1) + " " + ppl_[i].name, {0.95f, 0.7f, 0.55f}) || in.number == k + 1) { castVote(int(i)); break; }
                ++k;
            }
            Box sb{bx + (k % 4) * (bw + 2 * u), by + (k / 4) * 15 * u, bw, 13 * u};
            if (meetResult_.empty() && (button(r, font, in, sb, std::to_string(k + 1) + " Skip", {0.85f, 0.85f, 0.8f}) || in.number == k + 1)) castVote(-1);
        } else {
            for (size_t i = 1; i < ppl_.size() && !exiledSab_; ++i) {
                const Person& p = ppl_[i];
                if (p.vote == -2) continue;
                std::string v = p.vote >= 0 ? (p.vote == 0 ? "you" : ppl_[size_t(p.vote)].name) : p.vote == -1 ? "skip" : "-";
                font.draw(p.name + " voted: " + v, rx, ry, 5.5f * u, kInkC); ry += 8 * u;
            }
            textWrapped(font, meetResult_, rx, ry + 4 * u, 6.5f * u, rw, votedOut_ == saboteur_ ? Color{0.2f, 0.55f, 0.25f} : kHideC);
            if (button(r, font, in, {W / 2 - 50 * u, b.y + ph - 22 * u, 100 * u, 15 * u}, "Continue", kGoldC) || in.interact) {
                if (votedOut_ == 0) endRun(true, "The village saw through you.");
                else if (round_ == 1) {
                    setPhase(P::Gate);
                    c.dlg.ask("Fennick", "Inspector", "The gate works if almost everyone comes; your own house is a safe 3. With these payoffs, above what chance that others come is the gate the better bet?",
                              {"25%", "50%", "90%"}, [this](int pick) {
                                  bool ok = pick == 1;
                                  roundStars_[1] = ok ? 3 : 1;
                                  c.master("coordination", roundStars_[1]); c.master("nash", roundStars_[1]);
                                  c.dlg.say("Fennick", "Inspector", ok ? "Yes. Gate pays 6q, house pays 3. 6q > 3 when q > 50%. It all comes down to trust."
                                                                       : "Work it out: the gate pays 6 x q (q = chance others come), the house pays 3. 6q > 3 when q > 50%.");
                              });
                } else if (round_ == 2) {
                    if (!crew()) { evacuated_ = threat().probHeld(defense()) * 30 < 12; decided_ = true; runWave(); }
                    else {
                        setPhase(P::Decide);
                        double p = threat().probHeld(defense());
                        std::vector<std::string> opts = {pct(p)};
                        opts.push_back(pct(std::min(1.0, p + 0.3))); opts.push_back(pct(std::max(0.0, p - 0.25)));
                        if (opts[1] == opts[0]) opts[1] = pct(std::max(0.0, p - 0.45));
                        int correct = int(rng_() % 3);
                        std::swap(opts[0], opts[size_t(correct)]);
                        c.dlg.ask("Fennick", "Inspector", "Our defense is " + f1(defense()) + ". Look at the tsunami forecast. What is the probability our defense holds?",
                                  opts, [this, correct, p](int pick) {
                                      bool ok = pick == correct;
                                      c.master("probability", ok ? 3 : 1);
                                      c.dlg.say("Fennick", "Inspector", std::string(ok ? "Exactly. " : "Not quite. ") +
                                                    "Add up the chances of every strength at or below " + f1(defense()) + ": " + pct(p) + ".");
                                  });
                    }
                } else runWave();
            }
        }
    } else if (phase_ == P::Gate) {
        textCentered(font, "The Great Gate", W / 2, b.y + 6 * u, 10 * u, kInkC);
        textWrapped(font, "The river is coming. Seal the great gate together (it needs " + std::to_string(alive() - 1) + " of " + std::to_string(alive()) +
                              " people) for +6 defense, or sandbag your own house for a safe 3 points.",
                    b.x + 10 * u, b.y + 20 * u, 6 * u, pw * 0.48f - 10 * u, kDim);
        auto g = sim::floodGates();
        std::string rows[2] = {"you: gate", "you: house"}, cols[2] = {"others: gate", "others: house"};
        double v[2][2] = {{double(g.pay[0][0][0]), double(g.pay[0][1][0])}, {double(g.pay[1][0][0]), double(g.pay[1][1][0])}};
        int hr = decided_ ? ppl_[0].gate : -1, hc = decided_ ? (gateSealed_ || gateCount_ > alive() / 2 ? 0 : 1) : -1;
        drawMatrix(r, font, {b.x + pw * 0.52f, b.y + 22 * u, pw * 0.45f, 56 * u}, u, rows, cols, v, hr, hc, -1);
        font.draw("Two Nash equilibria: (gate, gate) and (house, house)", b.x + pw * 0.52f, b.y + 82 * u, 5 * u, kInkC);
        int tot = 0, n = 0;
        for (auto& p : ppl_) if (!p.gave.empty() && p.gave.back() >= 0) { tot += p.gave.back(); n++; }
        font.draw("Trust signal: the village gave " + std::to_string(tot) + "/" + std::to_string(n * 3) + " rations (" + pct(n ? tot / (3.0 * n) : 0) + ")",
                  b.x + 10 * u, b.y + 70 * u, 6 * u, kInkC);
        if (!decided_) {
            timerTxt(20);
            if (button(r, font, in, {b.x + 10 * u, b.y + 100 * u, 110 * u, 18 * u}, "Go to the gate", kShareC)) chooseGate(0);
            if (button(r, font, in, {b.x + 130 * u, b.y + 100 * u, 110 * u, 18 * u}, "Sandbag my house", kHideC)) chooseGate(1);
        } else {
            std::string who;
            for (size_t i = 1; i < ppl_.size(); ++i) if (ppl_[i].alive && ppl_[i].gate == 1) who += (who.empty() ? "" : ", ") + ppl_[i].name;
            textWrapped(font, std::to_string(gateCount_) + " of " + std::to_string(alive()) + " came to the gate. " + (gateSealed_ ? "SEALED! +6 defense." : "Not enough: the gate fails.") +
                                  (who.empty() ? "" : "\nStayed home: " + who + "."),
                        b.x + 10 * u, b.y + 100 * u, 7 * u, pw - 20 * u, gateSealed_ ? Color{0.2f, 0.55f, 0.25f} : kHideC);
            if (button(r, font, in, {W / 2 - 50 * u, b.y + ph - 22 * u, 100 * u, 15 * u}, "Face the flood", kGoldC) || in.interact) runWave();
        }
    } else if (phase_ == P::Decide) {
        textCentered(font, "Stay or evacuate?", W / 2, b.y + 6 * u, 10 * u, kInkC);
        const auto& th = threat();
        double d = defense(), p = th.probHeld(d);
        float x = b.x + 12 * u, y = b.y + 24 * u, bw = pw * 0.5f;
        font.draw("Tsunami forecast vs your defense " + f1(d), x, y, 6.5f * u, kInkC); y += 12 * u;
        for (auto [s, pr] : th.dist) {
            bool ok = s <= d;
            font.draw("strength " + std::to_string(s), x, y, 6 * u, kInkC);
            bar(r, x + 52 * u, y, bw - 70 * u, 7 * u, float(pr), ok ? kShareC : kHideC, u);
            font.draw(pct(pr) + (ok ? " held" : " breaks"), x + bw - 15 * u, y, 6 * u, ok ? Color{0.2f, 0.55f, 0.25f} : kHideC);
            y += 11 * u;
        }
        float rx = b.x + pw * 0.58f, ry = b.y + 24 * u;
        font.draw("Decision tree", rx, ry, 7 * u, kInkC); ry += 12 * u;
        font.draw("STAY:  " + pct(p) + " x 30  +  " + pct(1 - p) + " x 0", rx, ry, 6 * u, kInkC); ry += 9 * u;
        font.draw("  = EV " + f1(p * 30), rx, ry, 7 * u, p * 30 >= 12 ? Color{0.2f, 0.55f, 0.25f} : kHideC); ry += 14 * u;
        font.draw("EVACUATE:  100% x 12", rx, ry, 6 * u, kInkC); ry += 9 * u;
        font.draw("  = EV 12.0 (town abandoned)", rx, ry, 7 * u, p * 30 < 12 ? Color{0.2f, 0.55f, 0.25f} : kHideC);
        if (!decided_) {
            timerTxt(20);
            if (button(r, font, in, {W / 2 - 115 * u, b.y + ph - 30 * u, 110 * u, 18 * u}, "Stay and fortify", kShareC)) { decide(true); runWave(); }
            if (button(r, font, in, {W / 2 + 5 * u, b.y + ph - 30 * u, 110 * u, 18 * u}, "Evacuate to the hill", kBlueC)) { decide(false); runWave(); }
        }
    }
}

}  // namespace tw
