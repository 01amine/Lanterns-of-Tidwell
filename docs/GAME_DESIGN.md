# Last Tide: Game Design and Game Theory

*Tidewell: Last Tide* is a short survival game in the spirit of social deduction. Three disasters hit the island of Tidewell one after another. You and six villagers have about **two and a half minutes per disaster** to prepare. One player is secretly a **saboteur**, and it may be you.

Every system in the game is a small, playable piece of game theory. You don't read definitions: you face a dilemma, make a choice, watch the result, and only then does a lesson card give the idea its name, using *your own* numbers.

---

## 1. The big picture

```mermaid
flowchart LR
    T([Title screen]) --> R{Roles drawn<br/>1 saboteur in 7}
    R -->|6 in 7| C[You are CREW]
    R -->|1 in 7| S[You are the SABOTEUR]
    C --> R1
    S --> R1
    R1["Round 1<br/>STORM"] --> R2["Round 2<br/>FLOOD"] --> R3["Round 3<br/>TSUNAMI"] --> E([End screen:<br/>who was the saboteur,<br/>what each strategy did])
    R1 -. town has 0 hearts .-> E
    R2 -. town has 0 hearts .-> E
```

| | Crew | Saboteur |
|---|---|---|
| **Goal** | Survive all three waves (or evacuate in round 3) | Make the town fall (0 hearts) |
| **Lose if** | The town runs out of hearts | You are voted out, or the town survives |
| **Tools** | Tasks, repairs, honest giving, good votes | Sabotage, low giving, misleading votes |

The town starts with **2 hearts**. A Storm or Flood that breaks through costs 1 heart. A Tsunami that breaks through costs 2.

---

## 2. Anatomy of a round

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Forecast
    Forecast --> Tasks: page closed
    Tasks --> Contribution: 75 s timer ends<br/>or someone rings the bell
    Contribution --> Meeting: you give 0-3 rations<br/>(auto 0 after 20 s)
    Meeting --> Gate: round 2
    Meeting --> Decision: round 3
    Meeting --> Wave: round 1
    Gate --> Wave
    Decision --> Wave
    Wave --> Lesson: about 4 s animation
    Lesson --> Forecast: next round
    Lesson --> [*]: last round, or town fell
```

| Phase | Time | What you do | Concept |
|---|---|---|---|
| **Forecast** | read | See the disaster's probability distribution | Probability, expected value |
| **Tasks** | 75 s | Run to stations, press **E**, repair red ones | Cooperation under noisy information |
| **Contribution** | ≤ 20 s | Secretly give 0-3 rations to the shelter | Payoff matrix, dominant strategy, public goods |
| **Meeting** | ≤ 35 s | Read the arguments and vote (keys 1-7) | Bayes' rule, strategies as personalities |
| **Gate** *(Flood)* | ≤ 20 s | Seal the great gate together, or protect your house | Stag Hunt, Nash equilibria, coordination |
| **Decision** *(Tsunami)* | ≤ 20 s | Stay and fortify, or evacuate | Expected value, decision trees |
| **Wave** | about 4 s | Watch the water rise | A random draw from the forecast |
| **Lesson** | read | A journal card that uses your round's numbers | Names the concept you just lived through |

Timers pause while a dialogue or a page is open.

### What decides whether a wave holds

```mermaid
flowchart TD
    S[Safety meter 0-100] -->|÷ 10| D((DEFENSE))
    G[Rations given by everyone] -->|× 3 ÷ players alive| D
    F[Flood gate sealed?] -->|+6, or +0.4 per house sandbagged| D
    X[Saboteur exiled?] -->|+2| D
    D --> W{Defense ≥<br/>wave strength?}
    Th[Wave strength<br/>random draw from forecast] --> W
    W -->|yes| H[HELD]
    W -->|no| B[BROKE: lose hearts]
```

**Safety** moves in real time during the task phase:

| Event | Effect on Safety |
|---|---|
| Time passing | −0.45 per second |
| Each broken station | an extra −0.8 per second |
| You finish a task | +7 |
| A villager finishes a task | +2.5 (the saboteur's tasks are fake: +0) |
| Anyone repairs a station | +4 |
| You exile the saboteur | +15 |
| You exile an innocent | −10 |

After a task, a station is "fine" for 12 seconds (10 after a repair). That stops everyone from farming the same station.

---

## 3. The actors

You play the red-scarfed **adventurer**. The six villagers each play a **classic strategy from repeated game theory**. Their strategy decides how much they give, how they vote and whether they trust the gate.

```mermaid
classDiagram
    class Strategy {
        <<repeated game>>
        decide(myHistory, villageHistory) Share or Hoard
    }
    class Bram { Copycat / Tit-for-Tat }
    class Silas { Always Hoard }
    class Pip { Always Share }
    class Marta { Grudger / Grim Trigger }
    class Fennick { Detective }
    class OldOdo { Forgiver / Tit-for-Two-Tats }
    Strategy <|-- Bram
    Strategy <|-- Silas
    Strategy <|-- Pip
    Strategy <|-- Marta
    Strategy <|-- Fennick
    Strategy <|-- OldOdo
```

| Villager | Strategy | Giving to the shelter | Voting at meetings | At the flood gate |
|---|---|---|---|---|
| **Bram** | Copycat (Tit-for-Tat) | Does what the village did last round | Follows *your* last vote; otherwise votes if P > 40% | Comes if *you* gave ≥ 2 |
| **Silas** | Always Hoard | Never gives | Always votes for the favourite, however weak the odds | Comes only if trust ≥ 60% |
| **Pip** | Always Share | Always gives | Skips unless P > 60% | Always comes |
| **Marta** | Grudger (Grim Trigger) | Gives until the village hoards once, then never again | Votes for whoever was seen at the most sabotages | Comes unless the village has ever hoarded |
| **Fennick** | Detective | Probes first, then exploits pushovers or copies | Votes if Bayes gives P > 35%; quotes the maths | Comes if trust ≥ 50% |
| **Old Odo** | Forgiver (Tit-for-Two-Tats) | Gives unless the village hoarded twice in a row | Needs two sightings *and* P > 45% | Always comes |

"Share" becomes a gift of 2-3 rations and "Hoard" a gift of 0-1. The village counts as having *shared* in a round if the average gift was at least 1.5.

**The saboteur** can be any of the six (or you). An AI saboteur:
- gives 0-1 rations and always sandbags its own house at the gate,
- breaks a station about every 18-25 s (13-20 s in the Tsunami), choosing **uniformly at random**,
- fakes tasks and repairs now and then to look busy, and lies about where it was half the time,
- at meetings, blends in ("Let's not rush") when nobody looks guilty, and otherwise blames the most suspicious innocent.

**Talking:** walk up to a villager during the task phase and press E to ask where they were. Innocent villagers tell the truth.

---

## 4. The game theory, concept by concept

### 4.1 Round 1, Storm: payoff matrix and dominant strategy

Each player has **3 rations**. Every ration you keep is 1 point for you. Every ration you give goes into the shelter, where the store is **multiplied by 3 and shared by all 7 players**.

Your payoff = (3 − what you gave) + 3 × (everyone's total) ÷ 7

This is the **payoff matrix (la matrice de gains)** shown on screen: your points, depending on what you and everyone else do.

| | **Others give all** | **Others keep all** |
|---|---|---|
| **You give 3** | **9.0** | 1.3 |
| **You keep 3** | 10.7 ⬅ | 3.0 ⬅ |

- Whatever the others do, **keeping pays you more** (10.7 > 9.0 and 3.0 > 1.3). Keeping is a **dominant strategy**.
- But if *everyone* follows it, everyone gets **3.0**, while all-give would have given everyone **9.0**.

That's the **prisoner's dilemma** with seven players, a **public-goods game**: *what is smart for one is foolish for all.* The twist is that the shelter also adds to the town's defense. Your selfish points come out of the wall that keeps you alive.

```mermaid
flowchart LR
    A[Each player:<br/>give or keep?] --> B{Others give?}
    B -->|yes| C["keep: 10.7 > give: 9.0"]
    B -->|no| D["keep: 3.0 > give: 1.3"]
    C --> E[Keeping always wins for ME]
    D --> E
    E --> F[Everyone keeps: 3.0 each<br/>weak shelter, wave breaks]
    F -.->|but all-give was 9.0 each| G((The dilemma))
```

**The repeated-game part:** the villagers remember. A round of hoarding makes Marta stop giving for good, makes Bram copy you, and lowers the trust everyone uses at the Flood gate. Round 1 decides how round 2 goes.

### 4.2 The meeting: Bayes' rule

The suspicion panel shows **P(saboteur | all the clues so far)** for every player. It's updated with **Bayes' rule**, the same way Fennick explains it in-game.

1. **Prior:** before any clue, everyone is equally likely: 1/7 ≈ 14%.
2. **Clue:** when a station is sabotaged, everyone within range is "seen nearby".
3. **Likelihoods:**

| Clue about person *j* | P(clue if *j* is guilty) | P(clue if *j* is innocent) |
|---|---|---|
| Seen near a sabotage | 0.9 | 0.3 |
| Seen repairing a station | 0.3 | 0.8 |

4. **Update:** multiply each hypothesis by its likelihood, then rescale so the total is 100%.

**Worked example.** The east wall is sabotaged and only Pip is seen nearby:

$$P(\text{Pip} \mid \text{seen}) = \frac{0.9 \times \tfrac17}{0.9 \times \tfrac17 + 0.3 \times \tfrac67} = \frac{0.9}{2.7} = 33\%$$

If Pip *and* Old Odo are both seen, the same evidence is shared: each goes to 0.9 / (0.9·2 + 0.3·5) = **27%**. That's one clue, but weaker for each of them.

```mermaid
sequenceDiagram
    participant W as East sea wall
    participant V as Village (Bayes)
    participant P as Suspicion panel
    W->>V: SABOTAGED! Seen nearby: Pip
    V->>V: Pip × 0.9, everyone else × 0.3
    V->>V: rescale to 100%
    V->>P: Pip 33%, others 11% each
    Note over P: One sighting is evidence,<br/>not proof: 2 in 3 it's someone else
    W->>V: Marta repaired the wall
    V->>V: Marta × 0.3, everyone else × 0.8
    V->>P: Marta's share drops
```

**Seen or not:** the saboteur is only listed if *someone else* is within range. A careful saboteur (you, or the AI by luck) can strike unseen, and then the clue says nothing. Voting someone out who turns out innocent sets their probability to 0, and everyone else's goes up.

**Votes:** each villager applies its strategy to these numbers (see the table in section 3). The player with the most votes is exiled, but only if they beat the number of skips with no tie.

### 4.3 Round 2, Flood: the Stag Hunt and Nash equilibria

The river is rising. Each player chooses:
- **Seal the great gate.** It works only if **all but one** of the living players come. Then the town gets +6 defense and each person at the gate gets 6 points.
- **Sandbag your own house.** A safe 3 points, whatever anyone else does.

| | **Others: gate** | **Others: house** |
|---|---|---|
| **You: gate** | **6** | 0 |
| **You: house** | 3 | 3 |

This is the **Stag Hunt**. It has no dominant strategy and **two Nash equilibria**:

```mermaid
flowchart LR
    subgraph EQ1["Equilibrium A: everyone at the gate"]
        a1[Each gets 6] --> a2[Switching to house gives 3:<br/>nobody wants to switch]
    end
    subgraph EQ2["Equilibrium B: everyone at home"]
        b1[Each gets 3] --> b2[Switching to gate gives 0:<br/>nobody wants to switch]
    end
    EQ1 ---|better for all| X((Which one<br/>do we land in?))
    EQ2 ---|safer for each| X
```

A **Nash equilibrium** is a situation where nobody gains by changing their choice *alone*. Both are stable, and only one is good. Which one happens depends on **trust**: what you expect the others to do.

If *q* is the chance that the others come to the gate:

- gate pays **6q**, house pays **3**
- gate is the better bet when 6q > 3, so when **q > 50%**

The game shows a **trust signal**, the share of rations the village gave in the Storm. A generous round 1 makes Silas and Fennick come to the gate. A greedy one sends them home. The saboteur always stays home, so **exiling the saboteur in round 1 makes the gate much easier**.

### 4.4 Round 3, Tsunami: probability, expected value and mixed strategies

**The forecast** is a probability distribution over the wave's strength:

| Disaster | Distribution | Expected strength |
|---|---|---|
| Storm | 60% → 6, 30% → 10, 10% → 14 | 8.2 |
| Flood | 50% → 9, 35% → 13, 15% → 17 | 11.6 |
| Tsunami | 40% → 11, 40% → 15, 20% → 20 | 14.4 |

**P(the wave is held)** = the sum of the probabilities of every strength at or below your defense. Before the Tsunami, Fennick asks you for this number.

**The decision tree:**

```mermaid
flowchart LR
    D{Stay or<br/>evacuate?} -->|STAY| C((chance))
    C -->|"p = P(held)"| W["town saved<br/>+30"]
    C -->|"1 − p"| L["town breaks<br/>0, lose 2 hearts"]
    D -->|EVACUATE| S["everyone safe, town abandoned<br/>+12 for sure"]
```

$$EV(\text{stay}) = p \times 30 + (1-p) \times 0 \qquad EV(\text{evacuate}) = 12$$

**Expected value** = the sum of (probability × payoff). Staying is the better bet when 30p > 12, so when **p > 40%**. With a defense of 15 against the Tsunami, p = 80% and EV(stay) = 24, so stay. With a defense of 10, p = 0% and EV(stay) = 0, so evacuate. You get the best star for picking the higher-EV option *whatever the dice then do*. A good decision isn't the same as a lucky outcome.

**Mixed strategies.** The AI saboteur picks its targets **uniformly at random**. That's a mixed strategy: if nobody can predict you, nobody can guard the right place. If *you* are the saboteur, Fennick runs a pattern predictor on the stations you hit and goes to stand guard where you usually strike. The lesson card shows how many of your sabotages he predicted. Patterns get exploited; randomness doesn't.

---

## 5. Learning and assessment

The game tests understanding through play rather than a separate quiz:

```mermaid
flowchart TD
    Q1["Storm: 'Whatever the others do,<br/>which choice pays YOU more?'"] --> M1[Dominant strategy<br/>Prisoner's dilemma<br/>Public goods]
    Q2["Flood: 'Above what chance that others<br/>come is the gate the better bet?'"] --> M2[Coordination<br/>Nash equilibrium]
    V[Voting out the real saboteur] --> M3[Bayes' rule]
    Q3["Tsunami: 'What is the probability<br/>our defense holds?'"] --> M4[Probability]
    Dc[Picking the higher-EV option] --> M5[Expected value]
    Sb[As saboteur, staying unpredictable] --> M6[Mixed strategies]
    M1 & M2 & M3 & M4 & M5 & M6 --> MM[(Mastery map: 0-3 stars<br/>per concept, saved across runs)]
```

- The **mastery map** (J / Tab) keeps your best stars per concept across runs.
- Every decision is written to `telemetry.jsonl` in the app's data folder (contributions, votes with the probability you voted on, gate choices, sabotages, wave results), for anyone who wants to study how players learn.

---

## 6. How the code fits together

```mermaid
flowchart TB
    subgraph Engine["engine/ (C++20, SDL3, Vulkan)"]
        VK[render: VkContext, Font]
        AU[audio: miniaudio]
        WIN[platform: window, input]
    end
    subgraph Sim["game/sim/ (pure rules, unit tested)"]
        STR[strategies: Copycat, Grudger...]
        GAM[games: Game2x2, Nash, PatternPredictor]
        SUR["survival: Threat, PublicGoods,<br/>Suspicion (Bayes), floodGates, evStay"]
    end
    subgraph Game["game/"]
        MAIN[main.cpp: title, input, camera, records]
        MATCH[survival/match.cpp:<br/>phase state machine, AI, HUD, panels]
        WORLD[world.cpp: village map, actors,<br/>water, foam, splashes]
        UI[ui.cpp: dialogue, pages, buttons]
    end
    MAIN --> MATCH
    MATCH --> SUR & STR & GAM
    MATCH --> WORLD & UI
    WORLD --> VK
    UI --> VK
    MAIN --> AU & WIN
    TESTS[tests/sim_tests.cpp] --> Sim
```

| File | Role |
|---|---|
| `game/sim/survival.{hpp,cpp}` | Every rule with a number in it: threats, public-goods payoffs and matrix, the Bayes suspicion model, the Stag Hunt and its threshold, expected value |
| `game/sim/strategies.*` | The six villager strategies (plus Random) |
| `game/sim/games.*` | 2×2 games, pure Nash equilibria, dominance, the pattern predictor |
| `game/survival/match.*` | One run: roles, phases, villager AI, sabotage and witnesses, votes, gate, decision, waves, lesson cards, HUD |
| `game/world.*` | The village map, actor movement and drawing, shoreline foam, rising flood, splashes |
| `game/main.cpp` | Title screen, records screen, player input and camera |
| `tests/sim_tests.cpp` | Checks the maths: keeping is dominant, Bayes posteriors (e.g. exactly 1/3), threat EVs, the Stag Hunt's two equilibria and 50% threshold |

### Running it

```sh
cmake -B build && cmake --build build
./build/tidewell                                       # play
ctest --test-dir build                                 # rule tests
TW_DEBUG_ROLE=saboteur TW_TASK_TIME=25 ./build/tidewell   # quick test as the saboteur
```

**Controls:** WASD or click to move · **E / Space** for tasks, talking and the main button on panels · **1-7** to vote · **J / Tab** for records.

---

## 7. Credits

- **Ninja Adventure** by Pixel-boy & AAA (CC0): village tiles, villagers, music, sounds
- **Pixel Art Top Down - Basic** by Cainos: station props (walls, crate, barrel, pillar)
- **FREE Adventurer 2D Pixel Art**: the player avatar
- **Tiny Swords** by Pixel Frog: water foam, splashes, rocks in the sea
- **Pixelify Sans** (OFL): the font
