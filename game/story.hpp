#pragma once
#include "ui.hpp"
#include "world.hpp"
#include <fstream>
#include <string>

namespace tw {

// Act 1: "The Harbor Lantern" (Prisoner's Dilemma, dominant strategy).
class Story {
public:
    Story(World& w, Dialogue& d, PageView& p, TallyBoard& b, const std::string& telemetryPath);
    void start();
    void debugJump(const std::string& scene);
    void talkTo(const std::string& id);
    void update(float dt);
    std::string objective() const { return objective_; }
    std::string stats() const;
    bool focusPier() const { return phase_ == Phase::Net || phase_ == Phase::Lesson; }

private:
    enum class Phase { Intro, Roam, Net, Lesson, Quiz, Done };
    void startNight();
    void resolveNight(int myMove);
    void lesson();
    void quiz();
    void finish();
    void log(const std::string& json);

    World& world_;
    Dialogue& dlg_;
    PageView& pages_;
    TallyBoard& board_;
    std::ofstream telemetry_;
    Phase phase_ = Phase::Intro;
    std::string objective_;
    int night_ = 0, myFish_ = 0, villageFish_ = 0, correct_ = 0;
    bool metPip_ = false;
    float lightTarget_ = 0;
};

}  // namespace tw
