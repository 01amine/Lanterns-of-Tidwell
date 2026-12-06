#pragma once
#include "render/vk_context.hpp"
#include <map>
#include <string>

namespace tw {

// Paths relative to the asset root; all art is CC0 (Ninja Adventure by Pixel-boy & AAA).
inline const std::string kNinja = "/third_party/ninja_adventure/Ninja Adventure - Asset Pack";

struct Assets {
    std::string root;
    Texture* floor = nullptr;    // TilesetFloor (grass, dirt)
    Texture* water = nullptr;    // TilesetWater (sea, planks)
    Texture* house = nullptr;    // TilesetHouse
    Texture* nature = nullptr;   // TilesetNature (trees, rocks)
    Texture* dialog = nullptr;   // DialogBoxFaceset
    Texture* choice = nullptr;   // ChoiceBox
    Texture* fish = nullptr;
    Texture* shadow = nullptr;
    Texture* emote = nullptr;    // "!" bubble
    Texture* ripples = nullptr;
    Texture* boat = nullptr;
    Texture* net = nullptr;
    Texture* netFull = nullptr;
    Texture* crane = nullptr;
    std::map<std::string, Texture*> sheets, faces;   // by character folder name

    void load(VkContext& r, const std::string& assetRoot) {
        root = assetRoot;
        auto P = [&](const std::string& rel) { return root + kNinja + rel; };
        floor = r.loadTexture(P("/Backgrounds/Tilesets/TilesetFloor.png"));
        water = r.loadTexture(P("/Backgrounds/Tilesets/TilesetWater.png"));
        house = r.loadTexture(P("/Backgrounds/Tilesets/TilesetHouse.png"));
        nature = r.loadTexture(P("/Backgrounds/Tilesets/TilesetNature.png"));
        dialog = r.loadTexture(P("/Ui/Dialog/DialogBoxFaceset.png"));
        choice = r.loadTexture(P("/Ui/Dialog/ChoiceBox.png"));
        fish = r.loadTexture(P("/Items/Food/Fish.png"));
        shadow = r.loadTexture(P("/Actor/Character/Shadow.png"));
        emote = r.loadTexture(P("/Ui/Emote/emote1.png"));
        ripples = r.loadTexture(P("/Backgrounds/Animated/Water Ripples/SpriteSheet16x16.png"));
        boat = r.loadTexture(P("/Backgrounds/Vehicles/Boat.png"));
        net = r.loadTexture(P("/Backgrounds/Vehicles/FishNet.png"));
        netFull = r.loadTexture(P("/Backgrounds/Vehicles/FishNetFull.png"));
        crane = r.loadTexture(P("/Backgrounds/Vehicles/Crane.png"));
        for (const char* c : {"Boy", "Villager2", "Noble", "Child", "Woman", "Inspector", "Master"}) {
            sheets[c] = r.loadTexture(P(std::string("/Actor/Character/") + c + "/SpriteSheet.png"));
            faces[c] = r.loadTexture(P(std::string("/Actor/Character/") + c + "/Faceset.png"));
        }
    }
    std::string fontPath() const { return root + "/fonts/PixelifySans.ttf"; }   // OFL; the pack font drops thin strokes
};

}  // namespace tw
