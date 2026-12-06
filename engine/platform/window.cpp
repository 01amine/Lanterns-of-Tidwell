#include "platform/window.hpp"
#include <stdexcept>

namespace tw {
void pollHeld(InputState& in);

Window::Window(const std::string& title, int w, int h) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS))
        throw std::runtime_error(std::string("SDL_Init: ") + SDL_GetError());
    win_ = SDL_CreateWindow(title.c_str(), w, h,
                            SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!win_) throw std::runtime_error(std::string("SDL_CreateWindow: ") + SDL_GetError());
}

Window::~Window() {
    if (win_) SDL_DestroyWindow(win_);
    SDL_Quit();
}

void Window::poll(InputState& in) {
    in.clicked = false;
    in.resized = false;
    in.journal = in.interact = in.navUp = in.navDown = false;
    in.number = 0;
    float scale = SDL_GetWindowPixelDensity(win_);
    int pw, ph; drawableSize(pw, ph);
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT: in.quit = true; break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: in.resized = true; break;
        case SDL_EVENT_MOUSE_MOTION: in.mouseX = e.motion.x * scale; in.mouseY = e.motion.y * scale; break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            in.mouseX = e.button.x * scale; in.mouseY = e.button.y * scale; in.clicked = true; break;
        case SDL_EVENT_FINGER_DOWN:  // touch uses normalized coords
            in.mouseX = e.tfinger.x * pw; in.mouseY = e.tfinger.y * ph; in.clicked = true; break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat) break;
            if (e.key.key == SDLK_ESCAPE) in.quit = true;
            if (e.key.key == SDLK_J || e.key.key == SDLK_TAB) in.journal = true;
            if (e.key.key == SDLK_E || e.key.key == SDLK_SPACE || e.key.key == SDLK_RETURN) in.interact = true;
            if (e.key.key == SDLK_UP || e.key.key == SDLK_W) in.navUp = true;
            if (e.key.key == SDLK_DOWN || e.key.key == SDLK_S) in.navDown = true;
            if (e.key.key >= SDLK_1 && e.key.key <= SDLK_9) in.number = int(e.key.key - SDLK_1) + 1;
            break;
        default: break;
        }
    }
    pollHeld(in);
}

void pollHeld(InputState& in) {
    const bool* k = SDL_GetKeyboardState(nullptr);
    in.up = k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP];
    in.down = k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN];
    in.left = k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT];
    in.right = k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT];
}

void Window::drawableSize(int& w, int& h) const { SDL_GetWindowSizeInPixels(win_, &w, &h); }
void Window::setTitle(const std::string& t) { SDL_SetWindowTitle(win_, t.c_str()); }

}  // namespace tw
