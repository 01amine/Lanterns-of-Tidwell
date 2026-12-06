#pragma once
#include <memory>
#include <string>

namespace tw {

// Music (streamed, looping, cross-faded on change) + fire-and-forget sound effects.
class Audio {
public:
    Audio();
    ~Audio();
    void music(const std::string& path);   // no-op if already playing
    void sfx(const std::string& path);
    void setMusicVolume(float v);
private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

}  // namespace tw
