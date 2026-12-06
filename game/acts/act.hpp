#pragma once
#include "audio/audio.hpp"
#include "progress.hpp"
#include "ui.hpp"
#include "world.hpp"
#include <SDL3/SDL.h>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace tw {

// Everything an act may touch.
struct Ctx {
    World& world;
    Dialogue& dlg;
    PageView& pages;
    TallyBoard& board;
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
    void shells(int n) { prog.shells = std::max(0, prog.shells + n); if (n > 0) sfx("Sounds/Bonus/Coin.wav"); }
    void master(const std::string& key, int score) { int& m = prog.mastery[key]; m = std::max(m, std::min(3, score)); }
};

class Act {
public:
    explicit Act(Ctx& c) : c(c) {}
    virtual ~Act() = default;
    virtual int id() const = 0;
    virtual Zone zone() const = 0;
    virtual void onEnter() {}                                 // player entered this act's zone
    virtual bool talk(const std::string& who) = 0;            // true if handled
    virtual void update(float) {}
    virtual std::string objective() const = 0;
    virtual std::string stats() const { return ""; }
    virtual bool modal() const { return false; }              // full-screen minigame open
    virtual void drawUI(VkContext&, Font&, const InputState&, float) {}
    virtual bool focus(float&, float&) const { return false; } // camera override

protected:
    Ctx& c;
    struct Q { std::string who, face, text; std::vector<std::string> opts; int correct; std::string right, wrong; };

    // Ask questions in a row; calls done(numberCorrect).
    void quiz(std::vector<Q> qs, std::function<void(int)> done) {
        auto list = std::make_shared<std::vector<Q>>(std::move(qs));
        auto score = std::make_shared<int>(0);
        auto step = std::make_shared<std::function<void(size_t)>>();
        *step = [this, list, score, step, done](size_t i) {
            if (i >= list->size()) { done(*score); return; }
            const Q& q = (*list)[i];
            c.dlg.ask(q.who, q.face, q.text, q.opts, [this, list, score, step, i](int pick) {
                const Q& qq = (*list)[i];
                bool ok = pick == qq.correct;
                *score += ok;
                c.log("\"event\":\"quiz\",\"act\":" + std::to_string(id()) + ",\"q\":" + std::to_string(i + 1) +
                      ",\"pick\":" + std::to_string(pick) + ",\"correct\":" + (ok ? "true" : "false"));
                c.sfx(ok ? "Sounds/Menu/Accept.wav" : "Sounds/Menu/Cancel.wav");
                c.dlg.say(qq.who, qq.face, ok ? qq.right : qq.wrong, [step, i](int) { (*step)(i + 1); });
            });
        };
        (*step)(0);
    }

    // Golden Lantern Card, lights the lantern, saves.
    void complete(const std::string& title, const std::string& subtitle, const std::string& body, int stars,
                  const std::vector<std::string>& concepts, std::function<void()> after) {
        stars = std::max(0, std::min(3, stars));
        c.prog.done[size_t(id())] = true;
        c.prog.stars[size_t(id())] = std::max(c.prog.stars[size_t(id())], stars);
        for (auto& k : concepts) c.master(k, stars);
        c.shells(2 + stars);
        c.log("\"event\":\"act_end\",\"act\":" + std::to_string(id()) + ",\"stars\":" + std::to_string(stars));
        c.audio.sfx(c.snd("Jingles/Success1.wav"));
        Page card{title, subtitle, body, "", stars, true};
        c.pages.show(card, [this, after] {
            for (auto& l : c.world.lamps) if (l.act == id()) l.light = 0.01f;   // fades in
            c.save();
            if (after) after();
        });
    }
};

std::unique_ptr<Act> makeAct1(Ctx& c);
std::unique_ptr<Act> makeAct2(Ctx& c);
std::unique_ptr<Act> makeAct3(Ctx& c);
std::unique_ptr<Act> makeAct4(Ctx& c);
std::unique_ptr<Act> makeAct5(Ctx& c);
std::unique_ptr<Act> makeAct6(Ctx& c);
std::unique_ptr<Act> makeAct7(Ctx& c);

}  // namespace tw
