#pragma once
// Bet-then-watch tournament screen used by the Market and Fog acts.
#include "acts/act.hpp"
#include "sim/tournament.hpp"
#include <algorithm>

namespace tw {

struct TournamentView {
    struct Entry { std::string strategy, villager, face; int score = 0; };
    std::string title, question;
    std::vector<Entry> entries;
    bool open = false, betting = true;
    int pick = -1, bet = 1, winner = -1;
    float t = 0;
    std::function<void(bool correct, int pick)> onDone;

    void start(std::string ttl, std::string q, std::vector<Entry> e, int rounds, double noise, unsigned seed,
               std::function<void(bool, int)> done) {
        title = std::move(ttl); question = std::move(q); entries = std::move(e); onDone = std::move(done);
        std::vector<std::string> names;
        for (auto& en : entries) names.push_back(en.strategy);
        // average a few seeds so noisy tournaments are stable
        std::map<std::string, int> total;
        for (unsigned s = 0; s < 5; ++s) for (auto& [k, v] : sim::roundRobin(names, sim::Payoffs{}, rounds, noise, seed + s)) total[k] += v;
        for (auto& en : entries) en.score = total[en.strategy];
        winner = 0;
        for (size_t i = 0; i < entries.size(); ++i) if (entries[i].score > entries[size_t(winner)].score) winner = int(i);
        open = true; betting = true; pick = -1; bet = 1; t = 0;
    }

    void draw(VkContext& r, Font& font, const InputState& in, Ctx& c, float dt) {
        if (!open) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.6f});
        float pw = std::min(W * 0.92f, 300 * u), ph = std::min(H * 0.9f, 190 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, title, W / 2, b.y + 8 * u, 12 * u, kInkC);
        textWrapped(font, betting ? question : "The season plays out...", b.x + 12 * u, b.y + 24 * u, 7.5f * u, pw - 24 * u, {0.45f, 0.32f, 0.22f});
        float rowH = std::min(22 * u, (ph - 80 * u) / float(entries.size()));
        float top = b.y + 44 * u;
        int maxScore = 1;
        for (auto& e : entries) maxScore = std::max(maxScore, e.score);
        if (!betting) t += dt;
        float grow = std::min(1.0f, t / 3.5f);
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            float y = top + i * rowH;
            Box row{b.x + 10 * u, y, pw - 20 * u, rowH - 3 * u};
            bool sel = int(i) == pick;
            r.rect(row.x, row.y, row.w, row.h, sel ? Color{1.0f, 0.88f, 0.55f} : Color{0.93f, 0.85f, 0.68f}, 3 * u);
            auto face = c.assets.faces.find(e.face);
            if (face != c.assets.faces.end()) r.sprite(face->second, {0, 0, 38, 38}, row.x + 2 * u, row.y + 1 * u, row.h - 2 * u, row.h - 2 * u);
            font.draw(e.villager + "  (" + e.strategy + ")", row.x + row.h + 4 * u, row.y + 2 * u, 7 * u, kInkC);
            if (betting) {
                if (in.clicked && row.hit(in.mouseX, in.mouseY)) { pick = int(i); c.sfx("Sounds/Menu/Move1.wav"); }
            } else {
                float bw = (row.w - row.h - 12 * u) * grow * float(e.score) / float(maxScore);
                bool win = grow >= 1.0f && int(i) == winner;
                r.rect(row.x + row.h + 4 * u, row.y + row.h * 0.55f, bw, row.h * 0.32f, win ? kGoldC : Color{0.55f, 0.4f, 0.28f}, 2 * u, win ? 4 * u : 0);
                font.draw(std::to_string(int(e.score * grow)), row.x + row.h + 8 * u + bw, row.y + row.h * 0.5f, 6 * u, kInkC);
            }
        }
        float by = b.y + ph - 24 * u;
        if (betting) {
            font.draw("Bet: " + std::to_string(bet) + " shell" + (bet > 1 ? "s" : "") + "  (you have " + std::to_string(c.prog.shells) + ")",
                      b.x + 12 * u, by + 4 * u, 7 * u, kInkC);
            if (button(r, font, in, {b.x + 120 * u, by, 16 * u, 16 * u}, "-", {0.9f, 0.8f, 0.6f}, bet > 1)) bet--;
            if (button(r, font, in, {b.x + 140 * u, by, 16 * u, 16 * u}, "+", {0.9f, 0.8f, 0.6f}, bet < std::min(3, c.prog.shells))) bet++;
            if (button(r, font, in, {b.x + pw - 90 * u, by, 80 * u, 16 * u}, "Place bet", kGoldC, pick >= 0 && c.prog.shells > 0)) {
                betting = false; c.prog.shells -= bet; c.sfx("Sounds/Menu/Accept.wav");
            }
        } else if (grow >= 1.0f) {
            bool right = pick == winner;
            font.draw(right ? "You called it! +" + std::to_string(bet * 2) + " shells" : "Not this time.", b.x + 12 * u, by + 4 * u, 8 * u,
                      right ? Color{0.2f, 0.5f, 0.2f} : Color{0.6f, 0.25f, 0.2f});
            if (button(r, font, in, {b.x + pw - 90 * u, by, 80 * u, 16 * u}, "Continue", kGoldC)) {
                open = false;
                if (right) c.shells(bet * 2 + bet);
                if (onDone) onDone(right, pick);
            }
        }
    }
};

}  // namespace tw
