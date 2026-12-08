// Tidewell: Last Tide. Survive three disasters, find the saboteur, learn game theory.
#include "assets.hpp"
#include "audio/audio.hpp"
#include "platform/window.hpp"
#include "render/font.hpp"
#include "render/vk_context.hpp"
#include "survival/match.hpp"
#include "ui.hpp"
#include "world.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#endif

using namespace tw;

namespace {

std::string prefPath(const char* file) {
    char* pref = SDL_GetPrefPath("Tidewell", "LastTide");
    std::string p = pref ? std::string(pref) + file : file;
    SDL_free(pref);
    return p;
}

std::string nearbyNpc(World& w) {
    Actor& me = w.actors[0];
    std::string best; float bestD = 26.0f;
    for (size_t i = 1; i < w.actors.size(); ++i) {
        auto& a = w.actors[i];
        if (!a.talkable) continue;
        float d = std::hypot(a.x - me.x, a.y - me.y);
        if (d < bestD) { bestD = d; best = a.id; }
    }
    return best;
}

// Records and the concepts you've shown you understand (J / Tab).
struct Records {
    bool open = false;
    void draw(VkContext& r, Font& font, const InputState& in, const Progress& p) {
        if (!open) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.6f});
        float pw = std::min(W * 0.95f, 300 * u), ph = std::min(H * 0.94f, 180 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "Keeper's Records", W / 2, b.y + 5 * u, 12 * u, kInkC);
        float x = b.x + 12 * u, y = b.y + 26 * u;
        font.draw("Runs played: " + std::to_string(p.runs), x, y, 7 * u, kInkC); y += 11 * u;
        font.draw("Victories: " + std::to_string(p.wins), x, y, 7 * u, kInkC); y += 11 * u;
        font.draw("Best score: " + std::to_string(p.best), x, y, 7 * u, kInkC);
        float mx = b.x + pw * 0.45f, my = b.y + 26 * u;
        font.draw("Mastery map", mx, my, 8 * u, kInkC); my += 13 * u;
        const std::pair<const char*, const char*> concepts[] = {
            {"dilemma", "Prisoner's dilemma"}, {"dominant", "Dominant strategy"}, {"publicgoods", "Public goods"},
            {"coordination", "Coordination"}, {"nash", "Nash equilibrium"}, {"bayes", "Bayes' rule"},
            {"probability", "Probability"}, {"ev", "Expected value"}, {"mixed", "Mixed strategies"}};
        for (auto& [k, label] : concepts) {
            auto it = p.mastery.find(k);
            int m = it == p.mastery.end() ? -1 : it->second;
            font.draw(label, mx, my, 6.5f * u, m < 0 ? Color{0.65f, 0.6f, 0.55f} : kInkC);
            for (int s = 0; s < 3; ++s) r.rect(mx + 90 * u + s * 8 * u, my + 1 * u, 6 * u, 6 * u, s < m ? kGoldC : Color{0.8f, 0.74f, 0.62f}, 3 * u);
            my += 11 * u;
        }
        if (button(r, font, in, {b.x + pw - 60 * u, b.y + ph - 18 * u, 50 * u, 13 * u}, "Close (J)", {0.9f, 0.8f, 0.6f})) open = false;
    }
};

void howToPlay(PageView& pages) {
    pages.show({"How to play", "Last Tide",
                "A storm, a flood and a tsunami are coming to Tidewell. Each round lasts about 2 minutes:\n\n"
                "1. TASKS: run between glowing stations and press E. Red stations were sabotaged: repair them.\n"
                "2. SHELTER: secretly give rations to the shared store. A payoff matrix shows the temptation.\n"
                "3. MEETING: vote out who you think the saboteur is. The suspicion panel shows the probabilities.\n"
                "4. THE WAVE: a random strength from the forecast. If your defense is high enough, it holds.",
                "", -1, false});
    pages.show({"The villagers are strategies", "",
                "Bram copies what the village did. Silas never gives. Pip trusts everyone. Marta never forgives. "
                "Fennick tests, then follows the numbers. Old Odo forgives one mistake.\n\n"
                "Learn how each one reacts, because one of them (or you!) is the saboteur.",
                "J / Tab: records and mastery map", -1, false});
}

}  // namespace

int main() {
    try {
        Window window("Tidewell: Last Tide", 1280, 800);
        VkContext r(window.handle(), TW_SHADER_DIR);
        Assets assets; assets.load(r, TW_ASSET_DIR);
        Font font(r, assets.fontPath(), 48.0f);
        Audio audio;
        World world;
        Dialogue dlg; PageView pages; Records records;
        Progress prog;
        std::string savePath = prefPath("records.txt"), tpath = prefPath("telemetry.jsonl");
        std::printf("telemetry: %s\nsave: %s\n", tpath.c_str(), savePath.c_str());
        std::ofstream telemetry(tpath, std::ios::app);
        prog.load(savePath);

        Ctx ctx{world, dlg, pages, prog, assets, audio, telemetry, {}};
        ctx.save = [&] { prog.save(savePath); };
        Match match(ctx);

        auto toTitle = [&] {
            world.load(assets, Zone::Village, prog);
            world.tint = {0.1f, 0.12f, 0.25f, 0.25f};
            ctx.music("33 - Calm Village.ogg");
        };
        toTitle();
        bool title = true;

        // Debug: TW_DEBUG_ROLE=crew|saboteur starts a run at once; TW_TASK_TIME=seconds shortens the task phase.
        Match::Options opts;
        if (const char* t = std::getenv("TW_TASK_TIME")) opts.taskTime = float(std::atof(t));
        auto play = [&](int role) {
            Match::Options o = opts; o.role = role;
            dlg.clear();
            match.start(o);
            title = false;
        };
        if (const char* role = std::getenv("TW_DEBUG_ROLE")) play(std::string(role) == "saboteur" ? 1 : 0);
#ifdef __APPLE__
        if (std::getenv("TW_PRINT_WINDOW_ID")) {
            void* nsw = SDL_GetPointerProperty(SDL_GetWindowProperties(window.handle()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
            long num = ((long (*)(void*, SEL))objc_msgSend)(nsw, sel_registerName("windowNumber"));
            std::printf("window-id %ld\n", num); std::fflush(stdout);
        }
#endif

        Camera cam;
        InputState in;
        float walkTx = -1, walkTy = -1;
        std::string talkTarget;
        uint64_t start = SDL_GetTicks(), last = start;
        while (!in.quit) {
            window.poll(in);
            if (in.resized) r.onResize();
            uint64_t now = SDL_GetTicks();
            float dt = std::min(0.05f, (now - last) / 1000.0f), t = (now - start) / 1000.0f;
            last = now;
            cam.zoom = std::max(1.0f, std::floor(std::min(r.width() / (26 * kTile), r.height() / (16 * kTile)) + 0.5f));
            if (!r.beginFrame({0.05f, 0.08f, 0.12f})) { SDL_Delay(16); continue; }

            if (title) {
                world.update(dt, t);
                cam.x = std::max(0.0f, (world.pierCol + 1) * kTile - r.width() / cam.zoom / 2 + std::sin(t * 0.1f) * 40);
                cam.y = std::max(0.0f, (world.seaRow - 4) * kTile - r.height() / cam.zoom / 2);
                world.flood = 0.6f + 0.4f * std::sin(t * 0.7f);
                world.draw(r, assets, cam, t, "");
                world.drawLights(r, cam, t);
                float W = r.width(), H = r.height(), u = uiScale(r);
                r.rect(0, 0, W, H, {0.02f, 0.03f, 0.08f, 0.35f});
                bool ui = pages.active() || records.open;
                if (pages.active()) pages.update(dt, in);
                textCentered(font, "LAST TIDE", W / 2 + 2 * u, H * 0.18f + 2 * u, 28 * u, {0.1f, 0.06f, 0.03f});
                textCentered(font, "LAST TIDE", W / 2, H * 0.18f, 28 * u, kGoldC);
                textCentered(font, "a Tidewell survival game: 3 disasters, 1 saboteur, and the game theory to survive", W / 2, H * 0.18f + 34 * u, 7 * u, {0.95f, 0.9f, 0.8f});
                float bw = 120 * u, bh = 20 * u, by = H * 0.5f;
                const InputState none{};
                const InputState& bi = ui ? none : in;
                if (button(r, font, bi, {W / 2 - bw / 2, by, bw, bh}, "Play", kGoldC) || (!ui && in.interact)) play(-1);
                if (button(r, font, bi, {W / 2 - bw / 2, by + 26 * u, bw, bh}, "How to play", {0.9f, 0.8f, 0.6f})) howToPlay(pages);
                if (button(r, font, bi, {W / 2 - bw / 2, by + 52 * u, bw, bh}, "Records", {0.9f, 0.8f, 0.6f}) || (!pages.active() && in.journal)) records.open = !records.open;
                if (prog.runs > 0) textCentered(font, "Runs " + std::to_string(prog.runs) + "   Wins " + std::to_string(prog.wins) + "   Best " + std::to_string(prog.best),
                                                W / 2, by + 80 * u, 7 * u, {0.95f, 0.9f, 0.8f});
                records.draw(r, font, in, prog);
                pages.draw(r, font, t);
                r.endFrame();
                continue;
            }

            Actor& me = world.actors[0];
            bool modal = match.modal();
            bool busy = pages.active() || dlg.active();
            bool ui = busy || modal || records.open;
            if (in.journal && !busy && !modal) records.open = !records.open;
            if (pages.active()) pages.update(dt, in);
            else if (dlg.active()) dlg.update(dt, in, r, font, assets);
            else if (!ui) {
                float mx = float(in.right) - float(in.left), my = float(in.down) - float(in.up);
                if (in.clicked) {
                    float wx = in.mouseX / cam.zoom + cam.x, wy = in.mouseY / cam.zoom + cam.y;
                    walkTx = wx; walkTy = wy; talkTarget.clear();
                    for (auto& a : world.actors)
                        if (a.talkable && &a != &me && std::abs(wx - a.x) < 10 && wy > a.y - 18 && wy < a.y + 4) talkTarget = a.id;
                }
                if (mx != 0 || my != 0) { walkTx = -1; talkTarget.clear(); }
                else if (walkTx >= 0) {
                    float dx = walkTx - me.x, dy = walkTy - me.y, d = std::hypot(dx, dy);
                    if (d > 2 && (talkTarget.empty() || d > 18)) { mx = dx / d; my = dy / d; }
                    else walkTx = -1;
                }
                std::string talkNow;
                if (!talkTarget.empty()) {
                    Actor* tgt = world.find(talkTarget);
                    if (!tgt) talkTarget.clear();
                    else if (std::hypot(tgt->x - me.x, tgt->y - me.y) < 22) { talkNow = talkTarget; talkTarget.clear(); walkTx = -1; }
                }
                float len = std::hypot(mx, my);
                me.moving = len > 0;
                if (me.moving) {
                    mx /= len; my /= len;
                    float speed = 80.0f * dt, ox = me.x, oy = me.y;
                    world.moveActor(me, mx * speed, my * speed);
                    if (std::abs(mx) > std::abs(my)) me.dir = mx > 0 ? Dir::Right : Dir::Left;
                    else me.dir = my > 0 ? Dir::Down : Dir::Up;
                    me.anim += dt;
                    if (walkTx >= 0 && std::hypot(me.x - ox, me.y - oy) < 0.01f) walkTx = -1;
                }
                if (in.interact && !match.interact()) talkNow = nearbyNpc(world);
                if (!talkNow.empty()) {
                    Actor* a = world.find(talkNow);
                    if (a && !a->animal) {
                        float dx = me.x - a->x, dy = me.y - a->y;
                        a->dir = std::abs(dx) > std::abs(dy) ? (dx > 0 ? Dir::Right : Dir::Left) : (dy > 0 ? Dir::Down : Dir::Up);
                    }
                    if (!match.talk(talkNow) && a) dlg.say(a->name, "", a->id == "cat" ? "Mrrrow." : "...");
                }
            }
            if (ui) me.moving = false;
            world.update(dt, t);
            match.update(dt, in, busy || records.open);

            float vw = r.width() / cam.zoom, vh = r.height() / cam.zoom;
            float tx = std::clamp(me.x - vw * 0.5f, 0.0f, std::max(0.0f, world.cols * kTile - vw));
            float ty = std::clamp(me.y - vh * 0.5f, 0.0f, std::max(0.0f, world.rows * kTile - vh));
            cam.x += (tx - cam.x) * std::min(1.0f, dt * 6); cam.y += (ty - cam.y) * std::min(1.0f, dt * 6);

            world.draw(r, assets, cam, t, ui ? "" : nearbyNpc(world));
            world.drawLights(r, cam, t);
            match.drawWorld(r, font, cam, t);
            match.drawUI(r, font, in, t);
            records.draw(r, font, in, prog);
            dlg.draw(r, font, assets, in);
            pages.draw(r, font, t);
            r.endFrame();

            if (match.over() && !pages.active() && !dlg.active()) { title = true; toTitle(); }
        }
        ctx.save();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    }
    return 0;
}
