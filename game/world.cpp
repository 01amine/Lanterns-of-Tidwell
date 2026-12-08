#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace tw {
namespace {
Region T(int c, int r, int w = 1, int h = 1) { return {c * kTile, r * kTile, w * kTile, h * kTile}; }
constexpr int kGrassBx = 0, kGrassBy = 7, kSandBx = 0, kSandBy = 0, kStoneBx = 11, kStoneBy = 14;
bool overlaps(const Box& a, const Box& b) { return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y; }
Box tiles(int c0, int r0, int c1, int r1) { return {c0 * kTile, r0 * kTile, (c1 - c0 + 1) * kTile, (r1 - r0 + 1) * kTile}; }
}  // namespace

// ---------------------------------------------------------------- building blocks
void World::reset(int c, int r) {
    cols = c; rows = r;
    ground_.assign(size_t(cols * rows), {});
    overlay_.assign(size_t(cols * rows), {});
    water_.assign(size_t(cols * rows), false);
    props_.clear(); actors.clear(); exits.clear(); lamps.clear();
    seaRow = 999; pierCol = pierEndRow = -1;
    fog = false; tint = {0, 0, 0, 0}; netFull = false; flood = 0; splashes.clear();
}

void World::fill(Theme t, unsigned seed) {
    std::mt19937 rng(seed);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            int roll = int(rng() % 100);
            Region src = T(t.bx, t.by + 5);
            if (roll < 18) src = T(t.bx + 1 + int(rng() % 4), t.by + 5);
            g(c, r) = {assets_->floor, src};
        }
}

void World::patch(Theme t, int c0, int r0, int c1, int r1) {
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            if (c < 0 || r < 0 || c >= cols || r >= rows) continue;
            int sx = c == c0 ? 0 : (c == c1 ? 2 : 1), sy = r == r0 ? 0 : (r == r1 ? 2 : 1);
            g(c, r) = {assets_->floor, T(t.bx + sx, t.by + sy)};
        }
}

void World::road(Theme t, int c0, int r0, int c1, int r1) {
    bool vertical = (r1 - r0) > (c1 - c0);
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            if (c < 0 || r < 0 || c >= cols || r >= rows) continue;
            int sx = 1, sy = 1;
            if (vertical) sx = c == c0 ? 0 : (c == c1 ? 2 : 1);
            else sy = r == r0 ? 0 : (r == r1 ? 2 : 1);
            g(c, r) = {assets_->floor, T(t.bx + sx, t.by + sy)};
        }
}

void World::sea(int row, bool sandy) {
    seaRow = row;
    for (int c = 0; c < cols; ++c) {
        g(c, row) = {assets_->water, sandy ? T(1, 0) : T(1, 6)};
        for (int r = row + 1; r < rows; ++r) { g(c, r) = {assets_->water, sandy ? T(1, 1) : T(1, 7)}; water_[size_t(r * cols + c)] = true; }
    }
}

void World::waterRect(int c0, int r0, int c1, int r1) {
    for (int r = std::max(0, r0); r <= std::min(rows - 1, r1); ++r)
        for (int c = std::max(0, c0); c <= std::min(cols - 1, c1); ++c) {
            g(c, r) = {assets_->water, T(1, 7)};
            water_[size_t(r * cols + c)] = true;
        }
}

void World::planks(int c0, int r0, int c1, int r1) {
    for (int r = std::max(0, r0); r <= std::min(rows - 1, r1); ++r)
        for (int c = std::max(0, c0); c <= std::min(cols - 1, c1); ++c) {
            overlay_[size_t(r * cols + c)] = {assets_->water, T(1, 13)};
            water_[size_t(r * cols + c)] = false;
        }
}

void World::house(Region src, float tx, float ty) {
    float x = tx * kTile, y = ty * kTile;
    props_.push_back({assets_->house, src, x, y, src.w, src.h, y + src.h, {x + 2, y + src.h * 0.4f, src.w - 4, src.h * 0.6f - 2}});
}

void World::tree(bool big, int v, float tx, float ty) {
    float x = tx * kTile, y = ty * kTile;
    if (big) {
        const Region srcs[] = {{0, 32, 64, 48}, {64, 32, 64, 48}, {256, 32, 64, 48}};
        Region s = srcs[v % 3];
        props_.push_back({assets_->nature, s, x, y, s.w, s.h, y + s.h - 6, {x + 8, y + s.h - 14, s.w - 16, 10}});
    } else {
        const Region srcs[] = {{0, 0, 32, 32}, {32, 0, 32, 32}, {256, 0, 32, 32}, {288, 0, 32, 32}};
        Region s = srcs[v % 4];
        props_.push_back({assets_->nature, s, x, y, s.w, s.h, y + s.h - 4, {x + 8, y + s.h - 10, s.w - 16, 7}});
    }
}

void World::rock(bool big, float tx, float ty) {
    float x = tx * kTile, y = ty * kTile;
    if (big) props_.push_back({assets_->nature, {256, 80, 64, 48}, x, y, 64, 48, y + 44, {x + 4, y + 20, 56, 26}});
    else props_.push_back({assets_->nature, T(6, 12), x, y, 16, 16, y + 12, {x + 2, y + 6, 12, 9}});
}

void World::decor(Region src, float tx, float ty, bool solid) {
    float x = tx * kTile, y = ty * kTile;
    props_.push_back({assets_->nature, src, x, y, src.w, src.h, y + src.h - 4, solid ? Box{x + 3, y + src.h - 8, src.w - 6, 7} : Box{0, 0, 0, 0}});
}

void World::scatter(unsigned seed, int count, int kind, const std::vector<Box>& keep) {
    std::mt19937 rng(seed);
    const Region flowers[] = {T(0, 11), T(1, 11), T(3, 11), T(6, 11), T(3, 10), T(4, 10), T(5, 10), T(7, 10)};
    const Region solids[] = {T(1, 10), T(2, 10), T(10, 10), T(6, 12), T(4, 13), T(4, 8)};
    const Region beach[] = {T(4, 13), T(6, 12), T(7, 12), T(9, 12), T(12, 11), T(13, 11)};
    for (int i = 0; i < count; ++i) {
        int c = 1 + int(rng() % unsigned(cols - 2)), r = 2 + int(rng() % unsigned(std::max(1, std::min(rows, seaRow) - 3)));
        Box cell = tiles(c, r, c, r);
        bool ok = !water_[size_t(r * cols + c)] && !overlay_[size_t(r * cols + c)].tex;
        for (auto& k : keep) if (overlaps(cell, k)) ok = false;
        for (auto& p : props_) if (overlaps(cell, {p.x, p.y, p.w, p.h})) ok = false;
        for (auto& e : exits) if (overlaps(cell, e.area)) ok = false;
        for (auto& a : actors) if (std::abs(a.x - (c + 0.5f) * kTile) < 20 && std::abs(a.y - (r + 0.5f) * kTile) < 20) ok = false;
        if (!ok) continue;
        if (kind == 1) decor(beach[rng() % 6], float(c), float(r), rng() % 2 == 0);
        else if (rng() % 3 == 0) decor(solids[rng() % 6], float(c), float(r), true);
        else decor(flowers[rng() % 8], float(c), float(r), false);
    }
}

void World::forestBorder(unsigned seed, const std::vector<Box>& gaps) {
    std::mt19937 rng(seed);
    auto free_ = [&](float tx, float ty, float w, float h) {
        Box b{tx * kTile, ty * kTile, w * kTile, h * kTile};
        for (auto& gp : gaps) if (overlaps(b, gp)) return false;
        return true;
    };
    for (int c = -1; c < cols; c += 3)
        if (free_(float(c), -1, 4, 3)) tree(true, int(rng() % 3), float(c), -1.0f + (c % 2) * 0.5f);
    int bottom = std::min(rows, seaRow) - 2;
    for (int r = 2; r < bottom; r += 3) {
        if (free_(-1, float(r), 3, 3)) tree(rng() % 2 == 0, int(rng() % 3), -1.0f, float(r));
        if (free_(float(cols - 3), float(r), 3, 3)) tree(rng() % 2 == 0, int(rng() % 3), float(cols - 3), float(r));
    }
}

Actor& World::addActor(const std::string& id, const std::string& name, const std::string& sheet, float tx, float ty, Dir d) {
    Actor a; a.id = id; a.name = name; a.sheet = sheet;
    a.x = tx * kTile + 8; a.y = ty * kTile + 14; a.dir = d; a.homeX = a.x; a.homeY = a.y;
    a.animal = sheet.rfind("animal:", 0) == 0;
    actors.push_back(a);
    return actors.back();
}

// ---------------------------------------------------------------- zones
void World::load(const Assets& a, Zone z, const Progress& p) {
    assets_ = &a;
    zone = z;
    switch (z) {
        case Zone::Village: buildVillage(p); break;
        case Zone::Market: buildMarket(p); break;
        case Zone::Cliffs: buildCliffs(p); break;
        case Zone::Reef: buildReef(p); break;
        case Zone::Hill: buildHill(p); break;
        case Zone::Cove: buildCove(p); break;
        default: buildVillage(p);
    }
    for (auto& l : lamps) l.light = 1.0f;
}

void World::buildVillage(const Progress&) {
    reset(44, 38);
    Theme grass{kGrassBx, kGrassBy};
    fill(grass, 7);
    pierCol = 21; pierEndRow = 26;
    patch(grass, 15, 10, 28, 16);
    road(grass, 21, 0, 23, 10);                  // north: Market Street
    road(grass, 28, 12, 43, 14);                 // east: Fog Cliffs
    road(grass, 0, 12, 15, 14);                  // west: Twin Farms
    road(grass, 21, 16, 23, 20);                 // south: pier
    road(grass, 30, 18, 43, 19);                 // south-east: Coral Beach
    sea(21, false);
    planks(pierCol, 20, pierCol + 2, pierEndRow);
    for (int i = 0; i < 3; ++i) overlay_[size_t(pierEndRow * cols + pierCol + i)] = {assets_->water, T(1, 14)};
    lamps.push_back({(pierCol + 1) * kTile + 5, pierEndRow * kTile - 20, 1});

    house({0, 0, 64, 48}, 8, 4);      // Bram's cottage
    house({64, 0, 64, 48}, 15, 3);    // Marta's bakery
    house({128, 0, 64, 48}, 26, 3);   // Ysolde's lighthouse cottage
    house({192, 0, 64, 48}, 33, 4);   // Silas's trading house
    float cx = (pierCol + 4) * kTile, cy = (seaRow - 2) * kTile;
    props_.push_back({assets_->crane, {0, 0, 33, 36}, cx, cy, 33, 36, cy + 34, {cx + 20, cy + 26, 12, 8}});

    std::vector<Box> gaps{tiles(19, 0, 25, 2), tiles(41, 10, 43, 16), tiles(0, 10, 2, 16), tiles(41, 17, 43, 21)};
    forestBorder(7, gaps);
    const int meadow[][2] = {{5, 9}, {9, 16}, {4, 17}, {35, 15}, {38, 8}, {12, 19}};
    for (auto& m : meadow) tree(false, m[0] % 4, float(m[0]), float(m[1]));

    addActor("wren", "You", "adventurer", 21, 12, Dir::Down).talkable = false;
    addActor("bram", "Bram", "Villager2", float(pierCol), float(pierEndRow - 1), Dir::Right);
    addActor("silas", "Silas", "Noble", float(pierCol + 2), float(pierEndRow - 1), Dir::Left);
    auto& pip = addActor("pip", "Pip", "Child", 18, 11, Dir::Right); pip.radius = 50;
    addActor("marta", "Marta", "Woman", 17, 7, Dir::Down);
    addActor("fennick", "Fennick", "Inspector", 27, 12, Dir::Left);
    addActor("odo", "Old Odo", "Master", 6, 13, Dir::Right);
    auto& cat = addActor("cat", "Mittens", "animal:Cat", 11, 18, Dir::Left); cat.wander = true; cat.radius = 30;
    auto& hen = addActor("hen", "Hen", "animal:Chicken", 12, 9, Dir::Right); hen.wander = true; hen.talkable = false;

    scatter(99, 150, 0, {tiles(14, 9, 29, 17), tiles(20, 0, 24, 21), tiles(27, 11, 43, 15), tiles(0, 11, 16, 15), tiles(29, 17, 43, 20)});
}

void World::buildMarket(const Progress&) {
    reset(40, 28);
    Theme grass{kGrassBx, kGrassBy};
    fill(grass, 11);
    patch(grass, 4, 7, 35, 21);
    road(grass, 19, 21, 21, 27);
    house({304, 0, 64, 48}, 17, 2);    // market hall
    house({256, 0, 48, 48}, 7, 2);     // fish shop
    house({368, 0, 48, 48}, 27, 2);    // pottery
    house({416, 0, 48, 48}, 33, 9);    // inn
    house({64, 0, 64, 48}, 1, 9);      // bakery stall
    lamps.push_back({20 * kTile + 5, 14 * kTile - 20, 2});
    forestBorder(5, {tiles(18, 25, 22, 27)});
    addActor("wren", "Wren", "Boy", 20, 24, Dir::Up).talkable = false;
    addActor("bram", "Bram", "Villager2", 12, 12, Dir::Down);
    addActor("marta", "Marta", "Woman", 16, 11, Dir::Down);
    addActor("fennick", "Fennick", "Inspector", 24, 11, Dir::Down);
    addActor("silas", "Silas", "Noble", 28, 12, Dir::Down);
    auto& pip = addActor("pip", "Pip", "Child", 22, 17, Dir::Left); pip.wander = true; pip.radius = 60;
    auto& ana = addActor("ana", "Ana", "Villager5", 9, 17, Dir::Right); ana.wander = true;
    auto& dog = addActor("dog", "Biscuit", "animal:Dog", 30, 18, Dir::Left); dog.wander = true;
    exits.push_back({tiles(19, 27, 21, 27), Zone::Village, 22 * kTile + 8, 2 * kTile, 0, "", ""});
    scatter(21, 60, 0, {tiles(3, 6, 36, 22), tiles(18, 21, 22, 27)});
}

void World::buildCliffs(const Progress&) {
    reset(40, 30);
    Theme stone{kStoneBx, kStoneBy};
    fill(stone, 13);
    waterRect(18, 0, 21, 29);                // the chasm, with the sea far below
    patch(stone, 3, 10, 15, 18);
    patch(stone, 24, 10, 36, 18);
    road(stone, 0, 13, 4, 15);
    lamps.push_back({15 * kTile + 5, 14 * kTile - 20, 3});
    lamps.push_back({24 * kTile + 5, 14 * kTile - 20, 3});
    for (int i = 0; i < 9; ++i) rock(i % 3 == 0, float(2 + (i * 7) % 14), float(2 + (i * 5) % 24));
    for (int i = 0; i < 7; ++i) rock(i % 2 == 0, float(24 + (i * 5) % 13), float(3 + (i * 7) % 23));
    fog = true;
    tint = {0.35f, 0.40f, 0.55f, 0.28f};
    addActor("wren", "Wren", "Boy", 3, 14, Dir::Right).talkable = false;
    addActor("odo", "Old Odo", "Master", 26, 14, Dir::Left);
    addActor("marta", "Marta", "Woman", 13, 11, Dir::Right);
    addActor("bram", "Bram", "Villager2", 27, 11, Dir::Left);
    addActor("fennick", "Fennick", "Inspector", 9, 16, Dir::Right);
    exits.push_back({tiles(0, 13, 0, 15), Zone::Village, 41 * kTile, 13 * kTile + 8, 0, "", ""});
}

void World::buildReef(const Progress&) {
    reset(44, 30);
    Theme sand{kSandBx, kSandBy};
    fill(sand, 17);
    sea(13, true);
    planks(20, 12, 22, 17);
    lamps.push_back({21 * kTile + 5, 17 * kTile - 20, 4});
    for (int i = 0; i < 5; ++i) tree(false, 1 + (i % 2), float(4 + i * 8), 1.5f);
    house({0, 0, 64, 48}, 4, 4);   house({192, 0, 64, 48}, 30, 4);
    addActor("wren", "Wren", "Boy", 3, 7, Dir::Right).talkable = false;
    addActor("nell", "Nell", "Villager3", 12, 10, Dir::Down);
    addActor("tobin", "Tobin", "Villager4", 16, 10, Dir::Down);
    addActor("gus", "Gus", "Caveman2", 26, 10, Dir::Down);
    addActor("fennick", "Fennick", "Inspector", 19, 9, Dir::Down);
    auto& crab = addActor("crab", "Crab", "animal:Frog", 35, 11, Dir::Left); crab.wander = true; crab.talkable = false;
    exits.push_back({tiles(0, 6, 0, 8), Zone::Village, 41 * kTile, 18 * kTile + 8, 0, "", ""});
    exits.push_back({tiles(43, 6, 43, 8), Zone::Cove, 3 * kTile, 9 * kTile, 5, "Gus", "Pirate Cove? Nobody goes there. Not until every other lantern's lit, anyway."});
    scatter(31, 40, 1, {tiles(18, 9, 24, 13)});
}

void World::buildHill(const Progress&) {
    reset(40, 30);
    Theme grass{kGrassBx, kGrassBy};
    fill(grass, 19);
    waterRect(26, 0, 28, 29);                // the river
    planks(26, 13, 28, 15);                  // the narrow bridge
    road(grass, 29, 13, 39, 15);
    road(grass, 6, 13, 25, 15);
    patch(grass, 15, 3, 23, 8);              // hilltop clearing
    lamps.push_back({19 * kTile + 5, 5 * kTile - 20, 5});
    house({0, 0, 64, 48}, 4, 6);             // Kael's farm
    house({192, 0, 64, 48}, 6, 18);          // Juno's farm
    forestBorder(23, {tiles(36, 12, 39, 16)});
    for (int i = 0; i < 6; ++i) tree(i % 2 == 0, i, float(30 + (i % 3) * 3), float(2 + (i / 3) * 18));
    addActor("wren", "Wren", "Boy", 37, 14, Dir::Left).talkable = false;
    addActor("kael", "Kael", "Hunter", 11, 11, Dir::Down);
    addActor("juno", "Juno", "Cavegirl2", 13, 17, Dir::Up);
    addActor("pip", "Pip", "Child", 21, 10, Dir::Down);
    auto& boar = addActor("boar", "The Great Boar", "animal:WildBoar", 19, 22, Dir::Left); boar.wander = true; boar.radius = 50; boar.talkable = false;
    for (int i = 0; i < 3; ++i) { auto& h = addActor("hare" + std::to_string(i), "Hare", "animal:Hamster", 8.0f + i * 3, 23, Dir::Right); h.wander = true; h.talkable = false; }
    auto& cow = addActor("cow", "Daisy", "animal:Cow", 10, 3, Dir::Right); cow.wander = true; cow.talkable = false;
    exits.push_back({tiles(39, 13, 39, 15), Zone::Village, 2 * kTile, 13 * kTile + 8, 0, "", ""});
    scatter(41, 90, 0, {tiles(5, 12, 39, 16), tiles(14, 2, 24, 9), tiles(25, 0, 29, 29)});
}

void World::buildCove(const Progress&) {
    reset(40, 28);
    Theme sand{kSandBx, kSandBy};
    fill(sand, 29);
    sea(17, true);
    planks(18, 16, 20, 21);
    lamps.push_back({19 * kTile + 5, 21 * kTile - 20, 6});
    for (int i = 0; i < 3; ++i) house({48, 128, 47, 32}, 7.0f + i * 11, 2);   // the three caves
    for (int i = 0; i < 8; ++i) rock(i % 3 == 0, float(1 + i * 5), 0.5f);
    tint = {0.95f, 0.45f, 0.25f, 0.12f};
    addActor("wren", "Wren", "Boy", 3, 9, Dir::Right).talkable = false;
    addActor("rook", "Captain Rook", "OldMan2", 19, 13, Dir::Down);
    addActor("bones", "Bones", "Skeleton", 23, 13, Dir::Down);
    addActor("fennick", "Fennick", "Inspector", 9, 12, Dir::Right);
    auto& parrot = addActor("parrot", "Polly", "animal:Parrot", 17, 12, Dir::Right); parrot.talkable = false;
    exits.push_back({tiles(0, 8, 0, 10), Zone::Reef, 41 * kTile, 7 * kTile + 8, 0, "", ""});
    scatter(37, 30, 1, {tiles(16, 10, 24, 16)});
}

// ---------------------------------------------------------------- simulation
const Exit* World::exitAt(float x, float y) const {
    for (auto& e : exits) if (e.area.hit(x, y)) return &e;
    return nullptr;
}

bool World::walkable(float x, float y) const {
    if (x < 2 || y < 6 || x >= cols * kTile - 2 || y >= rows * kTile - 2) return false;
    int c = int(x / kTile), r = int(y / kTile);
    if (water_[size_t(r * cols + c)]) return false;
    if (r == seaRow && !overlay_[size_t(r * cols + c)].tex && std::fmod(y, kTile) > 6) return false;
    for (auto& p : props_) if (p.solid.w > 0 && p.solid.hit(x, y)) return false;
    for (auto& l : lamps) if (Box{l.x - 1, l.y + 16, 8, 8}.hit(x, y)) return false;
    return true;
}

void World::moveActor(Actor& act, float dx, float dy) {
    auto ok = [&](float x, float y) {
        if (!walkable(x - 4, y) || !walkable(x + 4, y) || !walkable(x, y - 3)) return false;
        for (auto& o : actors)
            if (&o != &act && !o.animal && !act.animal && std::abs(o.x - x) < 9 && std::abs(o.y - y) < 6) return false;
        return true;
    };
    if (dx != 0 && ok(act.x + dx, act.y)) act.x += dx;
    if (dy != 0 && ok(act.x, act.y + dy)) act.y += dy;
}

Actor* World::find(const std::string& id) {
    for (auto& a : actors) if (a.id == id) return &a;
    return nullptr;
}

void World::update(float dt, float time) {
    for (auto& sp : splashes) sp.t += dt;
    std::erase_if(splashes, [](const Splash& sp) { return sp.t > 0.7f; });
    static std::mt19937 rng(5);
    for (size_t i = 1; i < actors.size(); ++i) {
        Actor& a = actors[i];
        float tx = -1, ty = -1, speed = 26;
        if (a.goX >= 0) { tx = a.goX; ty = a.goY; speed = 55; }
        else if (a.wander) {
            if (a.wait > 0) a.wait -= dt;
            else if (a.tx < 0) {
                std::uniform_real_distribution<float> U(-a.radius, a.radius);
                a.tx = a.homeX + U(rng); a.ty = a.homeY + U(rng) * 0.6f;
            }
            tx = a.tx; ty = a.ty;
        }
        a.moving = false;
        if (tx < 0) continue;
        float dx = tx - a.x, dy = ty - a.y, d = std::hypot(dx, dy);
        if (d < 2) {
            if (a.goX >= 0) { a.goX = a.goY = -1; }
            else { a.tx = -1; a.wait = 1.5f + float(rng() % 300) / 100.0f; }
            continue;
        }
        float ox = a.x, oy = a.y;
        moveActor(a, dx / d * speed * dt, dy / d * speed * dt);
        a.moving = true; a.anim += dt;
        if (std::abs(dx) > std::abs(dy)) a.dir = dx > 0 ? Dir::Right : Dir::Left;
        else a.dir = dy > 0 ? Dir::Down : Dir::Up;
        if (std::hypot(a.x - ox, a.y - oy) < 0.001f) {   // blocked
            if (a.goX >= 0) { a.x = a.goX; a.y = a.goY; a.goX = a.goY = -1; }
            else { a.tx = -1; a.wait = 0.5f; }
        }
    }
    (void)time;
}

// ---------------------------------------------------------------- drawing
void World::draw(VkContext& r, const Assets& a, const Camera& cam, float time, const std::string& highlightId) {
    const float z = cam.zoom;
    auto S = [&](float wx, float wy, float& sx, float& sy) { sx = std::floor((wx - cam.x) * z); sy = std::floor((wy - cam.y) * z); };
    int c0 = std::max(0, int(cam.x / kTile)), r0 = std::max(0, int(cam.y / kTile));
    int c1 = std::min(cols - 1, int((cam.x + r.width() / z) / kTile) + 1);
    int r1 = std::min(rows - 1, int((cam.y + r.height() / z) / kTile) + 1);
    float ts = kTile * z;
    for (int row = r0; row <= r1; ++row)
        for (int c = c0; c <= c1; ++c) {
            const Tile& t = ground_[size_t(row * cols + c)];
            float sx, sy; S(c * kTile, row * kTile, sx, sy);
            r.sprite(t.tex, t.src, sx, sy, ts + 1, ts + 1);
        }
    // water shimmer
    for (int row = r0; row <= r1; ++row)
        for (int c = c0; c <= c1; ++c)
            if (water_[size_t(row * cols + c)] && ((c * 7 + row * 13) % 11) == 0) {
                float ph = std::sin(time * 1.5f + c * 0.7f + row);
                float sx, sy; S(c * kTile + 4 + ph * 3, row * kTile + 8, sx, sy);
                r.rect(sx, sy, 6 * z, 1 * z, {1, 1, 1, 0.35f + 0.25f * ph});
            }
    // animated foam strip along a waterline at world y (Tiny Swords foam, 64px art drawn at 1/4)
    auto foamLine = [&](float wy, float phase) {
        if (!a.foam) return;
        for (int c = c0 - 1; c <= c1 + 1; ++c) {
            int f = int(time * 10 + c * 3 + phase) % 16;
            float sx, sy; S(c * kTile - 4, wy - 3, sx, sy);
            r.sprite(a.foam, {f * 192.0f + 48, 120, 96, 36}, sx, sy, 24 * z, 9 * z);
        }
    };
    if (seaRow < rows) {
        foamLine((seaRow + 1) * kTile, 0);
        if (zone == Zone::Village)   // rocks standing in the sea
            for (int i = 0; i < 5; ++i) {
                float wx = (3 + i * 9 + (i % 2) * 3) * kTile, wy = (seaRow + 3 + (i % 3)) * kTile;
                if (std::abs(wx - (pierCol + 1) * kTile) < 40) continue;
                int f = int(time * 8 + i * 5) % 16;
                float sx, sy; S(wx, wy, sx, sy);
                r.sprite(a.rocks[i % 2], {f * 64.0f, 0, 64, 64}, sx, sy, 16 * z, 16 * z);
            }
    }
    // rising water (Last Tide): flood = rows of land under water above the shoreline
    if (flood > 0.01f) {
        float top = (seaRow + 1 - flood) * kTile + std::sin(time * 2.0f) * 1.5f, sx, sy;
        S(0, top, sx, sy);
        r.rect(0, sy, r.width(), r.height() - sy, {0.28f, 0.6f, 0.72f, 0.6f});
        foamLine(top, 7);
    }
    for (auto& sp : splashes) {
        int f = int(sp.t * 14);
        if (f >= 9 || !a.splash) continue;
        float sx, sy; S(sp.x - 24, sp.y - 30, sx, sy);
        r.sprite(a.splash, {f * 192.0f, 0, 192, 192}, sx, sy, 48 * z, 48 * z);
    }
    // coral reef (Coral Beach): colour and fish follow reef health
    if (zone == Zone::Reef) {
        std::mt19937 rng(3);
        for (int i = 0; i < 70; ++i) {
            float wx = float(rng() % unsigned(cols * 16)), wy = (seaRow + 3) * kTile + float(rng() % unsigned((rows - seaRow - 4) * 16));
            float h = reefHealth;
            Color coral{0.55f + 0.4f * h, 0.55f - 0.15f * h, 0.55f + 0.05f * h, 0.85f};
            float sx, sy; S(wx, wy, sx, sy);
            float sz = (3 + float(rng() % 4)) * z;
            r.rect(sx, sy, sz, sz * 0.8f, coral, sz * 0.4f);
            if (i % 3 == 0 && (float(i) / 70.0f) < h) {
                float fx = wx + std::sin(time * 0.8f + i) * 12, fy = wy - 6 + std::cos(time + i) * 2;
                S(fx, fy, sx, sy);
                r.sprite(a.fish, {0, 0, 16, 16}, sx, sy, 8 * z, 8 * z, {1, 1, 1, 0.9f}, std::cos(time * 0.8f + i) < 0);
            }
        }
    }
    for (int row = r0; row <= r1; ++row)
        for (int c = c0; c <= c1; ++c) {
            const Tile& t = overlay_[size_t(row * cols + c)];
            if (!t.tex) continue;
            float sx, sy; S(c * kTile, row * kTile, sx, sy);
            r.sprite(t.tex, t.src, sx, sy, ts + 1, ts + 1);
        }
    // boats beside piers
    auto boat = [&](float wx, float wy, bool flip, float scale, float phase) {
        float sx, sy; S(wx, wy + std::sin(time * 1.8f + phase), sx, sy);
        r.sprite(a.boat, {0, 0, 80, 32}, sx, sy, 80 * z * scale, 32 * z * scale, {1, 1, 1, 1}, flip);
    };
    if (zone == Zone::Village) {
        boat((pierCol - 5) * kTile, (pierEndRow - 2) * kTile, false, 1, 0);
        boat((pierCol + 3) * kTile, (pierEndRow - 2) * kTile, true, 1, 1.2f);
        float sx, sy; S((pierCol + 1) * kTile - 8, (pierEndRow + 1) * kTile - 4, sx, sy);
        r.sprite(netFull ? a.netFull : a.net, {0, 0, 33, 25}, sx, sy, 33 * z, 25 * z);
    } else if (zone == Zone::Reef) {
        for (int i = 0; i < 4; ++i) boat((4 + i * 9 + (i >= 2 ? 6 : 0)) * kTile, (seaRow + 1) * kTile, i >= 2, 0.8f, i * 0.9f);
    } else if (zone == Zone::Cove) {
        boat(24 * kTile, (seaRow + 2) * kTile, true, 2.0f, 0.4f);
    }

    struct Item { float y; int kind; size_t idx; };
    std::vector<Item> items;
    for (size_t i = 0; i < props_.size(); ++i) items.push_back({props_[i].sortY, 0, i});
    for (size_t i = 0; i < actors.size(); ++i) items.push_back({actors[i].y, 1, i});
    for (size_t i = 0; i < lamps.size(); ++i) items.push_back({lamps[i].y + 24, 2, i});
    std::sort(items.begin(), items.end(), [](const Item& l, const Item& rr) { return l.y < rr.y; });
    for (auto& it : items) {
        if (it.kind == 0) {
            const Prop& p = props_[it.idx];
            float sx, sy; S(p.x, p.y, sx, sy);
            r.sprite(p.tex, p.src, sx, sy, p.w * z, p.h * z, {1, 1, 1, 1}, p.flip);
        } else if (it.kind == 1) {
            const Actor& act = actors[it.idx];
            float sx, sy;
            S(act.x - 6, act.y - 4, sx, sy);
            r.sprite(a.shadow, {0, 0, 12, 7}, sx, sy, 12 * z, 7 * z, {1, 1, 1, 0.6f});
            if (act.animal) {
                auto tex = a.animals.find(act.sheet.substr(7));
                if (tex == a.animals.end()) continue;
                float fw = float(tex->second->width / 2);
                int frame = int(time * (act.moving ? 6 : 2) + act.homeX) % 2;
                S(act.x - fw / 2, act.y - 15, sx, sy);
                r.sprite(tex->second, {frame * fw, 0, fw, 16}, sx, sy, fw * z, 16 * z, {1, 1, 1, 1}, act.dir == Dir::Right);
                continue;
            }
            if (act.sheet == "adventurer") {   // 96x80 cells, feet at (48, 58); drawn a bit over half size
                int an = act.acting ? 2 : act.moving ? 1 : 0;
                int frame = int((act.acting || act.moving ? act.anim * 12 : time * 6)) % 8;
                const float k = 0.55f;
                S(act.x - 48 * k, act.y - 58 * k, sx, sy);
                r.sprite(a.adv[an][int(act.dir)], {frame * 96.0f, 0, 96, 80}, sx, sy, 96 * k * z, 80 * k * z);
                continue;
            }
            int frame = act.moving ? int(act.anim * 8) % 4 : 0;
            S(act.x - 8, act.y - 15, sx, sy);
            auto sheet = a.sheets.find(act.sheet);
            if (sheet != a.sheets.end())
                r.sprite(sheet->second, {float(int(act.dir)) * 16, frame * 16.0f, 16, 16}, sx, sy, 16 * z, 16 * z);
        } else {
            const Lamp& l = lamps[it.idx];
            float sx, sy; S(l.x, l.y, sx, sy);
            r.rect(sx + 2 * z, sy + 6 * z, 2 * z, 18 * z, {0.36f, 0.22f, 0.14f});
            Color lamp = l.light > 0.01f ? Color{1.0f, 0.78f, 0.35f} : Color{0.35f, 0.38f, 0.42f};
            r.rect(sx, sy, 6 * z, 7 * z, lamp, 1.5f * z);
            r.rect(sx - 0.5f * z, sy - 1.5f * z, 7 * z, 2 * z, {0.2f, 0.13f, 0.1f}, 0.8f * z);
        }
    }
    if (!highlightId.empty())
        for (auto& act : actors)
            if (act.id == highlightId) {
                float bob = std::sin(time * 6) * 1.2f, sx, sy;
                S(act.x - 7, act.y - 30 + bob, sx, sy);
                r.sprite(a.emote, {0, 0, 14, 13}, sx, sy, 14 * z, 13 * z);
            }
}

void World::drawLights(VkContext& r, const Camera& cam, float time) {
    const float z = cam.zoom;
    if (tint.a > 0) r.rect(0, 0, r.width(), r.height(), tint);
    if (fog)
        for (int i = 0; i < 9; ++i) {   // drifting fog banks
            float x = std::fmod(time * (8 + i * 2) + i * 233.0f, r.width() + 600) - 300;
            float y = r.height() * (0.08f + 0.1f * i) + std::sin(time * 0.3f + i) * 20;
            r.rect(x, y, 320 * z / 3, 60 * z / 3, {0.92f, 0.94f, 1.0f, 0.18f}, 30 * z / 3, 25 * z / 3);
        }
    for (auto& l : lamps) {
        if (l.light < 0.01f) continue;
        float sx = std::floor((l.x - cam.x) * z), sy = std::floor((l.y - cam.y) * z);
        float flicker = 1.0f + 0.08f * std::sin(time * 9.0f + l.x);
        r.rect(sx, sy, 6 * z, 7 * z, {1.0f, 0.82f, 0.4f}, 1.5f * z, l.light * 10 * z * flicker);
    }
}

}  // namespace tw
