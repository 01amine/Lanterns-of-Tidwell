#pragma once
#include "render/vk_context.hpp"
#include <string>
#include <vector>

namespace tw {

// Bitmap font baked from a TTF with stb_truetype (Latin-1 range so French accents work).
class Font {
public:
    Font(VkContext& r, const std::string& ttfPath, float bakePx);
    // Draw UTF-8 text with its top-left at (x, y); size in screen pixels. Returns the width.
    float draw(const std::string& text, float x, float y, float size, Color c);
    float measure(const std::string& text, float size) const;
    // Greedy word wrap into lines no wider than maxWidth.
    std::vector<std::string> wrap(const std::string& text, float size, float maxWidth) const;
    float lineHeight(float size) const { return size * 1.25f; }
private:
    struct Glyph { float x0, y0, x1, y1, xoff, yoff, xadvance; };
    VkContext& r_;
    Texture* atlas_ = nullptr;
    float bakePx_;
    int atlasW_ = 1024, atlasH_ = 1024;
    std::vector<Glyph> glyphs_;   // index = codepoint - 32, for 32..255
    float ascent_ = 0;
};

}  // namespace tw
