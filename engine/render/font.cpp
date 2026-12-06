#include "render/font.hpp"
#include "stb_truetype.h"
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace tw {
namespace {
// Decode one UTF-8 codepoint (enough for Latin-1).
unsigned nextCodepoint(const std::string& s, size_t& i) {
    unsigned char c = s[i++];
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0 && i < s.size()) return ((c & 0x1F) << 6) | (s[i++] & 0x3F);
    while (i < s.size() && (s[i] & 0xC0) == 0x80) ++i;   // skip unsupported sequences
    return '?';
}
}  // namespace

Font::Font(VkContext& r, const std::string& path, float bakePx) : r_(r), bakePx_(bakePx) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open font " + path);
    std::vector<unsigned char> ttf((std::istreambuf_iterator<char>(f)), {});
    std::vector<unsigned char> mono(size_t(atlasW_) * atlasH_);
    std::vector<stbtt_bakedchar> baked(224);
    if (stbtt_BakeFontBitmap(ttf.data(), 0, bakePx, mono.data(), atlasW_, atlasH_, 32, 224, baked.data()) <= 0)
        throw std::runtime_error("font atlas too small");
    stbtt_fontinfo info; stbtt_InitFont(&info, ttf.data(), 0);
    int asc, desc, gap; stbtt_GetFontVMetrics(&info, &asc, &desc, &gap);
    ascent_ = asc * stbtt_ScaleForPixelHeight(&info, bakePx);
    std::vector<unsigned char> rgba(mono.size() * 4);
    for (size_t i = 0; i < mono.size(); ++i) {
        unsigned char a = mono[i] > 100 ? 255 : 0;   // hard edges keep the pixel look
        rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = a;
    }
    atlas_ = r_.createTexture(rgba.data(), atlasW_, atlasH_);
    for (auto& b : baked) glyphs_.push_back({float(b.x0), float(b.y0), float(b.x1), float(b.y1), b.xoff, b.yoff, b.xadvance + bakePx * 0.03f});
}

float Font::draw(const std::string& text, float x, float y, float size, Color c) {
    float s = size / bakePx_, cx = x, base = y + ascent_ * s;
    for (size_t i = 0; i < text.size();) {
        unsigned cp = nextCodepoint(text, i);
        if (cp < 32 || cp > 255) cp = '?';
        const Glyph& g = glyphs_[cp - 32];
        float w = g.x1 - g.x0, h = g.y1 - g.y0;
        if (w > 0 && h > 0)
            r_.sprite(atlas_, {g.x0, g.y0, w, h}, std::floor(cx + g.xoff * s), std::floor(base + g.yoff * s), w * s, h * s, c);
        cx += g.xadvance * s;
    }
    return cx - x;
}

float Font::measure(const std::string& text, float size) const {
    float s = size / bakePx_, w = 0;
    for (size_t i = 0; i < text.size();) {
        unsigned cp = nextCodepoint(text, i);
        if (cp < 32 || cp > 255) cp = '?';
        w += glyphs_[cp - 32].xadvance * s;
    }
    return w;
}

std::vector<std::string> Font::wrap(const std::string& text, float size, float maxWidth) const {
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(trial, size) > maxWidth) { lines.push_back(line); line = word; }
        else line = trial;
        word.clear();
    };
    for (char ch : text) {
        if (ch == ' ') flushWord();
        else if (ch == '\n') { flushWord(); lines.push_back(line); line.clear(); }
        else word += ch;
    }
    flushWord();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

}  // namespace tw
