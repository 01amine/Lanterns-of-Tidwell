#pragma once
#include "assets.hpp"
#include "progress.hpp"
#include <string>
#include <vector>

namespace tw {

constexpr float kTile = 16.0f;

struct Box { float x, y, w, h; bool hit(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };

enum class Dir { Down = 0, Up = 1, Left = 2, Right = 3 };

struct Actor {
    std::string id, name, sheet;   // sheet = character folder (also faceset) or "animal:<file>"
    float x = 0, y = 0;            // feet position in world pixels
    Dir dir = Dir::Down;
    float anim = 0;
    bool moving = false;
    bool talkable = true;
    bool animal = false;
    bool acting = false;           // swinging a tool (adventurer sheet only)
    // wandering
    bool wander = false;
    float homeX = 0, homeY = 0, radius = 40, tx = -1, ty = -1, wait = 0;
    // scripted walk target (cutscenes)
    float goX = -1, goY = -1;
};

struct Prop {
    const Texture* tex; Region src;
    float x, y, w, h;              // destination size (usually = src size)
    float sortY;
    Box solid;
    bool flip = false;
};

struct Exit { Box area; Zone to; float sx, sy; int needAct; std::string lockedBy, lockedMsg; };
struct Lamp { float x, y; int act; float light = 0; };

struct Camera { float x = 0, y = 0, zoom = 3; };

class World {
public:
    Zone zone = Zone::Village;
    int cols = 44, rows = 38;
    int seaRow = 999;
    int pierCol = -1, pierEndRow = -1;
    std::vector<Actor> actors;     // actors[0] is the player
    std::vector<Exit> exits;
    std::vector<Lamp> lamps;
    bool netFull = false;
    float reefHealth = 1.0f;       // Coral Beach visuals
    bool fog = false;
    float flood = 0;               // Last Tide: rows of shore under water
    struct Splash { float x, y, t = 0; };
    std::vector<Splash> splashes;  // one-shot water bursts (world pixels)
    void splashAt(float x, float y) { splashes.push_back({x, y, 0}); }
    Color tint{0, 0, 0, 0};        // ambient overlay (dusk, sunset...)

    void load(const Assets& a, Zone z, const Progress& p);
    void update(float dt, float time);
    bool walkable(float x, float y) const;
    void moveActor(Actor& act, float dx, float dy);
    Actor* find(const std::string& id);
    Actor& addActor(const std::string& id, const std::string& name, const std::string& sheet, float tx, float ty, Dir d);
    void draw(VkContext& r, const Assets& a, const Camera& cam, float time, const std::string& highlightId);
    void drawLights(VkContext& r, const Camera& cam, float time);   // after the tint
    const Exit* exitAt(float x, float y) const;

private:
    struct Tile { const Texture* tex = nullptr; Region src{}; };
    struct Theme { int bx, by; };
    std::vector<Tile> ground_, overlay_;
    std::vector<Prop> props_;
    std::vector<bool> water_;
    const Assets* assets_ = nullptr;
    Tile& g(int c, int r) { return ground_[size_t(r * cols + c)]; }
    void reset(int c, int r);
    void fill(Theme t, unsigned seed);
    void patch(Theme t, int c0, int r0, int c1, int r1);
    void road(Theme t, int c0, int r0, int c1, int r1);   // patch without rounded caps
    void sea(int row, bool sandy);
    void waterRect(int c0, int r0, int c1, int r1);
    void planks(int c0, int r0, int c1, int r1);
    void house(Region src, float tx, float ty);
    void tree(bool big, int variant, float tx, float ty);
    void rock(bool big, float tx, float ty);
    void decor(Region src, float tx, float ty, bool solid);
    void scatter(unsigned seed, int count, int kind, const std::vector<Box>& keepClear);
    void forestBorder(unsigned seed, const std::vector<Box>& gaps);
    void buildVillage(const Progress& p);
    void buildMarket(const Progress& p);
    void buildCliffs(const Progress& p);
    void buildReef(const Progress& p);
    void buildHill(const Progress& p);
    void buildCove(const Progress& p);
};

}  // namespace tw
