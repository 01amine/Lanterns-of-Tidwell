#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace tw {
namespace {
Region T(int c, int r, int w = 1, int h = 1) { return {c * kTile, r * kTile, w * kTile, h * kTile}; }
}  // namespace

void World::build(const Assets& a) {
    ground_.assign(size_t(cols * rows), {});
    overlay_.assign(size_t(cols * rows), {});
    water_.assign(size_t(cols * rows), false);
    props_.clear();
    actors.clear();
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> U(0, 1);

    // --- grass with sprinkled detail ---
    const Region grassDetail[] = {T(1, 12), T(2, 12), T(3, 12), T(4, 12), T(2, 11), T(3, 11)};
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            g(c, r) = {a.floor, U(rng) < 0.22f ? grassDetail[rng() % 6] : T(0, 12)};

    // --- dirt plaza (9-slice) + road to the pier ---
    auto dirt = [&](int c0, int r0, int c1, int r1) {
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c) {
                int sx = c == c0 ? 0 : (c == c1 ? 2 : 1);
                int sy = r == r0 ? 7 : (r == r1 ? 9 : 8);
                g(c, r) = {a.floor, T(sx, sy)};
            }
    };
    dirt(15, 10, 28, 16);
    for (int r = 16; r < seaRow; ++r)                   // road: left edge / middle / right edge
        for (int i = 0; i < 3; ++i) g(pierCol + i, r) = {a.floor, T(i, 8)};
    g(pierCol, 16) = {a.floor, T(1, 8)}; g(pierCol + 2, 16) = {a.floor, T(1, 8)};

    // --- the sea ---
    for (int c = 0; c < cols; ++c) {
        g(c, seaRow) = {a.water, T(1, 6)};
        for (int r = seaRow + 1; r < rows; ++r) g(c, r) = {a.water, T(1, 7)};
        for (int r = seaRow + 1; r < rows; ++r) water_[r * cols + c] = true;
    }
    // --- pier ---
    for (int r = seaRow - 1; r <= pierEndRow; ++r)
        for (int i = 0; i < 3; ++i) {
            overlay_[r * cols + pierCol + i] = {a.water, r == pierEndRow ? T(1, 14) : T(1, 13)};
            water_[r * cols + pierCol + i] = false;
        }
    float lx = (pierCol + 1) * kTile + 5, ly = pierEndRow * kTile + 2;
    lanternPost = {lx, ly - 22, 6, 24};

    // --- houses ---
    addHouse(a, {0, 0, 64, 48}, 8, 4);      // Bram's cottage
    addHouse(a, {64, 0, 64, 48}, 15, 3);    // Marta's bakery
    addHouse(a, {304, 0, 64, 48}, 24, 3);   // the market hall
    addHouse(a, {192, 0, 64, 48}, 33, 4);   // Silas's trading house

    // --- trees: a forest edge on top and sides, a few in the meadow ---
    for (int c = -1; c < cols; c += 3) addTree(a, true, int(rng() % 3), float(c), -1.0f + (c % 2) * 0.5f);
    for (int r = 2; r < seaRow - 2; r += 3) {
        addTree(a, rng() % 2 == 0, int(rng() % 3), -1.0f, float(r));
        addTree(a, rng() % 2 == 0, int(rng() % 3), float(cols - 3), float(r));
    }
    const int meadow[][2] = {{5, 10}, {9, 16}, {4, 17}, {33, 15}, {38, 11}, {36, 18}, {12, 19}, {30, 19}};
    for (auto& m : meadow) addTree(a, false, int(rng() % 4), float(m[0]), float(m[1]));
    // harbor crane on the shore next to the pier
    float cx = (pierCol + 4) * kTile, cy = (seaRow - 2) * kTile;
    props_.push_back({a.crane, {0, 0, 33, 36}, cx, cy, cy + 34, {cx + 20, cy + 26, 12, 8}});
    scatterDecor(a);

    // --- the people of Tidewell ---
    auto add = [&](const char* id, const char* name, const char* sheet, float tx, float ty, Dir d) {
        Actor act; act.id = id; act.name = name; act.sheet = sheet;
        act.x = tx * kTile + 8; act.y = ty * kTile + 14; act.dir = d;
        actors.push_back(act);
    };
    add("wren", "Wren", "Boy", 21, 12, Dir::Down);
    add("bram", "Bram", "Villager2", float(pierCol), float(pierEndRow - 1), Dir::Right);
    add("silas", "Silas", "Noble", float(pierCol + 2), float(pierEndRow - 1), Dir::Left);
    add("pip", "Pip", "Child", 18, 11, Dir::Right);
    add("marta", "Marta", "Woman", 17, 7, Dir::Down);
    add("fennick", "Fennick", "Inspector", 28, 12, Dir::Left);
    add("odo", "Old Odo", "Master", 6, 13, Dir::Right);
    actors[0].talkable = false;
}

void World::addHouse(const Assets& a, Region src, float tx, float ty) {
    float x = tx * kTile, y = ty * kTile;
    props_.push_back({a.house, src, x, y, y + src.h, {x + 2, y + 18, src.w - 4, src.h - 20}});
}

void World::addTree(const Assets& a, bool big, int v, float tx, float ty) {
    float x = tx * kTile, y = ty * kTile;
    if (big) {
        const Region srcs[] = {{0, 32, 64, 48}, {64, 32, 64, 48}, {256, 32, 64, 48}};
        Region s = srcs[v % 3];
        props_.push_back({a.nature, s, x, y, y + s.h - 6, {x + 8, y + s.h - 14, s.w - 16, 10}});
    } else {
        const Region srcs[] = {{0, 0, 32, 32}, {32, 0, 32, 32}, {256, 0, 32, 32}, {288, 0, 32, 32}};
        Region s = srcs[v % 4];
        props_.push_back({a.nature, s, x, y, y + s.h - 4, {x + 8, y + s.h - 10, s.w - 16, 7}});
    }
}

bool World::freeForDecor(int c, int r) const {
    if (c < 1 || r < 2 || c >= cols - 1 || r >= seaRow - 1) return false;
    if (c >= 14 && c <= 29 && r >= 9 && r <= 17) return false;           // plaza
    if (c >= pierCol - 1 && c <= pierCol + 3 && r >= 15) return false;    // road
    Box cell{c * kTile, r * kTile, kTile, kTile};
    for (auto& p : props_) {
        Box b{p.x, p.y, p.src.w, p.src.h};
        if (cell.x < b.x + b.w && cell.x + cell.w > b.x && cell.y < b.y + b.h && cell.y + cell.h > b.y) return false;
    }
    for (auto& act : actors) if (std::abs(act.x - (c + 0.5f) * kTile) < 20 && std::abs(act.y - (r + 0.5f) * kTile) < 20) return false;
    return true;
}

void World::scatterDecor(const Assets& a) {
    std::mt19937 rng(99);
    struct D { Region src; bool solid; };
    const D decor[] = {
        {T(0, 11), false}, {T(1, 11), false}, {T(3, 11), false}, {T(6, 11), false},   // flowers
        {T(3, 10), false}, {T(4, 10), false}, {T(5, 10), false}, {T(7, 10), false},   // grass tufts
        {T(1, 10), true}, {T(2, 10), true}, {T(10, 10), true},                        // bushes
        {T(6, 12), true}, {T(4, 13), true}, {T(4, 8), true},                          // rocks, stump
    };
    for (int i = 0; i < 140; ++i) {
        int c = int(rng() % cols), r = int(rng() % rows);
        if (!freeForDecor(c, r)) continue;
        const D& d = decor[rng() % (sizeof(decor) / sizeof(decor[0]))];
        float x = c * kTile, y = r * kTile;
        props_.push_back({a.nature, d.src, x, y, y + 12, d.solid ? Box{x + 3, y + 8, 10, 7} : Box{0, 0, 0, 0}});
    }
}

bool World::walkable(float x, float y) const {
    if (x < 4 || y < 8 || x >= cols * kTile - 4 || y >= rows * kTile - 2) return false;
    int c = int(x / kTile), r = int(y / kTile);
    if (water_[r * cols + c]) return false;
    if (r == seaRow && (c < pierCol || c > pierCol + 2) && std::fmod(y, kTile) > 6) return false;
    for (auto& p : props_) if (p.solid.w > 0 && p.solid.hit(x, y)) return false;
    Box post{lanternPost.x - 1, lanternPost.y + 16, lanternPost.w + 2, 8};
    if (post.hit(x, y)) return false;
    return true;
}

void World::moveActor(Actor& act, float dx, float dy) {
    auto ok = [&](float x, float y) {
        if (!walkable(x - 4, y) || !walkable(x + 4, y) || !walkable(x, y - 3)) return false;
        for (auto& o : actors)   // don't walk through people
            if (&o != &act && std::abs(o.x - x) < 9 && std::abs(o.y - y) < 6) return false;
        return true;
    };
    if (dx != 0 && ok(act.x + dx, act.y)) act.x += dx;
    if (dy != 0 && ok(act.x, act.y + dy)) act.y += dy;
}

Actor* World::find(const std::string& id) {
    for (auto& a : actors) if (a.id == id) return &a;
    return nullptr;
}

void World::draw(VkContext& r, const Assets& a, const Camera& cam, float time, const std::string& highlightId) {
    const float z = cam.zoom;
    auto S = [&](float wx, float wy, float& sx, float& sy) {
        sx = std::floor((wx - cam.x) * z); sy = std::floor((wy - cam.y) * z);
    };
    int c0 = std::max(0, int(cam.x / kTile)), r0 = std::max(0, int(cam.y / kTile));
    int c1 = std::min(cols - 1, int((cam.x + r.width() / z) / kTile) + 1);
    int r1 = std::min(rows - 1, int((cam.y + r.height() / z) / kTile) + 1);
    float ts = kTile * z;
    for (int row = r0; row <= r1; ++row)
        for (int c = c0; c <= c1; ++c) {
            float sx, sy; S(c * kTile, row * kTile, sx, sy);
            const Tile& t = ground_[row * cols + c];
            r.sprite(t.tex, t.src, sx, sy, ts + 1, ts + 1);
        }
    for (int row = r0; row <= r1; ++row)
        for (int c = c0; c <= c1; ++c) {
            const Tile& t = overlay_[row * cols + c];
            if (!t.tex) continue;
            float sx, sy; S(c * kTile, row * kTile, sx, sy);
            r.sprite(t.tex, t.src, sx, sy, ts + 1, ts + 1);
        }

    // the two fishing boats, gently bobbing beside the pier
    {
        float bob = std::sin(time * 1.8f) * 1.0f, bob2 = std::sin(time * 1.8f + 1.2f) * 1.0f, sx, sy;
        S((pierCol - 5) * kTile, (pierEndRow - 2) * kTile + bob, sx, sy);
        r.sprite(a.boat, {0, 0, 80, 32}, sx, sy, 80 * z, 32 * z);
        S((pierCol + 3) * kTile, (pierEndRow - 2) * kTile + bob2, sx, sy);
        r.sprite(a.boat, {0, 0, 80, 32}, sx, sy, 80 * z, 32 * z, {1, 1, 1, 1}, true);
        S((pierCol + 1) * kTile - 8, (pierEndRow + 1) * kTile - 4, sx, sy);   // the shared net at the pier's end
        r.sprite(netFull ? a.netFull : a.net, {0, 0, 33, 25}, sx, sy, 33 * z, 25 * z);
    }
    // y-sorted props + actors
    struct Item { float y; int kind; size_t idx; };
    std::vector<Item> items;
    for (size_t i = 0; i < props_.size(); ++i) items.push_back({props_[i].sortY, 0, i});
    for (size_t i = 0; i < actors.size(); ++i) items.push_back({actors[i].y, 1, i});
    items.push_back({lanternPost.y + lanternPost.h, 2, 0});
    std::sort(items.begin(), items.end(), [](const Item& l, const Item& rr) { return l.y < rr.y; });
    for (auto& it : items) {
        if (it.kind == 0) {
            const Prop& p = props_[it.idx];
            float sx, sy; S(p.x, p.y, sx, sy);
            r.sprite(p.tex, p.src, sx, sy, p.src.w * z, p.src.h * z);
        } else if (it.kind == 1) {
            const Actor& act = actors[it.idx];
            float sx, sy;
            S(act.x - 6, act.y - 4, sx, sy);
            r.sprite(a.shadow, {0, 0, 12, 7}, sx, sy, 12 * z, 7 * z, {1, 1, 1, 0.6f});
            int frame = act.moving ? int(act.anim * 8) % 4 : 0;
            S(act.x - 8, act.y - 15, sx, sy);
            auto sheet = a.sheets.find(act.sheet);
            if (sheet != a.sheets.end())
                r.sprite(sheet->second, {float(int(act.dir)) * 16, frame * 16.0f, 16, 16}, sx, sy, 16 * z, 16 * z);
        } else {
            // the harbor lantern: wooden post with a lamp that glows when relit
            float sx, sy; S(lanternPost.x, lanternPost.y, sx, sy);
            r.rect(sx + 2 * z, sy + 6 * z, 2 * z, 18 * z, {0.36f, 0.22f, 0.14f});
            Color lamp = lanternLight > 0.01f ? Color{1.0f, 0.78f, 0.35f} : Color{0.35f, 0.38f, 0.42f};
            float flicker = 1.0f + 0.08f * std::sin(time * 9.0f) * lanternLight;
            r.rect(sx, sy, 6 * z, 7 * z, lamp, 1.5f * z, lanternLight * 10 * z * flicker);
            r.rect(sx - 0.5f * z, sy - 1.5f * z, 7 * z, 2 * z, {0.2f, 0.13f, 0.1f}, 0.8f * z);
        }
    }
    // "!" bubble over whoever you can talk to
    if (!highlightId.empty())
        for (auto& act : actors)
            if (act.id == highlightId) {
                float bob = std::sin(time * 6) * 1.2f, sx, sy;
                S(act.x - 7, act.y - 30 + bob, sx, sy);
                r.sprite(a.emote, {0, 0, 14, 13}, sx, sy, 14 * z, 13 * z);
            }
}

}  // namespace tw
