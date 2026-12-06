# 🏮 Lanterns of Tidewell

*A cozy pixel-art adventure where you learn game theory without noticing.*

Tidewell is a small island village whose lanterns don't burn on oil. They burn on **trust**.
Grandma Ysolde, the old keeper, has vanished at sea, and the lanterns are going dark one by one.
You play **Wren**, her grandchild. You have to relight them by helping the villagers settle their quarrels.

Every quarrel is a **game** in the game-theory sense. You never read a definition.
You *live* the situation, make choices and see the results. Only afterwards does a page of Ysolde's journal give the idea its name.

---

## Who it's for

People with **no higher education and no prior knowledge of game theory**, roughly 14–22 years old: high-school students, young workers, mobile and casual gamers.
They learn by doing, have short attention spans and play on phones. So the game has:

- one-thumb or one-key controls (walk, talk, choose),
- chapters shorter than 5 minutes,
- no formulas and no jargon until the end of a chapter,
- characters with personalities instead of abstract "Player 1 / Player 2".

## How it teaches: "feel it first, name it later"

1. **Live it.** You face a real dilemma with real stakes (fish, bread, the village's safety).
2. **See it.** The consequences show up on the map and in a simple board that fills in *as you play*. Nothing is given in advance.
3. **Name it.** Only then does a journal page appear: *"Scholars call this the Prisoner's Dilemma."* By that point the name just labels something you already understand.
4. **Prove it.** Small puzzles check that you can recognise the same game in a different setting.

### The villagers *are* the strategies

| Villager | Personality | Strategy name in game theory |
|---|---|---|
| **Bram**, the fisherman | Honest, but returns what you give him | Tit-for-Tat / Copycat |
| **Silas**, the merchant | Always takes the clever, selfish option | Always Defect |
| **Pip**, the kid | Trusts everyone | Always Cooperate |
| **Marta**, the baker | Cheat her once and she never forgives | Grudger (Grim Trigger) |
| **Fennick**, the scholar | Tests you first, then decides | Detective |
| **Old Odo**, the monk | Forgives a mistake or two | Tit-for-Two-Tats |

When players learn "how to deal with Marta", they are learning how a strategy behaves in a repeated game, without being told.

## The lanterns (the concepts covered)

All seven chapters are playable. Each one takes place in its own area of the island, which opens up as you relight lanterns.

| Act | Story | Concept the player discovers |
|---|---|---|
| **1. The Harbor** (village pier) | Bram and Silas share one fishing net. Each dawn you put all your fish in the shared basket or hide some under your tarp. | **Prisoner's Dilemma**, **dominant strategy**: hiding is better for you whatever the other person does, but if everyone hides, everyone goes hungry. |
| **2. The Market** (Market Street) | Five market days trading with Bram, Marta, Fennick and Silas, who remember what you did. Then you bet shells on a live season tournament. | **Repeated games**, **reputation**, why **Tit-for-Tat** works |
| **3. The Fog** (Fog Cliffs) | Lantern signals across a chasm. The fog flips your green to red. You signal with unforgiving Marta, then forgiving Odo, then predict a foggy tournament. | **Noise and forgiveness**: pure revenge breaks down, a little forgiveness wins |
| **4. The Reef** (Coral Beach) | Eight seasons choosing how many nets to cast while the coral visibly greys. Then you propose a rule (none, honour system, or a fine) and replay. | **Tragedy of the commons**, public goods, rules and fines |
| **5. The Hill** (Twin Farms) | Two hunters: chase the great boar together, or catch rabbits safely alone. Then a real-time boat race at a narrow bridge, where you can throw away your oars. | **Stag Hunt** (coordination, several **Nash equilibria**), **Chicken** (commitment, credible threats) |
| **6. Finale** (Pirate Cove) | Captain Rook offers splits of a treasure, opens a growing "centipede" chest, then tries to guess where you hide the compass. He learns your habits. | **Ultimatum game**, **backward induction**, **mixed strategies** (being unpredictable) |
| **7. Epilogue** | "Tidewell Evolves": a sandbox where you change the island's rules and watch which personalities spread. | **Evolutionary game theory**: *the rules of the game shape how people behave* |

### Example: what Act 1 feels like

- Night 1: you fish with Bram. He always shares. Do you?
- Night 2: you fish with Silas. He always hides…
- A **"Harbor tally board"** with four "?" squares fills in each time you experience an outcome:

  |               | they share         | they hide          |
  |---------------|--------------------|--------------------|
  | **you share** | you 3, them 3      | you 0, them 5      |
  | **you hide**  | you 5, them 0      | you 1, them 1      |

- Silas whispers: *"Look. If they share, hiding gets you 5 instead of 3. If they hide, hiding gets you 1 instead of 0. Hiding ALWAYS wins."* The board highlights each column as he speaks.
- Bram answers: *"And when every boat is that clever, everyone gets 1 fish instead of 3. That's why the lantern went out."*
- Only now does the journal page appear: **"The Trap of the Clever: what is smart for one can be foolish for all."**

The player has just found a **dominant strategy** and the **Prisoner's Dilemma** on their own.

## How we check that players really understood

Learning is measured **through the game**, not with a separate test:

- **Stealth assessment:** every decision is logged. For example, did the player keep trusting Silas, or adapt?
- **Prediction questions:** before an outcome is revealed, the player predicts it ("A stranger meets Silas once. What does Silas do?"). Correct predictions show understanding, not luck.
- **Transfer questions:** the same game in a different setting ("Two students share a school project. Slacking is easier, but if both slack the project fails. Have you seen this before?"). Recognising the structure is the real proof of learning.
- **Journal stars:** each chapter ends with a 0–3 star rating based on these answers.
- **Retention:** the epilogue's "Night Market" mixes riddles from every chapter to see what players still remember.
- **Mastery Map:** the journal (J / Tab) shows the stars earned for each of 15 concepts.

All events are saved as JSON lines in `~/Library/Application Support/Tidewell/Lanterns/telemetry.jsonl` (macOS), ready for analysis in the project report.

---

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
