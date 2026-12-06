#pragma once
#include "assets.hpp"
#include <functional>
#include <string>
#include <vector>

namespace tw {

constexpr float kTile = 16.0f;

struct Box { float x, y, w, h; bool hit(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };

enum class Dir { Down = 0, Up = 1, Left = 2, Right = 3 };

struct Actor {
    std::string id, name, sheet;   // sheet = character folder (also faceset)
    float x = 0, y = 0;            // feet position in world pixels
    Dir dir = Dir::Down;
    float anim = 0;
    bool moving = false;
    bool talkable = true;
};

struct Prop {                      // anything drawn y-sorted: houses, trees
    const Texture* tex; Region src;
    float x, y;                    // top-left in world px
    float sortY;                   // world y used for depth
    Box solid;                     // collision footprint (w=0 for none)
};

struct Camera { float x = 0, y = 0, zoom = 3; };

class World {
public:
    int cols = 44, rows = 38;
    int seaRow = 21;
    int pierCol = 21;              // pier occupies pierCol..pierCol+2
    int pierEndRow = 26;
    std::vector<Actor> actors;     // actors[0] is the player
    Box lanternPost{0, 0, 0, 0};
    float lanternLight = 0.0f;     // 0 = dark, 1 = fully lit
    bool netFull = false;          // the shared basket has fish in it

    void build(const Assets& a);
    bool walkable(float x, float y) const;
    void moveActor(Actor& act, float dx, float dy);
    Actor* find(const std::string& id);
    void draw(VkContext& r, const Assets& a, const Camera& cam, float time, const std::string& highlightId);
    Box bounds() const { return {0, 0, cols * kTile, rows * kTile}; }

private:
    struct Tile { const Texture* tex = nullptr; Region src{}; };
    std::vector<Tile> ground_;     // cols*rows
    std::vector<Tile> overlay_;    // pier planks etc.
    std::vector<Prop> props_;
    std::vector<bool> water_;
    Tile& g(int c, int r) { return ground_[r * cols + c]; }
    void addHouse(const Assets& a, Region src, float tx, float ty);
    void addTree(const Assets& a, bool big, int variant, float tx, float ty);
    void scatterDecor(const Assets& a);
    bool freeForDecor(int c, int r) const;
};

}  // namespace tw
