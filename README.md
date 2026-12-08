# 🌊 Tidewell: Last Tide

*A fast survival game in the spirit of social deduction, where you learn game theory by trying to stay alive.*

A storm, a flood and a tsunami are about to hit the island of Tidewell. You and six villagers have about **2 minutes per disaster** to prepare.
One player is secretly a **saboteur** who wants the town to drown, and it might be you.

📘 **Full design and game theory guide, with diagrams:** [docs/GAME_DESIGN.md](docs/GAME_DESIGN.md)

## A round (about 2.5 minutes)

1. **Tasks (real time).** Run between glowing stations (sea walls, food store, boats, bell) and press **E**. Sabotaged stations turn red: repair them. Anyone close to a sabotage is "seen nearby".
2. **The shelter store (secret contribution).** Everyone secretly gives 0-3 rations. Kept rations are your points; given ones are multiplied ×3 and shared by all. A live **payoff matrix (la matrice de gains)** shows the trap.
3. **Emergency meeting.** Villagers argue according to their strategy, and you vote someone out. The suspicion panel shows **P(saboteur | clues)**, updated with **Bayes' rule** after every clue.
4. **The wave.** Its strength is drawn from a forecast **probability distribution**. It holds if Safety/10 + Shelter (+ Gate) is at least that strength.

| Round | Dilemma | Concept |
|---|---|---|
| Storm | Give rations to the shelter, or keep them? | Payoff matrix, **dominant strategy**, prisoner's dilemma / public goods |
| Flood | Seal the great gate together, or sandbag your own house? | **Stag Hunt**, two **Nash equilibria**, trust and coordination (gate is better if P(others come) > 50%) |
| Tsunami | Stay and fortify, or evacuate for a sure thing? | **Probability**, **expected value** (decision tree), **mixed strategies** (the saboteur strikes at random; a predictable saboteur gets caught) |

Each round ends with a short lesson card that uses *your* numbers, and a quick prediction question feeds the mastery map (J / Tab).

## The villagers are strategies

| Villager | Strategy |
|---|---|
| Bram | Copycat (Tit-for-Tat): does what the village did last round |
| Silas | Always Hoard: never gives, always votes for the favourite |
| Pip | Always Share: trusts everyone, hates voting |
| Marta | Grudger: never forgives anyone seen at a sabotage |
| Fennick | Detective: votes when the Bayes number is high enough, and learns a saboteur-player's habits |
| Old Odo | Forgiver: needs two pieces of evidence |

Roles are random every run, and the end screen reveals the saboteur and what each strategy did.

Debug: `TW_DEBUG_ROLE=crew|saboteur` starts a run immediately, and `TW_TASK_TIME=25` shortens the task phase.

## Technology

- **C++20** with a **custom Vulkan 1.3 engine** (dynamic rendering, a pixel-perfect sprite renderer, signed-distance-field shapes for glows and UI, a TrueType text renderer)
- **SDL3** for windows, input (keyboard, mouse, touch) and platform support: Windows, Linux, macOS and iOS (through **MoltenVK**), Android
- A **game-theory simulation core** (`game/sim/`), kept separate from rendering and **unit-tested**. It includes the strategies, tournaments, evolution and the reef model.

```
engine/   platform (SDL3 window/input) · render (Vulkan context, font) · audio (miniaudio)
game/     world (6 zones, actors) · ui (dialogue, pages, boards, buttons) · acts (one file per chapter) · sim (game theory)
assets/   shaders · fonts · third_party art
tests/    simulation tests (e.g. "cheaters die out when games are long")
docs/     story bible
```

### Build and run (macOS)

```sh
brew install cmake sdl3 molten-vk vulkan-loader vulkan-headers shaderc vulkan-validationlayers
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build      # simulation tests
./build/tidewell
```

On Linux and Windows, install the Vulkan SDK and SDL3, then run the same CMake commands.

**Controls:** WASD or arrow keys to walk · **E / Space** to talk or continue · **1 / 2 / 3** or click to choose · click or tap the ground to walk, or a character to talk · **J / Tab** journal. Progress is saved automatically.

## Credits

- Art, characters and UI: **[Ninja Adventure](https://pixel-boy.itch.io/ninja-adventure-asset-pack)** by Pixel-boy & AAA (CC0)
- Music and sounds: Ninja Adventure (CC0) · audio playback: [miniaudio](https://miniaud.io)
- Font: **[Pixelify Sans](https://fonts.google.com/specimen/Pixelify+Sans)** (SIL Open Font License)
- Inspiration: Nicky Case's *The Evolution of Trust* and Robert Axelrod's *The Evolution of Cooperation*
