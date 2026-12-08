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
    Texture* props = nullptr;    // Cainos top-down props (32px art, drawn at half size)
    Texture* structs = nullptr;  // Cainos walls / arches
    Texture* foam = nullptr;     // Tiny Swords: 16 frames of 192x192 foam ring
    Texture* splash = nullptr;   // 9 frames of 192x192
    Texture* rocks[2] = {};      // 16 frames of 64x64
    Texture* adv[3][4] = {};     // player avatar: [idle, run, attack][down, up, left, right], 8 frames of 96x80
    std::map<std::string, Texture*> sheets, faces;   // by character folder name
    std::map<std::string, Texture*> animals;         // 2-frame animal sheets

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
        props = r.loadTexture(root + "/third_party/cainos_topdown/props.png");
        structs = r.loadTexture(root + "/third_party/cainos_topdown/struct.png");
        foam = r.loadTexture(root + "/third_party/tiny_swords/foam.png");
        splash = r.loadTexture(root + "/third_party/tiny_swords/splash.png");
        rocks[0] = r.loadTexture(root + "/third_party/tiny_swords/rocks2.png");
        rocks[1] = r.loadTexture(root + "/third_party/tiny_swords/rocks4.png");
        const char* anims[3] = {"idle_", "run_", "attack1_"};
        const char* dirs[4] = {"down", "up", "left", "right"};
        for (int an = 0; an < 3; ++an)
            for (int d = 0; d < 4; ++d) adv[an][d] = r.loadTexture(root + "/third_party/adventurer/" + anims[an] + dirs[d] + ".png");
        const std::pair<const char*, const char*> animalFiles[] = {
            {"Cat", "Cat/SpriteSheet.png"}, {"Chicken", "Chicken/SpriteSheetWhite.png"}, {"Dog", "Dog/SpriteSheet.png"},
            {"WildBoar", "WildBoar/SpriteSheet.png"}, {"Hamster", "Hamster/SpriteSheet.png"}, {"Cow", "Cow/SpriteSheetWhite.png"},
            {"Parrot", "Parrot/SpriteSheetRed.png"}, {"Frog", "Frog/SpriteSheet.png"}};
        for (auto& [n, f] : animalFiles) animals[n] = r.loadTexture(P(std::string("/Actor/Animal/") + f));
        faces["Cat"] = r.loadTexture(P("/Actor/Animal/Cat/Faceset.png"));
        faces["Parrot"] = r.loadTexture(P("/Actor/Animal/Parrot/FacesetRed.png"));
        for (const char* c : {"Boy", "Villager2", "Noble", "Child", "Woman", "Inspector", "Master", "Villager3", "Villager4",
                              "Villager5", "Caveman2", "Hunter", "Cavegirl2", "OldMan2", "Skeleton", "OldWoman"}) {
            sheets[c] = r.loadTexture(P(std::string("/Actor/Character/") + c + "/SpriteSheet.png"));
            faces[c] = r.loadTexture(P(std::string("/Actor/Character/") + c + "/Faceset.png"));
        }
    }
    std::string fontPath() const { return root + "/fonts/PixelifySans.ttf"; }   // OFL; the pack font drops thin strokes
};

}  // namespace tw
