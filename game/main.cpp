// Lanterns of Tidewell: a game about game theory.
#include "acts/act.hpp"
#include "assets.hpp"
#include "audio/audio.hpp"
#include "platform/window.hpp"
#include "render/font.hpp"
#include "render/vk_context.hpp"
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
    char* pref = SDL_GetPrefPath("Tidewell", "Lanterns");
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

const char* zoneMusic(Zone z) {
    switch (z) {
        case Zone::Village: return "33 - Calm Village.ogg";
        case Zone::Market: return "20 - Good Time.ogg";
        case Zone::Cliffs: return "13 - Mystical.ogg";
        case Zone::Reef: return "18 - Aquatic.ogg";
        case Zone::Hill: return "31 - Sunny.ogg";
        default: return "39 - Boat.ogg";
    }
}

// Small talk when nobody's mission is about this character.
std::string chatter(const std::string& id, int act) {
    if (id == "pip") return act <= 2 ? "Did you know the cat only comes out when everyone stops shouting?" : "You're the best keeper ever, Wren!";
    if (id == "marta") return "Bread's fresh. Honest folk pay honest prices, dear.";
    if (id == "bram") return "Calm sea today. Good for fishing, and for thinking.";
    if (id == "silas") return "Business is business, keeper. Nothing personal.";
    if (id == "fennick") return "Everything is a game if you look closely enough!";
    if (id == "odo") return "The fog teaches patience.";
    if (id == "rook") return "Arr. The sea keeps its own score.";
    if (id == "ysolde") return "I'm so proud of you, Wren.";
    if (id == "cat") return "Mrrrow.";
    if (id == "hen" || id == "chicken") return "Bawk!";
    return "Lovely day in Tidewell, isn't it?";
}

struct Journal {
    bool open = false;
    void draw(VkContext& r, Font& font, const InputState& in, const Progress& p, int act, const std::string& objective) {
        if (!open) return;
        float W = r.width(), H = r.height(), u = uiScale(r);
        r.rect(0, 0, W, H, {0.02f, 0.03f, 0.06f, 0.6f});
        float pw = std::min(W * 0.95f, 320 * u), ph = std::min(H * 0.94f, 200 * u);
        Box b{(W - pw) / 2, (H - ph) / 2, pw, ph};
        panel(r, b, u);
        textCentered(font, "Ysolde's Journal", W / 2, b.y + 5 * u, 12 * u, kInkC);
        float x = b.x + 10 * u, y = b.y + 22 * u;
        font.draw("Now: " + objective, x, y, 7 * u, {0.5f, 0.32f, 0.2f}); y += 12 * u;
        const char* acts[] = {"", "The Harbor", "The Market", "The Fog", "The Reef", "The Hill", "Pirate Cove", "Tidewell Evolves"};
        for (int a = 1; a <= kActs; ++a) {
            bool d = p.done[size_t(a)];
            std::string s = std::string(d ? "[x] " : (a == act ? "[>] " : "[ ] ")) + acts[a];
            font.draw(s, x, y, 7 * u, d ? kInkC : Color{0.55f, 0.5f, 0.45f});
            for (int k = 0; k < 3; ++k) r.rect(x + 95 * u + k * 8 * u, y + 1 * u, 6 * u, 6 * u, k < p.stars[size_t(a)] ? kGoldC : Color{0.8f, 0.74f, 0.62f}, 3 * u, k < p.stars[size_t(a)] ? 2 * u : 0);
            y += 11 * u;
        }
        font.draw("Shells: " + std::to_string(p.shells), x, y + 3 * u, 7 * u, kInkC);
        // Mastery map
        float mx = b.x + pw * 0.52f, my = b.y + 22 * u;
        font.draw("Mastery map", mx, my, 8 * u, kInkC); my += 13 * u;
        const std::pair<const char*, const char*> concepts[] = {
            {"dilemma", "Prisoner's dilemma"}, {"dominant", "Dominant strategy"}, {"repeated", "Repeated games"}, {"titfortat", "Tit-for-Tat"},
            {"noise", "Noise"}, {"forgiveness", "Forgiveness"}, {"commons", "Commons"}, {"rules", "Rules & fines"},
            {"coordination", "Coordination"}, {"nash", "Nash equilibrium"}, {"commitment", "Commitment"}, {"ultimatum", "Fairness"},
            {"backward", "Backward induction"}, {"mixed", "Mixed strategies"}, {"evolution", "Evolution"}};
        float rowH = std::min(10 * u, (ph - 45 * u) / 15.0f);
        for (auto& [k, label] : concepts) {
            auto it = p.mastery.find(k);
            int m = it == p.mastery.end() ? -1 : it->second;
            font.draw(label, mx, my, std::min(6.5f * u, rowH * 0.8f), m < 0 ? Color{0.65f, 0.6f, 0.55f} : kInkC);
            for (int s = 0; s < 3; ++s) r.rect(mx + 85 * u + s * 7 * u, my + 1 * u, 5 * u, 5 * u, s < m ? kGoldC : Color{0.8f, 0.74f, 0.62f}, 2.5f * u);
            my += rowH;
        }
        if (button(r, font, in, {b.x + pw - 60 * u, b.y + ph - 18 * u, 50 * u, 13 * u}, "Close (J)", {0.9f, 0.8f, 0.6f})) open = false;
    }
};

}  // namespace

int main() {
    try {
        Window window("Lanterns of Tidewell", 1280, 800);
        VkContext r(window.handle(), TW_SHADER_DIR);
        Assets assets; assets.load(r, TW_ASSET_DIR);
        Font font(r, assets.fontPath(), 48.0f);
        Audio audio;
        World world;
        Dialogue dlg; PageView pages; TallyBoard board; Journal journal;
        Progress prog;
        std::string savePath = prefPath("save.txt"), tpath = prefPath("telemetry.jsonl");
        std::printf("telemetry: %s\nsave: %s\n", tpath.c_str(), savePath.c_str());
        std::ofstream telemetry(tpath, std::ios::app);
        bool hasSave = Progress{}.load(savePath);

        Ctx ctx{world, dlg, pages, board, prog, assets, audio, telemetry, {}};
        ctx.save = [&] {
            prog.zone = world.zone; prog.x = world.actors[0].x; prog.y = world.actors[0].y;
            prog.save(savePath);
        };
        std::vector<std::unique_ptr<Act>> acts;
        acts.push_back(makeAct1(ctx)); acts.push_back(makeAct2(ctx)); acts.push_back(makeAct3(ctx)); acts.push_back(makeAct4(ctx));
        acts.push_back(makeAct5(ctx)); acts.push_back(makeAct6(ctx)); acts.push_back(makeAct7(ctx));
        auto active = [&]() -> Act* { int a = prog.currentAct(); return a <= kActs ? acts[size_t(a - 1)].get() : nullptr; };
        auto music = [&](Zone z) { audio.music(assets.root + kNinja + "/Audio/Musics/" + zoneMusic(z)); };

        auto enterZone = [&](Zone z, float x, float y) {
            world.load(assets, z, prog);
            if (x >= 0) { world.actors[0].x = x; world.actors[0].y = y; }
            if (prog.has("ysolde_home") && z == Zone::Village && !world.find("ysolde")) world.addActor("ysolde", "Grandma Ysolde", "OldWoman", 16, 13, Dir::Right);
            music(z);
            ctx.log(std::string("\"event\":\"zone\",\"zone\":\"") + zoneName(z) + "\"");
        };

        bool title = true;
        auto newGame = [&] {
            prog = Progress{};
            enterZone(Zone::Village, -1, -1);
            pages.show({"Tidewell", "a page from Grandma Ysolde's journal",
                        "Our lanterns don't burn on oil. They burn on trust.\n\nWhen people stop trusting each other, the lights go out, one by one.\n\n"
                        "If you're reading this, Wren, I'm gone, and the lanterns need a new keeper.", "", -1, false},
                       [&] { pages.show({"Keeper's duty", "", "Talk to the villagers. Help them settle their quarrels. Every quarrel is a little game.\n\n"
                                                              "Watch what happens when they play. The lantern will light itself when the village understands.",
                                         "", -1, false}, nullptr); });
            ctx.save();
        };
        enterZone(Zone::Village, -1, -1);

        // Debug: TW_DEBUG_SCENE=village|market|cliffs|reef|hill|cove (unlocks earlier acts), TW_PRINT_WINDOW_ID=1.
        if (const char* scene = std::getenv("TW_DEBUG_SCENE")) {
            std::string s = scene;
            const char* names[] = {"village", "market", "cliffs", "reef", "hill", "cove"};
            for (int z = 0; z < 6; ++z) if (s == names[z]) {
                prog = Progress{};
                for (int a = 1; a <= z; ++a) prog.done[size_t(a)] = true;
                enterZone(Zone(z), -1, -1);
            }
            if (s == "epilogue") { prog = Progress{}; for (int a = 1; a <= 6; ++a) prog.done[size_t(a)] = true; prog.flags.insert("ysolde_home"); enterZone(Zone::Village, -1, -1); }
            title = false;
        }
#ifdef __APPLE__
        if (std::getenv("TW_PRINT_WINDOW_ID")) {
            void* nsw = SDL_GetPointerProperty(SDL_GetWindowProperties(window.handle()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
            long num = ((long (*)(void*, SEL))objc_msgSend)(nsw, sel_registerName("windowNumber"));
            std::printf("window-id %ld\n", num); std::fflush(stdout);
        }
#endif

        Camera cam;
        InputState in;
        float walkTx = -1, walkTy = -1, fade = 0, safeX = 0, safeY = 0, autosave = 0;
        int fadeDir = 0;
        const Exit* pending = nullptr;
        Exit pendingExit{};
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
                world.draw(r, assets, cam, t, "");
                world.drawLights(r, cam, t);
                float W = r.width(), H = r.height(), u = uiScale(r);
                r.rect(0, 0, W, H, {0.02f, 0.03f, 0.08f, 0.35f});
                textCentered(font, "Lanterns of Tidewell", W / 2 + 2 * u, H * 0.22f + 2 * u, 24 * u, {0.1f, 0.06f, 0.03f});
                textCentered(font, "Lanterns of Tidewell", W / 2, H * 0.22f, 24 * u, kGoldC);
                textCentered(font, "a little island where trust is the light", W / 2, H * 0.22f + 30 * u, 8 * u, {0.95f, 0.9f, 0.8f});
                float bw = 110 * u, bh = 20 * u, by = H * 0.55f;
                if (hasSave && button(r, font, in, {W / 2 - bw / 2, by, bw, bh}, "Continue", kGoldC)) {
                    prog.load(savePath);
                    enterZone(prog.zone, prog.x, prog.y);
                    title = false;
                }
                if (button(r, font, in, {W / 2 - bw / 2, by + (hasSave ? 26 * u : 0), bw, bh}, "New game", hasSave ? Color{0.9f, 0.8f, 0.6f} : kGoldC) ||
                    (!hasSave && in.interact)) {
                    newGame();
                    title = false;
                }
                r.endFrame();
                continue;
            }

            Act* act = active();
            Actor& me = world.actors[0];
            bool modal = act && act->modal();
            bool ui = pages.active() || dlg.active() || modal || journal.open || fadeDir != 0;
            if (in.journal && !pages.active() && !dlg.active() && !modal) journal.open = !journal.open;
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
                    float speed = 72.0f * dt, ox = me.x, oy = me.y;
                    world.moveActor(me, mx * speed, my * speed);
                    if (std::abs(mx) > std::abs(my)) me.dir = mx > 0 ? Dir::Right : Dir::Left;
                    else me.dir = my > 0 ? Dir::Down : Dir::Up;
                    me.anim += dt;
                    if (walkTx >= 0 && std::hypot(me.x - ox, me.y - oy) < 0.01f) walkTx = -1;
                }
                if (in.interact) talkNow = nearbyNpc(world);
                if (!talkNow.empty()) {
                    Actor* a = world.find(talkNow);
                    if (a) {   // face each other
                        float dx = me.x - a->x, dy = me.y - a->y;
                        if (!a->animal) a->dir = std::abs(dx) > std::abs(dy) ? (dx > 0 ? Dir::Right : Dir::Left) : (dy > 0 ? Dir::Down : Dir::Up);
                    }
                    if (!(act && act->talk(talkNow)) && a) dlg.say(a->name, a->animal ? "" : a->sheet, chatter(talkNow, prog.currentAct()));
                }
                // exits
                if (const Exit* ex = world.exitAt(me.x, me.y)) {
                    if (ex->needAct > 0 && !prog.done[size_t(ex->needAct)]) {
                        Actor* g = world.find(ex->lockedBy);
                        dlg.say(g ? g->name : "", g ? g->sheet : "", ex->lockedMsg);
                        me.x = safeX; me.y = safeY; walkTx = -1;
                    } else { pendingExit = *ex; pending = &pendingExit; fadeDir = 1; walkTx = -1; }
                } else { safeX = me.x; safeY = me.y; }
            }
            if (ui) me.moving = false;
            if (fadeDir != 0) {
                fade += fadeDir * dt * 3;
                if (fadeDir > 0 && fade >= 1 && pending) {
                    fade = 1; fadeDir = -1;
                    enterZone(pending->to, pending->sx * kTile + kTile / 2, pending->sy * kTile + kTile / 2);
                    safeX = world.actors[0].x; safeY = world.actors[0].y;
                    pending = nullptr;
                    cam.x = -1;   // snap
                    if (Act* a = active(); a && a->zone() == world.zone) a->onEnter();
                    ctx.save();
                } else if (fadeDir < 0 && fade <= 0) { fade = 0; fadeDir = 0; }
            }
            world.update(dt, t);
            if (act) act->update(dt);
            if ((autosave += dt) > 20 && !ui) { autosave = 0; ctx.save(); }

            Actor& me2 = world.actors[0];
            float fx = me2.x, fy = me2.y;
            float vw = r.width() / cam.zoom, vh = r.height() / cam.zoom;
            if (act && act->focus(fx, fy)) { fx += vw * 0.12f; fy += vh * 0.06f; }
            float tx = std::clamp(fx - vw * 0.5f, 0.0f, std::max(0.0f, world.cols * kTile - vw));
            float ty = std::clamp(fy - vh * 0.5f, 0.0f, std::max(0.0f, world.rows * kTile - vh));
            if (cam.x < 0) { cam.x = tx; cam.y = ty; }
            cam.x += (tx - cam.x) * std::min(1.0f, dt * 6); cam.y += (ty - cam.y) * std::min(1.0f, dt * 6);

            std::string near = ui ? "" : nearbyNpc(world);
            world.draw(r, assets, cam, t, near);
            world.drawLights(r, cam, t);
            board.draw(r, font, assets, t);
            std::string obj = act ? act->objective() : "Every lantern burns. Explore Tidewell!";
            if (!pages.active() && !modal) drawHud(r, font, std::string(zoneName(world.zone)) + "  |  " + obj, act ? act->stats() : "");
            if (act) act->drawUI(r, font, in, t);
            journal.draw(r, font, in, prog, prog.currentAct(), obj);
            dlg.draw(r, font, assets, in);
            pages.draw(r, font, t);
            if (fade > 0) r.rect(0, 0, r.width(), r.height(), {0, 0, 0, std::min(1.0f, fade)});
            r.endFrame();
        }
        ctx.save();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    }
    return 0;
}
