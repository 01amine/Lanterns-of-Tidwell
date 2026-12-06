// Lanterns of Tidewell: a game about game theory.
#include "assets.hpp"
#include "platform/window.hpp"
#include "render/font.hpp"
#include "render/vk_context.hpp"
#include "story.hpp"
#include "ui.hpp"
#include "world.hpp"
#include <cmath>
#include <cstdio>
#include <exception>
#include <cstdlib>
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#endif

using namespace tw;

namespace {

std::string telemetryPath() {
    char* pref = SDL_GetPrefPath("Tidewell", "Lanterns");
    std::string p = pref ? std::string(pref) + "telemetry.jsonl" : "telemetry.jsonl";
    SDL_free(pref);
    return p;
}

// Nearest NPC you can talk to, within reach of the player.
std::string nearbyNpc(World& w) {
    Actor& me = w.actors[0];
    std::string best; float bestD = 26.0f;
    for (auto& a : w.actors) {
        if (!a.talkable) continue;
        float d = std::hypot(a.x - me.x, a.y - me.y);
        if (d < bestD) { bestD = d; best = a.id; }
    }
    return best;
}

}  // namespace

int main() {
    try {
        Window window("Lanterns of Tidewell", 1280, 800);
        VkContext r(window.handle(), TW_SHADER_DIR);
        Assets assets; assets.load(r, TW_ASSET_DIR);
        Font font(r, assets.fontPath(), 48.0f);
        World world; world.build(assets);
        Dialogue dlg; PageView pages; TallyBoard board;
        std::string tpath = telemetryPath();
        std::printf("telemetry: %s\n", tpath.c_str());
        Story story(world, dlg, pages, board, tpath);
        story.start();
        // Debug helpers (no input injection needed for screenshots):
        //   TW_DEBUG_SCENE=roam|net  jumps past the intro;  TW_PRINT_WINDOW_ID=1 prints the macOS window id.
        if (const char* scene = std::getenv("TW_DEBUG_SCENE")) {
            pages = PageView{};
            story.debugJump(scene);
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
        float walkTx = -1, walkTy = -1;   // tap-to-walk target
        std::string talkTarget;
        uint64_t start = SDL_GetTicks(), last = start;
        while (!in.quit) {
            window.poll(in);
            if (in.resized) r.onResize();
            uint64_t now = SDL_GetTicks();
            float dt = std::min(0.05f, (now - last) / 1000.0f), t = (now - start) / 1000.0f;
            last = now;

            // camera zoom: show roughly 22x14 tiles whatever the screen
            cam.zoom = std::max(1.0f, std::floor(std::min(r.width() / (26 * kTile), r.height() / (16 * kTile)) + 0.5f));

            Actor& me = world.actors[0];
            bool ui = pages.active() || dlg.active();
            if (pages.active()) pages.update(dt, in);
            else if (dlg.active()) dlg.update(dt, in, r, font, assets);
            else {
                // movement: keyboard, or tap/click to walk (and tap an NPC to talk)
                float mx = float(in.right) - float(in.left), my = float(in.down) - float(in.up);
                if (in.clicked) {
                    float wx = in.mouseX / cam.zoom + cam.x, wy = in.mouseY / cam.zoom + cam.y;
                    walkTx = wx; walkTy = wy; talkTarget.clear();
                    for (auto& a : world.actors)
                        if (a.talkable && std::abs(wx - a.x) < 10 && wy > a.y - 18 && wy < a.y + 4) talkTarget = a.id;
                }
                if (mx != 0 || my != 0) { walkTx = -1; talkTarget.clear(); }
                else if (walkTx >= 0) {
                    float dx = walkTx - me.x, dy = walkTy - me.y, d = std::hypot(dx, dy);
                    if (d > 2 && (talkTarget.empty() || d > 18)) { mx = dx / d; my = dy / d; }
                    else walkTx = -1;
                }
                if (!talkTarget.empty() && std::hypot(world.find(talkTarget)->x - me.x, world.find(talkTarget)->y - me.y) < 22) {
                    story.talkTo(talkTarget); talkTarget.clear(); walkTx = -1;
                }
                float len = std::hypot(mx, my);
                me.moving = len > 0;
                if (me.moving) {
                    mx /= len; my /= len;
                    float speed = 72.0f * dt;
                    float ox = me.x, oy = me.y;
                    world.moveActor(me, mx * speed, my * speed);
                    if (std::abs(mx) > std::abs(my)) me.dir = mx > 0 ? Dir::Right : Dir::Left;
                    else me.dir = my > 0 ? Dir::Down : Dir::Up;
                    me.anim += dt;
                    if (walkTx >= 0 && std::hypot(me.x - ox, me.y - oy) < 0.01f) walkTx = -1;   // blocked
                }
                if (in.interact) { std::string id = nearbyNpc(world); if (!id.empty()) story.talkTo(id); }
            }
            if (ui) me.moving = false;
            story.update(dt);

            // camera follows the player (or frames the pier during the net game)
            float fx = me.x, fy = me.y;
            float vw0 = r.width() / cam.zoom, vh0 = r.height() / cam.zoom;
            // keep the pier's end in the upper half so the dialogue box never hides Bram and Silas
            if (story.focusPier()) { fx = (world.pierCol + 1.5f) * kTile + vw0 * 0.12f; fy = world.pierEndRow * kTile + vh0 * 0.06f; }
            (void)vh0;
            float vw = r.width() / cam.zoom, vh = r.height() / cam.zoom;
            float tx = std::clamp(fx - vw * 0.5f, 0.0f, std::max(0.0f, world.cols * kTile - vw));
            float ty = std::clamp(fy - vh * 0.5f, 0.0f, std::max(0.0f, world.rows * kTile - vh));
            cam.x += (tx - cam.x) * std::min(1.0f, dt * 6); cam.y += (ty - cam.y) * std::min(1.0f, dt * 6);

            if (!r.beginFrame({0.05f, 0.08f, 0.12f})) { SDL_Delay(16); continue; }
            std::string near = ui ? "" : nearbyNpc(world);
            world.draw(r, assets, cam, t, near);
            board.draw(r, font, assets, t);
            if (!pages.active()) drawHud(r, font, story.objective(), story.stats());
            dlg.draw(r, font, assets, in);
            pages.draw(r, font, t);
            r.endFrame();
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "fatal: %s\n", e.what());
        return 1;
    }
    return 0;
}
