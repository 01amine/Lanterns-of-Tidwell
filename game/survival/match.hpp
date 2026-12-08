#pragma once
#include "audio/audio.hpp"
#include "progress.hpp"
#include "sim/games.hpp"
#include "sim/strategies.hpp"
#include "sim/survival.hpp"
#include "ui.hpp"
#include "world.hpp"
#include <SDL3/SDL.h>
#include <deque>
#include <fstream>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace tw {

// Everything the match may touch.
struct Ctx {
    World& world;
    Dialogue& dlg;
    PageView& pages;
    Progress& prog;
    const Assets& assets;
    Audio& audio;
    std::ofstream& telemetry;
    std::function<void()> save;

    void log(const std::string& json) {
        if (telemetry) telemetry << "{\"t\":" << SDL_GetTicks() << "," << json << "}\n" << std::flush;
    }
    std::string snd(const std::string& rel) const { return assets.root + kNinja + "/Audio/" + rel; }
    void sfx(const std::string& rel) { audio.sfx(snd(rel)); }
    void music(const std::string& file) { audio.music(snd("Musics/" + file)); }
    void master(const std::string& key, int score) { int& m = prog.mastery[key]; m = std::max(m, std::min(3, score)); }
};

// One run of "Last Tide": Storm -> Flood -> Tsunami, about 2.5 minutes per round.
class Match {
public:
    struct Options { int role = -1; float taskTime = 75; };   // role: -1 random, 0 crew, 1 saboteur
    explicit Match(Ctx& c) : c(c) {}
    void start(Options o);
    void update(float dt, const InputState& in, bool busy);
    bool interact();                        // E pressed in the world: true if a station took it
    bool talk(const std::string& id);       // ask a villager where they were
    void drawWorld(VkContext& r, Font& font, const Camera& cam, float t);
    void drawUI(VkContext& r, Font& font, const InputState& in, float t);
    bool modal() const;                     // a full-screen panel blocks walking
    bool over() const { return phase_ == P::Over; }
    bool running() const { return started_; }

private:
    enum class P { Intro, Tasks, Contribute, Meeting, Gate, Decide, Wave, Lesson, Over };
    struct Person {
        std::string id, name, face, trait;
        std::unique_ptr<sim::Strategy> strat;
        bool alive = true;
        std::vector<sim::Move> mine, group;  // strategy histories (group = what the village did)
        std::vector<int> gave;               // rations given per round
        int seenAtBreaks = 0, repairs = 0, lastStation = -1;
        int target = -1; float work = 0, idle = 0;
        int vote = -2;                       // -2 none yet, -1 skip, else person index
        int gate = -1;                       // flood round: 0 gate, 1 house
        bool sabotaging = false;             // AI saboteur heading to break its target
        std::string line;                    // meeting statement
    };
    struct Station {
        std::string name; float x, y;        // world pixels (feet spot)
        bool broken = false; float cooldown = 0;   // 0 = needs doing
    };
    struct Feed { std::string text; Color col; float age = 0; };

    Ctx& c;
    Options opt_;
    bool started_ = false, busy_ = false;
    P phase_ = P::Intro;
    int round_ = 0;                          // 0 storm, 1 flood, 2 tsunami
    float timer_ = 0, phaseT_ = 0;
    std::mt19937 rng_{std::random_device{}()};
    std::vector<Person> ppl_;                // 0 = you
    std::vector<Station> st_;
    std::deque<Feed> feed_;
    sim::Suspicion sus_{7};
    sim::PublicGoods pg_;
    sim::PatternPredictor guess_{5};         // Fennick learns where a player-saboteur strikes
    int saboteur_ = 0, hearts_ = 2, score_ = 0;
    float safety_ = 45, sabCd_ = 12, playerSabCd_ = 0;
    int working_ = -1; float workT_ = 0, swing_ = 0, splashT_ = 0;     // player's current station job
    bool exiledSab_ = false, evacuated_ = false;
    int lastPlayerVote_ = -1, fennickHits_ = 0, fennickTries_ = 0;
    // round results
    int myGift_ = -1, totalGift_ = 0, gateCount_ = 0, threatHit_ = 0;
    bool gateSealed_ = false, held_ = false, decided_ = false;
    std::string meetResult_;
    int votedOut_ = -1;
    int roundStars_[3] = {};

    bool crew() const { return saboteur_ != 0; }
    const sim::Threat& threat() const;
    double defense() const;
    double shelter() const { return pg_.mult * totalGift_ / double(alive()); }
    int alive() const;
    Actor* actor(int i) { return c.world.find(ppl_[size_t(i)].id); }
    void push(const std::string& s, Color col);
    void setPhase(P p);

    void beginRound();
    void tasks(float dt);
    void aiTasks(float dt);
    void breakStation(int s, int who);
    void finishJob(int who, int s);
    void contribute(int gift);
    void startMeeting();
    void castVote(int target);
    void chooseGate(int g);
    void decide(bool stay);
    void runWave();
    void lesson();
    void endRun(bool crewWon, const std::string& why);

    void drawHudTasks(VkContext& r, Font& font, float t);
    void drawSuspicion(VkContext& r, Font& font, float x, float y, float w, float u, bool big);
    void drawMatrix(VkContext& r, Font& font, Box b, float u, const std::string rows[2], const std::string cols[2],
                    const double v[2][2], int hiRow, int hiCol, int dominantRow);
};

}  // namespace tw
