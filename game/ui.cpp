#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace tw {

namespace {
const Color kInk{0.24f, 0.15f, 0.10f}, kParch{0.96f, 0.89f, 0.72f}, kParchDark{0.82f, 0.68f, 0.45f};
const Color kWood{0.42f, 0.26f, 0.16f}, kWoodDark{0.25f, 0.15f, 0.09f}, kGold{1.0f, 0.80f, 0.32f};
const Color kWhite{1, 1, 1}, kShare{0.36f, 0.85f, 0.45f}, kHide{0.95f, 0.38f, 0.32f};
}

float uiScale(VkContext& r) { return std::max(1.0f, std::min(r.width() / 340.0f, r.height() / 210.0f)); }

// ---------------- Dialogue ----------------
void Dialogue::say(const std::string& n, const std::string& f, const std::string& t, std::function<void(int)> then) {
    queue_.push_back({n, f, t, {}, std::move(then)});
}
void Dialogue::ask(const std::string& n, const std::string& f, const std::string& t,
                   std::vector<std::string> c, std::function<void(int)> cb) {
    queue_.push_back({n, f, t, std::move(c), std::move(cb)});
}

Dialogue::Layout Dialogue::layout(VkContext& r, Font& font, const Assets&) const {
    Layout L;
    L.s = std::min(r.width() * 0.94f / 300.0f, uiScale(r) * 1.25f);
    L.w = 300 * L.s; L.h = 58 * L.s;
    L.x = (r.width() - L.w) * 0.5f; L.y = r.height() - L.h - 6 * L.s;
    if (!queue_.empty()) {
        const Line& ln = queue_.front();
        float size = 8.0f * L.s, bh = 20 * L.s * 0.8f, y = L.y - 4 * L.s;
        for (int i = int(ln.choices.size()) - 1; i >= 0; --i) {
            float bw = std::max(90 * L.s, font.measure(ln.choices[i], size) + 22 * L.s);
            y -= bh + 3 * L.s;
            L.choiceBoxes.insert(L.choiceBoxes.begin(), Box{L.x + L.w - bw, y, bw, bh});
        }
    }
    return L;
}

void Dialogue::update(float dt, const InputState& in, VkContext& r, Font& font, const Assets& a) {
    if (queue_.empty()) return;
    Line& ln = queue_.front();
    typed_ += dt * 55.0f;
    bool done = typed_ >= float(ln.text.size());
    Layout L = layout(r, font, a);
    if (!ln.choices.empty() && done) {
        if (in.navUp) selected_ = std::max(0, selected_ - 1);
        if (in.navDown) selected_ = std::min(int(ln.choices.size()) - 1, selected_ + 1);
        for (size_t i = 0; i < L.choiceBoxes.size(); ++i)
            if (L.choiceBoxes[i].hit(in.mouseX, in.mouseY)) selected_ = int(i);
        int pick = -1;
        if (in.number >= 1 && in.number <= int(ln.choices.size())) pick = in.number - 1;
        if (in.interact) pick = selected_;
        if (in.clicked)
            for (size_t i = 0; i < L.choiceBoxes.size(); ++i)
                if (L.choiceBoxes[i].hit(in.mouseX, in.mouseY)) pick = int(i);
        if (pick >= 0) {
            auto cb = std::move(ln.onChoice);
            queue_.pop_front(); typed_ = 0; selected_ = 0;
            if (cb) cb(pick);
        }
        return;
    }
    if (in.interact || in.clicked) {
        if (!done) { typed_ = float(ln.text.size()); return; }
        auto cb = std::move(ln.onChoice);
        queue_.pop_front(); typed_ = 0; selected_ = 0;
        if (cb) cb(0);
    }
}

void Dialogue::draw(VkContext& r, Font& font, const Assets& a, const InputState& in) {
    if (queue_.empty()) return;
    const Line& ln = queue_.front();
    Layout L = layout(r, font, a);
    float s = L.s;
    r.sprite(a.dialog, {0, 0, 300, 58}, L.x, L.y, L.w, L.h);
    auto face = a.faces.find(ln.face);
    if (face != a.faces.end()) r.sprite(face->second, {0, 0, 38, 38}, L.x + 5 * s, L.y + 14 * s, 38 * s, 38 * s);
    if (!ln.name.empty()) font.draw(ln.name, L.x + 8 * s, L.y + 1.2f * s, 7.0f * s, {0.98f, 0.93f, 0.85f});
    float size = 8.0f * s;
    std::string shown = ln.text.substr(0, size_t(std::min<float>(typed_, float(ln.text.size()))));
    auto lines = font.wrap(shown, size, 236 * s);
    float ty = L.y + 14 * s;
    for (auto& l : lines) { font.draw(l, L.x + 54 * s, ty, size, kInk); ty += font.lineHeight(size); }
    bool done = typed_ >= float(ln.text.size());
    if (done && ln.choices.empty()) {   // blinking "continue" arrow
        float blink = std::fmod(float(SDL_GetTicks()) / 500.0f, 2.0f) < 1.0f ? 1.0f : 0.3f;
        r.rect(L.x + L.w - 14 * s, L.y + L.h - 12 * s, 5 * s, 5 * s, {0.85f, 0.45f, 0.25f, blink}, 2.5f * s);
    }
    if (done)
        for (size_t i = 0; i < ln.choices.size(); ++i) {
            const Box& b = L.choiceBoxes[i];
            bool sel = int(i) == selected_;
            r.sprite(a.choice, {0, 0, 64, 20}, b.x, b.y, b.w, b.h, sel ? Color{1, 1, 1} : Color{0.82f, 0.82f, 0.82f});
            if (sel) r.rect(b.x + 5 * s, b.y + b.h * 0.5f - 2 * s, 4 * s, 4 * s, {0.9f, 0.45f, 0.2f}, 2 * s);
            std::string label = std::to_string(i + 1) + ". " + ln.choices[i];
            font.draw(label, b.x + 12 * s, b.y + (b.h - size) * 0.5f, size, kInk);
        }
    (void)in;
}

// ---------------- Pages ----------------
void PageView::update(float dt, const InputState& in) {
    if (pages_.empty()) return;
    t_ += dt;
    if (t_ > 0.6f && (in.interact || in.clicked)) {
        auto then = std::move(pages_.front().second);
        pages_.pop_front(); t_ = 0;
        if (then) then();
    }
}

void PageView::draw(VkContext& r, Font& font, float time) {
    if (pages_.empty()) return;
    const Page& p = pages_.front().first;
    float W = r.width(), H = r.height(), u = uiScale(r);
    float appear = std::min(1.0f, t_ * 3.0f);
    r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.72f * appear});
    float pw = std::min(W * 0.86f, 250 * u), ph = std::min(H * 0.86f, 170 * u);
    float px = (W - pw) * 0.5f, py = (H - ph) * 0.5f + (1 - appear) * 20 * u;
    if (p.golden) r.rect(px, py, pw, ph, kGold, 6 * u, 14 * u * (0.8f + 0.2f * std::sin(time * 3)));
    r.rect(px - 2 * u, py - 2 * u, pw + 4 * u, ph + 4 * u, kWoodDark, 6 * u);
    r.rect(px, py, pw, ph, kParch, 5 * u);
    r.rect(px + 4 * u, py + 4 * u, pw - 8 * u, ph - 8 * u, {0.98f, 0.93f, 0.80f}, 4 * u);
    float tsz = 13 * u, y = py + 10 * u;
    float tw = font.measure(p.title, tsz);
    font.draw(p.title, px + (pw - tw) * 0.5f, y, tsz, p.golden ? Color{0.70f, 0.42f, 0.08f} : kInk);
    y += tsz * 1.4f;
    if (!p.subtitle.empty()) {
        float ssz = 8 * u, sw = font.measure(p.subtitle, ssz);
        font.draw(p.subtitle, px + (pw - sw) * 0.5f, y, ssz, {0.50f, 0.36f, 0.22f});
        y += ssz * 1.8f;
    }
    r.rect(px + 20 * u, y, pw - 40 * u, 1 * u, kParchDark);
    y += 6 * u;
    float bsz = 8.5f * u;
    for (auto& l : font.wrap(p.body, bsz, pw - 30 * u)) { font.draw(l, px + 15 * u, y, bsz, kInk); y += font.lineHeight(bsz); }
    if (p.stars >= 0) {
        float sz = 10 * u, sx = px + pw * 0.5f - 1.5f * sz * 1.6f;
        for (int i = 0; i < 3; ++i) {
            Color c = i < p.stars ? kGold : Color{0.75f, 0.70f, 0.60f};
            r.rect(sx + i * sz * 1.6f, py + ph - 30 * u, sz, sz, c, sz * 0.25f, i < p.stars ? 4 * u : 0);
        }
    }
    std::string foot = p.footer.empty() ? "tap / space to continue" : p.footer;
    float fsz = 6.5f * u, fw = font.measure(foot, fsz);
    if (t_ > 0.6f) font.draw(foot, px + (pw - fw) * 0.5f, py + ph - 13 * u, fsz, {0.55f, 0.42f, 0.30f});
}

// ---------------- Tally board ----------------
void TallyBoard::draw(VkContext& r, Font& font, const Assets& a, float time) {
    if (!visible) return;
    float u = uiScale(r) * 0.72f;
    float cw = 54 * u, ch = 26 * u, lw = 42 * u, hh = 14 * u;
    float bw = lw + 2 * cw + 10 * u, bh = hh + 2 * ch + 22 * u;
    float x = r.width() - bw - 6 * u, y = 6 * u;
    r.rect(x - 2 * u, y - 2 * u, bw + 4 * u, bh + 4 * u, kWoodDark, 4 * u);
    r.rect(x, y, bw, bh, kWood, 3 * u);
    float tsz = 7 * u;
    font.draw(title, x + (bw - font.measure(title, tsz)) * 0.5f, y + 3 * u, tsz, {0.98f, 0.90f, 0.70f});
    float gx = x + 5 * u + lw, gy = y + 13 * u + hh;
    float lsz = 6 * u;
    for (int c = 0; c < 2; ++c) {
        Color col = c == 0 ? kShare : kHide;
        font.draw(colL[c], gx + c * cw + (cw - font.measure(colL[c], lsz)) * 0.5f, gy - hh + 3 * u, lsz, col);
    }
    for (int rr = 0; rr < 2; ++rr) {
        font.draw(rowL[rr], x + 4 * u, gy + rr * ch + ch * 0.5f - lsz * 0.5f, lsz, rr == 0 ? kShare : kHide);
        for (int c = 0; c < 2; ++c) {
            float cx = gx + c * cw, cy = gy + rr * ch;
            bool last = rr == lastMe && c == lastThem && flash > 0;
            bool cmp = compareColumn == c;
            Color bg = known[rr][c] ? kParch : Color{0.55f, 0.42f, 0.30f};
            r.rect(cx + 1.5f * u, cy + 1.5f * u, cw - 3 * u, ch - 3 * u, bg, 2 * u,
                   last ? 5 * u * flash : (cmp ? 3 * u * (0.6f + 0.4f * std::sin(time * 5)) : 0));
            if (!known[rr][c]) {
                font.draw("?", cx + cw * 0.5f - 3 * u, cy + ch * 0.5f - 5 * u, 10 * u, {0.85f, 0.75f, 0.60f});
                continue;
            }
            float isz = 9 * u, nsz = 7 * u;
            r.sprite(a.fish, {0, 0, 16, 16}, cx + 4 * u, cy + 3.5f * u, isz, isz);
            font.draw("you " + std::to_string(you[rr][c]), cx + 4 * u + isz + 2 * u, cy + 4 * u, nsz, kInk);
            font.draw(themWord + " " + std::to_string(them[rr][c]), cx + 4 * u + isz + 2 * u, cy + 13.5f * u, nsz, {0.45f, 0.32f, 0.22f});
            if (cmp && rr == 1) font.draw("<- more!", cx + cw - 2 * u, cy + 4 * u, nsz, kGold);
        }
    }
}

const Color kInkC{0.24f, 0.15f, 0.10f}, kGoldC{1.0f, 0.80f, 0.32f}, kShareC{0.36f, 0.85f, 0.45f}, kHideC{0.95f, 0.38f, 0.32f};

void panel(VkContext& r, Box b, float u, bool parchment) {
    r.rect(b.x - 2 * u, b.y - 2 * u, b.w + 4 * u, b.h + 4 * u, kWoodDark, 5 * u);
    if (parchment) {
        r.rect(b.x, b.y, b.w, b.h, kParch, 4 * u);
        r.rect(b.x + 3 * u, b.y + 3 * u, b.w - 6 * u, b.h - 6 * u, {0.98f, 0.93f, 0.80f}, 3 * u);
    } else r.rect(b.x, b.y, b.w, b.h, kWood, 4 * u);
}

bool button(VkContext& r, Font& font, const InputState& in, Box b, const std::string& text, Color base, bool enabled) {
    bool hover = enabled && b.hit(in.mouseX, in.mouseY);
    float u = uiScale(r);
    Color c = enabled ? base : Color{0.6f, 0.58f, 0.55f};
    r.rect(b.x, b.y + 1.5f * u, b.w, b.h, {c.r * 0.55f, c.g * 0.55f, c.b * 0.55f}, 3 * u);
    r.rect(b.x, b.y - (hover ? 1 * u : 0), b.w, b.h, hover ? Color{std::min(1.0f, c.r * 1.12f), std::min(1.0f, c.g * 1.12f), std::min(1.0f, c.b * 1.12f)} : c, 3 * u);
    float size = std::min(8.0f * u, b.h * 0.55f);
    float tw = font.measure(text, size);
    if (tw > b.w - 6 * u) size *= (b.w - 6 * u) / tw, tw = font.measure(text, size);
    font.draw(text, b.x + (b.w - tw) * 0.5f, b.y + (b.h - size) * 0.5f - (hover ? 1 * u : 0), size, {0.15f, 0.09f, 0.05f});
    return enabled && in.clicked && b.hit(in.mouseX, in.mouseY);
}

void textCentered(Font& font, const std::string& text, float cx, float y, float size, Color c) {
    font.draw(text, cx - font.measure(text, size) * 0.5f, y, size, c);
}

void textWrapped(Font& font, const std::string& text, float x, float y, float size, float width, Color c) {
    for (auto& l : font.wrap(text, size, width)) { font.draw(l, x, y, size, c); y += font.lineHeight(size); }
}

void drawHud(VkContext& r, Font& font, const std::string& objective, const std::string& stats) {
    float u = uiScale(r), sz = 7.5f * u;
    if (!objective.empty()) {
        float w = font.measure(objective, sz) + 14 * u;
        r.rect(6 * u, 6 * u, w, sz + 8 * u, {0.08f, 0.06f, 0.05f, 0.6f}, 3 * u);
        r.rect(9 * u, 6 * u + (sz + 8 * u) * 0.5f - 2 * u, 4 * u, 4 * u, kGold, 2 * u, 2 * u);
        font.draw(objective, 16 * u, 10 * u, sz, kWhite);
    }
    if (!stats.empty()) {
        float w = font.measure(stats, sz) + 12 * u;
        r.rect(6 * u, 6 * u + sz + 12 * u, w, sz + 8 * u, {0.08f, 0.06f, 0.05f, 0.5f}, 3 * u);
        font.draw(stats, 12 * u, 10 * u + sz + 12 * u, sz, {1.0f, 0.88f, 0.55f});
    }
}

}  // namespace tw
