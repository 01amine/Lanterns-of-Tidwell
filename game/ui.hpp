#pragma once
#include "assets.hpp"
#include "platform/window.hpp"
#include "render/font.hpp"
#include "world.hpp"
#include <deque>
#include <functional>
#include <string>
#include <vector>

namespace tw {

struct Line {
    std::string name, face;            // speaker name + character folder ("" = narrator)
    std::string text;
    std::vector<std::string> choices;  // empty = just continue
    std::function<void(int)> onChoice; // called with chosen index (or 0 when no choices)
};

// Bottom-of-screen dialogue with portrait, typewriter text and choice buttons.
class Dialogue {
public:
    void say(const std::string& name, const std::string& face, const std::string& text,
             std::function<void(int)> then = nullptr);
    void ask(const std::string& name, const std::string& face, const std::string& text,
             std::vector<std::string> choices, std::function<void(int)> onChoice);
    bool active() const { return !queue_.empty(); }
    void clear() { queue_.clear(); }
    // returns true if it consumed the input
    void update(float dt, const InputState& in, VkContext& r, Font& font, const Assets& a);
    void draw(VkContext& r, Font& font, const Assets& a, const InputState& in);
private:
    struct Layout { float s, x, y, w, h; std::vector<Box> choiceBoxes; };
    Layout layout(VkContext& r, Font& font, const Assets& a) const;
    std::deque<Line> queue_;
    float typed_ = 0;
    int selected_ = 0;
};

// Full-screen parchment page: Ysolde's journal and the Lantern Cards.
struct Page {
    std::string title, subtitle, body, footer;
    int stars = -1;                    // -1 = hide stars
    bool golden = false;
};

class PageView {
public:
    void show(Page p, std::function<void()> then = nullptr) { pages_.push_back({std::move(p), std::move(then)}); t_ = 0; }
    bool active() const { return !pages_.empty(); }
    void update(float dt, const InputState& in);
    void draw(VkContext& r, Font& font, float time);
private:
    std::deque<std::pair<Page, std::function<void()>>> pages_;
    float t_ = 0;
};

// The village tally board: a 2x2 table the player fills in by living through outcomes.
struct TallyBoard {
    bool visible = false;
    std::string title = "Harbor tally board";
    std::string rowL[2] = {"you share", "you hide"}, colL[2] = {"they share", "they hide"};
    std::string themWord = "them";
    bool known[2][2] = {};             // [you: 0 share / 1 hide][them: 0 share / 1 hide]
    int you[2][2] = {{3, 0}, {5, 1}};
    int them[2][2] = {{3, 5}, {0, 1}};
    int lastMe = -1, lastThem = -1;
    float flash = 0;
    int compareColumn = -1;            // dominance highlight: which "they ..." column to compare
    void draw(VkContext& r, Font& font, const Assets& a, float time);
    bool complete() const { return known[0][0] && known[0][1] && known[1][0] && known[1][1]; }
};

void drawHud(VkContext& r, Font& font, const std::string& objective, const std::string& stats);

// Immediate-mode helpers for minigame screens.
void panel(VkContext& r, Box b, float u, bool parchment = true);
bool button(VkContext& r, Font& font, const InputState& in, Box b, const std::string& text, Color base, bool enabled = true);
void textCentered(Font& font, const std::string& text, float cx, float y, float size, Color c);
void textWrapped(Font& font, const std::string& text, float x, float y, float size, float width, Color c);
extern const Color kInkC, kGoldC, kShareC, kHideC;
float uiScale(VkContext& r);

}  // namespace tw
