#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#include "miniaudio.h"
#undef STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#include "audio/audio.hpp"
#include <cstdio>

namespace tw {

struct Audio::Impl {
    ma_engine engine{};
    bool ok = false;
    ma_sound music{};
    bool hasMusic = false;
    std::string current;
};

Audio::Audio() : p_(std::make_unique<Impl>()) {
    p_->ok = ma_engine_init(nullptr, &p_->engine) == MA_SUCCESS;
    if (!p_->ok) std::fprintf(stderr, "audio: no output device, continuing silently\n");
}

Audio::~Audio() {
    if (p_->hasMusic) ma_sound_uninit(&p_->music);
    if (p_->ok) ma_engine_uninit(&p_->engine);
}

void Audio::music(const std::string& path) {
    if (!p_->ok || path == p_->current) return;
    if (p_->hasMusic) { ma_sound_uninit(&p_->music); p_->hasMusic = false; }
    p_->current = path;
    if (ma_sound_init_from_file(&p_->engine, path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, &p_->music) != MA_SUCCESS) return;
    ma_sound_set_looping(&p_->music, MA_TRUE);
    ma_sound_set_volume(&p_->music, 0.45f);
    ma_sound_set_fade_in_milliseconds(&p_->music, 0.0f, 0.45f, 1200);
    ma_sound_start(&p_->music);
    p_->hasMusic = true;
}

void Audio::sfx(const std::string& path) {
    if (p_->ok) ma_engine_play_sound(&p_->engine, path.c_str(), nullptr);
}

void Audio::setMusicVolume(float v) { if (p_->hasMusic) ma_sound_set_volume(&p_->music, v); }

}  // namespace tw
