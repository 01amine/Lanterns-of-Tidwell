#pragma once
#include <SDL3/SDL.h>
#include <string>

namespace tw {

struct InputState {
    float mouseX = 0, mouseY = 0;  // in drawable pixels
    bool clicked = false;          // pressed this frame (mouse or touch)
    bool up = false, down = false, left = false, right = false;   // held (WASD / arrows)
    bool journal = false;          // J / Tab pressed this frame
    bool interact = false;         // E / Space / Enter pressed this frame
    bool navUp = false, navDown = false;                          // pressed this frame
    int number = 0;                // 1..9 pressed this frame
    bool quit = false;
    bool resized = false;
};

class Window {
public:
    Window(const std::string& title, int w, int h);
    ~Window();
    void poll(InputState& in);
    void drawableSize(int& w, int& h) const;
    void setTitle(const std::string& t);
    SDL_Window* handle() const { return win_; }
private:
    SDL_Window* win_ = nullptr;
};

}  // namespace tw
