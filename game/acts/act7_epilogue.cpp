// Epilogue: Tidewell Evolves (evolutionary game theory sandbox) + Night Market retention quiz
#include "acts/act.hpp"
#include "sim/tournament.hpp"

namespace tw {
namespace {
const char* kStrat[4] = {"Copycat", "Always Hoard", "Always Share", "Grudger"};
const char* kWho[4] = {"Bram-types", "Silas-types", "Pip-types", "Marta-types"};
const Color kCol[4] = {{0.35f, 0.6f, 0.95f}, {0.92f, 0.35f, 0.3f}, {0.4f, 0.85f, 0.45f}, {0.85f, 0.6f, 0.25f}};

class Act7 : public Act {
public:
    using Act::Act;
    int id() const override { return 7; }
    Zone zone() const override { return Zone::Village; }
    std::string objective() const override {
        if (c.world.zone != Zone::Village) return "Return to the village square and find Fennick";
        return runs_ == 0 ? "Talk to Fennick about 'Tidewell Evolves'" : (phaseQuiz_ ? "The Night Market quiz" : "Experiment, then close the sandbox");
    }
    bool modal() const override { return open_; }

    bool talk(const std::string& who) override {
        if (c.world.zone != Zone::Village || who != "fennick") return false;
        c.dlg.say("Fennick", "Inspector", "My little toy! Imagine all of Tidewell, a hundred villagers, each playing one personality.");
        c.dlg.say("Fennick", "Inspector", "Every season the poorest copy the richest. YOU set the rules: how many there are of each type, how long they trade, how foggy it is.",
                  [this](int) { reset(); open_ = true; });
        return true;
    }

    void drawUI(VkContext& r, Font& font, const InputState& in, float) override {
        if (!open_) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.6f});
        float pw = std::min(W * 0.96f, 330 * u), ph = std::min(H * 0.94f, 200 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "Tidewell Evolves", W / 2, b.y + 5 * u, 12 * u, kInkC);
        float lx = b.x + 10 * u, y = b.y + 22 * u;
        // controls (left column)
        for (int i = 0; i < 4; ++i) {
            font.draw(std::string(kWho[i]) + ": " + std::to_string(start_[size_t(i)]), lx, y + 3 * u, 6.5f * u, kCol[i]);
            if (button(r, font, in, {lx + 78 * u, y, 13 * u, 13 * u}, "-", {0.9f, 0.8f, 0.6f}, !running_ && start_[size_t(i)] > 0)) start_[size_t(i)] -= 5, reset(false);
            if (button(r, font, in, {lx + 93 * u, y, 13 * u, 13 * u}, "+", {0.9f, 0.8f, 0.6f}, !running_)) start_[size_t(i)] += 5, reset(false);
            y += 16 * u;
        }
        font.draw("Days per season: " + std::to_string(rounds_), lx, y + 3 * u, 6.5f * u, kInkC);
        if (button(r, font, in, {lx + 78 * u, y, 13 * u, 13 * u}, "-", {0.9f, 0.8f, 0.6f}, !running_ && rounds_ > 1)) rounds_ = rounds_ > 5 ? rounds_ - 5 : 1, reset(false);
        if (button(r, font, in, {lx + 93 * u, y, 13 * u, 13 * u}, "+", {0.9f, 0.8f, 0.6f}, !running_)) rounds_ = rounds_ == 1 ? 5 : rounds_ + 5, reset(false);
        y += 16 * u;
        font.draw("Fog: " + std::to_string(int(noise_ * 100 + 0.5)) + "%", lx, y + 3 * u, 6.5f * u, kInkC);
        if (button(r, font, in, {lx + 78 * u, y, 13 * u, 13 * u}, "-", {0.9f, 0.8f, 0.6f}, !running_ && noise_ > 0.001)) noise_ -= 0.05, reset(false);
        if (button(r, font, in, {lx + 93 * u, y, 13 * u, 13 * u}, "+", {0.9f, 0.8f, 0.6f}, !running_ && noise_ < 0.3)) noise_ += 0.05, reset(false);
        y += 20 * u;
        if (button(r, font, in, {lx, y, 106 * u, 16 * u}, running_ ? "Running..." : "Run 20 seasons", kGoldC, !running_)) run();
        // chart (right): one stacked column per generation
        float cx = b.x + 125 * u, cy = b.y + 24 * u, cw = pw - 135 * u, chh = ph - 60 * u;
        r.rect(cx, cy, cw, chh, {0.93f, 0.86f, 0.7f}, 3 * u);
        if (!history_.empty()) {
            float colW = cw / 21.0f;
            for (size_t g = 0; g < history_.size() && g <= size_t(shown_); ++g) {
                int total = 0; for (int i = 0; i < 4; ++i) total += history_[g][size_t(i)];
                float yy = cy + chh;
                for (int i = 0; i < 4; ++i) {
                    float hgt = total ? chh * history_[g][size_t(i)] / float(total) : 0;
                    yy -= hgt;
                    r.rect(cx + g * colW + 1 * u, yy, colW - 2 * u, hgt, kCol[i]);
                }
            }
        }
        textWrapped(font, comment_, cx, cy + chh + 4 * u, 6.5f * u, cw, {0.45f, 0.3f, 0.2f});
        if (running_) { anim_ += 1.0f / 60.0f; shown_ = int(anim_ * 8); if (shown_ >= int(history_.size())) { running_ = false; finishRun(); } }
        if (button(r, font, in, {b.x + pw - 70 * u, b.y + ph - 20 * u, 60 * u, 15 * u}, "Close", {0.9f, 0.8f, 0.6f}, !running_ && runs_ > 0)) {
            open_ = false;
            if (!c.prog.done[7] && !phaseQuiz_) nightMarket();
        }
    }

private:
    bool open_ = false, running_ = false, phaseQuiz_ = false;
    std::array<int, 4> start_{25, 25, 25, 25};
    int rounds_ = 10, runs_ = 0, shown_ = 0;
    double noise_ = 0.0;
    float anim_ = 0;
    std::vector<std::array<int, 4>> history_;
    std::string comment_ = "Set up the island, then press Run.";
    std::set<std::string> seen_;

    void reset(bool full = true) { history_.clear(); shown_ = 0; if (full) comment_ = "Set up the island, then press Run."; }

    void run() {
        sim::Population pop;
        for (int i = 0; i < 4; ++i) if (start_[size_t(i)] > 0) pop[kStrat[i]] = start_[size_t(i)];
        history_.clear();
        auto snap = [&] { std::array<int, 4> s{}; for (int i = 0; i < 4; ++i) s[size_t(i)] = pop.count(kStrat[i]) ? pop[kStrat[i]] : 0; history_.push_back(s); };
        snap();
        for (int g = 0; g < 20; ++g) { pop = sim::evolve(pop, sim::Payoffs{}, rounds_, noise_, 1, 5, unsigned(1000 + runs_ * 31 + g)); snap(); }
        running_ = true; anim_ = 0; shown_ = 0; runs_++;
        c.log("\"event\":\"evolve_run\",\"rounds\":" + std::to_string(rounds_) + ",\"noise\":" + std::to_string(noise_) +
              ",\"start\":[" + std::to_string(start_[0]) + "," + std::to_string(start_[1]) + "," + std::to_string(start_[2]) + "," + std::to_string(start_[3]) + "]");
    }

    void finishRun() {
        auto& last = history_.back();
        int best = 0; for (int i = 1; i < 4; ++i) if (last[size_t(i)] > last[size_t(best)]) best = i;
        std::string w = kWho[best];
        if (rounds_ <= 2) { comment_ = "Short seasons: there's no tomorrow, so cheaters take over. Just like the harbor!"; seen_.insert("short"); }
        else if (best == 0 || best == 3) { comment_ = w + " take over. With long seasons, trust pays and cheaters die out."; seen_.insert("trust"); }
        else if (best == 1) comment_ = "Silas-types win. Try more days per season, or fewer Pip-types for them to feed on.";
        else comment_ = "Pip-types survive... as long as nobody cheats. Add a few Silas-types and watch.";
        if (noise_ > 0.1) comment_ += " (Fog makes grudges expensive.)";
    }

    void nightMarket() {
        phaseQuiz_ = true;
        c.dlg.say("Fennick", "Inspector", "The rules of a world shape who thrives in it. Remember that, keeper.");
        c.dlg.say("Ana", "Villager5", "And now, the Night Market! Every stall has one riddle from your adventures. Ready?", [this](int) {
            quiz({{"Ana", "Villager5", "Two shops on one street could both keep prices high, but each is tempted to undercut the other. Which lantern is this?",
                   {"The Harbor (a dilemma)", "The Hill (coordination)"}, 0, "Yes: tempted to cheat, both lose if both do.", "It's a dilemma: the Harbor."},
                  {"Ana", "Villager5", "A town's well runs dry because everyone waters their garden. What would help most?",
                   {"Asking nicely", "A limit with a fine for breaking it"}, 1, "Rules with teeth, like the reef.", "Remember the reef: rules need a fine."},
                  {"Ana", "Villager5", "Your friend usually replies kindly, but one message seems rude. Best response?",
                   {"Forgive one slip", "Never speak again"}, 0, "Forgive a little, like Odo in the fog.", "That's Marta's way, and the fog showed where it leads."},
                  {"Ana", "Villager5", "In the sandbox, what helped the honest villagers win?",
                   {"Long seasons: people meet again and again", "Very short seasons"}, 0, "Tomorrow matters!", "Short seasons let cheaters win. Long ones grow trust."}},
                 [this](int score) {
                     int stars = std::min(3, (score >= 3 ? 1 : 0) + (score == 4 ? 1 : 0) + (seen_.size() >= 2 ? 1 : 0));
                     complete("The Rules Shape the Game", "the final page. Scholars call this evolutionary game theory",
                              "People copy what works. So the rules of a place (how often we meet, how clear our messages are, what cheating costs) "
                              "decide whether trust or cheating spreads.\n\nChange the rules, and you change the people.",
                              stars, {"evolution"}, [this] {
                                  c.dlg.say("Grandma Ysolde", "OldWoman", "Every lantern lit, every page restored. Open your journal (J) to see everything you learned.");
                              });
                 });
        });
    }
};
}  // namespace

std::unique_ptr<Act> makeAct7(Ctx& c) { return std::make_unique<Act7>(c); }

}  // namespace tw
