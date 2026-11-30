# COMP345_Tower_Defense_Game
Team project for Concordia University course COMP 345: **final delivery**.
It also contains Assignments #1, #2 and #3. Assignment 2 adds the Observer pattern to the map,
towers and critters (see *Observer pattern* below). Assignment 3 adds the Strategy, Factory and
Decorator patterns (see *Design patterns (Assignment 3)* below).

### Project status

Working in this delivery:
- **Map:** choose a map (random or hand-built), or draw your own in the **map editor**;
  `Map::isValid()` checks the map rules. One critter per path cell.
- **Game:** starting currency, wave-based play started by the player, critters that get
  stronger every wave, game over when too many critters reach the exit (hearts).
- **Towers:** four kinds (direct, area damage, slowing, sniper) with different costs; buy, place on
  scenery, upgrade and sell; each tower detects, selects and shoots critters in range.
- **Critters:** four kinds, including a **Boss** from wave 5; coins for each kill, coins stolen at the exit.
- **Inspecting characteristics:** the shop shows every tower kind's stats and greys out the ones
  the player cannot afford; the sidebar shows the critters of the next wave, and the details of
  any tower or critter clicked on the map or pointed at in the sidebar.

Known limitations and possible future work:
- Maps made in the editor last until the program is closed; they are not saved to files.
- With **Overlap** off, a critter that catches up with a slower one waits behind it, so a line of
  critters can move at the speed of its slowest one. Waves send the fastest kinds first to limit this.
- Shots are instant: there are no projectiles drawn flying from the tower to its target.

## Team Members

Joshua Indig 40341964
Varak Mikirditsian 40236686
Jose David Torres 40330646
John-Clarence Prosper 40319904

## Setup Instructions

### Windows option (one command)

Prerequisites (once): **CMake** and a C++ compiler — e.g. [Visual Studio 2022](https://visualstudio.microsoft.com/) with **"Desktop development with C++"**, or `winget install Kitware.CMake` plus MinGW / Build Tools.

Then from the project folder:

```powershell
.\run.ps1
```

Or double-click `run.bat`.

That configures, builds, and launches the game. The first run downloads SFML automatically (needs internet); later runs are faster.

Manual CMake (same result):

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\bin\Release\towerdefense.exe
```

(`run.ps1` still finds the exe if your generator puts it elsewhere.)

### Linux or WSL (Ubuntu)

**Option 1 — g++ with the system SFML** (quickest):

```bash
sudo apt install g++ libsfml-dev
g++ -std=c++17 -Wall -Isrc $(find src -name '*.cpp') -o towerdefense -lsfml-graphics -lsfml-window -lsfml-system
./towerdefense
```

`$(find src -name '*.cpp')` compiles every source file in `src/`, so the command
still works when files are added. Run it from the project folder.

**Option 2 — CMake** (same build as Windows; downloads and compiles SFML 2.6.1 the first time):

```bash
sudo apt install cmake g++ git libudev-dev libx11-dev libxrandr-dev libxcursor-dev libxi-dev libgl-dev libfreetype-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/bin/towerdefense
```

The `apt` packages are needed to compile SFML from source. The first build takes a
few minutes; after a code change only `cmake --build build -j` is needed.

### Running the tests

`tests/tests.cpp` checks the game rules of the map, towers, critters and waves,
including the tower, map and critter observers (Assignment 2), the critter factory,
the targeting strategies and the tower decorators (Assignment 3), and the Boss critter, the
Sniper tower and `operator<<` for towers and critters
(296 checks). It is a separate program and does not need SFML or a screen.

```bash
# With CMake (after building as above)
./build/bin/tests                        # Windows: .\build\bin\Release\tests.exe
ctest --test-dir build --output-on-failure

# Or with g++ only
g++ -std=c++17 -Wall -Isrc tests/tests.cpp src/Map/*.cpp src/Tower/*.cpp src/Observer/*.cpp \
    src/Critter/Critter.cpp src/Critter/CritterGroupGenerator.cpp src/Critter/CritterFactory.cpp -o tests_run
./tests_run
```

Every check prints `PASS` or `FAIL`; the last line shows how many passed.

### Documentation

The code is documented with Doxygen; this README is the main page.

```bash
doxygen docs/Doxyfile        # run from the project folder
```

Then open `docs/html/index.html` in a browser.

### Controls

Everything is in-game menus (no console prompts):

1. **Start screen** — choose a **map** with the `<` `>` arrows: **RANDOM** (a random path on the
   rows/columns you set) or one of four hand-built maps (EASY BEND, SNAKE, ZIGZAG, SPIRAL).
   Optional fullscreen, then click **Start Game**.
   **Map Editor** lets you draw your own map: with RANDOM chosen it starts from a blank map of
   the rows/columns you set, otherwise from a copy of the chosen map. Pick a tool (**Path**,
   **Entry**, **Exit**, **Erase**) and click or drag on the cells; right click erases. There is at
   most one entry and one exit: placing a new one moves it. The sidebar shows whether the map is
   **VALID** (`Map::isValid()`) or what is missing, and warns about path cells critters never walk
   on. **Save** adds the map to the start menu as CUSTOM 1, CUSTOM 2, …; **Play this map** saves
   it and starts a game on it. Saved maps last until the program is closed.
   **Demos** opens a screen with every assignment's driver:
   **Map Rules** shows seven hand-built maps (one valid, six that each break one map
   rule) with the result of `Map::isValid()`; use Prev/Next or the arrow keys, Esc to go back.
   **Map Observer** opens a window with a `MapObserver` attached to a map. Each key
   changes the map and the observer redraws it (the console counts the updates):
   **P** place a tower, **M** move it, **R** remove it, **C** switch a cell between scenery
   and path, **N** assign a new map, **Esc** go back. A change that is not allowed
   (e.g. placing a second tower on the same cell) leaves the map unchanged and causes no update.
   **Critter Observer** opens a window with a `CritterObserver`: **A** add a critter,
   **R** remove one, **D** damage the first, **M** move them along the path, **Esc** go back.
   Each change redraws the window and prints the critter view in the console.
   **Critter Factory** shows the waves `CritterFactory` creates: for wave *n*, how many critters
   of each kind, their hit points, speed, reward and coins stolen, the total hit points, and
   every critter in the order it enters; **Left** / **Right** change the wave, **Esc** go back.
   **Tower Strategy** shows four Direct towers on a small map, each on a different targeting
   strategy, and four critters that do not move. A line goes from each tower to the critter its
   strategy picks; the sidebar lists the towers' strategies and the critters' hit points. Click a
   tower (or **Left** / **Right**) to select it, **S** changes its strategy, **Esc** go back.
   **Tower Decorator** shows one Direct tower shooting a line of five critters. Each key wraps the
   tower in a decorator while it runs: **U** level up, **S** splash, **B** burning, **F** freezing;
   the sidebar shows its level, power, range and effects. **R** resets the tower and critters,
   **Esc** go back. The console prints the tower after every change.
2. **Shop** (right panel) — one row per tower kind with its price, range, power and shots per
   second. Scroll it with the **mouse wheel**. Click a row, then a green scenery cell to place the
   tower. A tower the player cannot afford is greyed out and cannot be bought. Point at a row to
   see the tower's full description in the details area.
3. **Select tower** — click it on the map: the details area shows its level, range, power and
   rate of fire, with **Upgrade** and **Sell**.
   **Target** changes which critter it shoots (the button shows the current strategy), and
   **Splash** / **Burn** / **Freeze** buy a special effect for it (see *Towers* below); the price
   is under each button, and a bought effect says OWNED.
   Click a **critter** on the map to see its kind, level, hit points, speed, strength, reward and
   the coins it would steal.
4. **Next wave** — under the hearts, one icon per critter kind with how many are coming in the next
   wave. Point at an icon to see that kind's characteristics.
   **Start Wave** — sidebar button; critters enter one per second. While a wave runs the
   sidebar shows how many critters are left; when it ends, the button returns for the next, harder wave.
   The game starts with **3 hearts**, and they last the whole game. A critter that reaches the exit
   removes half a heart (a Boss a whole heart). Each completed wave gives **one heart back**, up to 5.
   At 0 hearts the game over screen offers **Play Again** or **Main Menu**.
5. **New map** (random map) or **Restart map** (hand-built map) / **Fullscreen** — sidebar buttons (**F11** also toggles fullscreen)  
   Right-click cancels shop selection
6. **Overlap** — start menu and sidebar button. **OFF** (the default) keeps one critter per path cell,
   as the specification asks: a critter waits a full cell behind the one in front, and the next one
   only enters when the entry is free. **ON** lets critters pass through each other.

The sidebar shows your **gold** (it rises when towers kill critters and drops when
critters reach the exit), the current **wave**, and the **hearts** left (3 at the start, up to 5).
Towers turn to face their target.
The map scales to fill the play area (left of the sidebar).

## Game Rules

The game follows the usual rules of the tower defense genre: enemies ("critters")
walk along a fixed path from an entry to an exit, and the player places towers
beside the path to destroy them before they get through. Towers are bought and
upgraded with money earned by defeating enemies, and enemies arrive in waves
that become harder over time [1][2]. The specific rules below come from the
COMP 345 project and assignment specifications [3][5][6]; the numbers are the values used in the code.

### Map
- The map is a grid whose number of rows and columns is chosen before it is created
  (4–24 rows and 4–30 columns in the start menu). A new map is blank: every cell is scenery.
- **Scenery** cells: towers can be placed here; critters cannot walk here.
- **Path** cells: critters walk here; towers cannot be placed here.
- There is **exactly one entry** and **exactly one exit**, both path cells.
- Path cells must connect the entry to the exit, moving up, down, left or right
  (not diagonally). `Map::isValid()` checks all of these rules.
- Before playing, the player **chooses a map**: a random one, one of four hand-built maps,
  or one drawn in the **map editor** (only a valid map can be played).
- During play a path cell holds **at most one critter** (the Overlap option can turn this off).

### Towers
- Every tower has a **buying cost**, **range**, **power**, **rate of fire**, **level**
  (1 to 3) and **refund value**.
- **Upgrading** costs `buy cost + level × buy cost / 2` and increases power by 25%,
  range by 15% and rate of fire by 10% per level. In the game, an upgrade wraps the tower
  in a `LevelUpDecorator`.
- **Selling** refunds 70% of all the money spent on the tower (purchase, upgrades and effects),
  so a higher-level tower sells for more.
- Each frame a tower **detects** the critters within its range, **selects** one with its
  **targeting strategy**, and **shoots** it when its reload time is over. The player can change
  the strategy at any time with **Target**; a new tower starts on *nearest to exit*:

| Strategy | Shoots the critter… |
|---|---|
| NEAREST TO EXIT | furthest along the path (closest to the exit) |
| NEAREST TO TOWER | closest to the tower |
| STRONGEST | with the most hit points left |
| WEAKEST | with the fewest hit points left |

- A tower can be given **special effects**. Each effect is bought once per tower, adds to
  its refund value, and works on top of the tower's own effect (any tower type can have
  all three):

| Effect | Cost | What each shot also does |
|---|---|---|
| Splash | 80 | Critters within 1.25 cells of the target take half the tower's power |
| Burn | 100 | The target burns: 8 hit points per second for 3 s |
| Freeze | 90 | The target slows to 55% speed for 2 s |

Tower types:

| Tower | Cost | Range | Power | Shots/s | Effect |
|---|---|---|---|---|---|
| Direct | 100 | 2.5 | 25 | 1.2 | Single target; +50% damage against Armored critters |
| Area | 150 | 2.0 | 18 | 0.8 | Hits the target and every critter within 1.25 cells (+0.25 per level); splash victims take half damage |
| Slow | 120 | 2.75 | 8 | 1.0 | Light damage and slows the target to 60% speed (stronger per level) for 1.5 s (+0.5 s per level); Fast critters are slowed 15% more |
| Sniper | 200 | 5.0 | 60 | 0.4 | Single target; double damage against a Boss; a new Sniper aims at the *strongest* critter |

### Critters and waves
- Every critter has **hit points**, **speed**, **level**, **reward** and **strength**,
  and is one of four kinds: Normal, Armored (more hit points, slower), Fast (fewer hit points, faster)
  or **Boss**.
- A **Boss** has 5 times a Normal critter's base hit points and is the slowest kind. Slows only
  have half their effect on it (a slow to 60% speed slows it to 80%). It pays 4 times the reward,
  is 3 points stronger, and costs a **whole heart** if it reaches the exit.
- The **critter group generator** is called when the player clicks **Start Wave**, and
  the **critter factory** creates the wave from its number (wave *n* comes after *n − 1*
  waves were destroyed), so **every wave is harder than the one before**:
  - more critters, and tougher kinds join: wave 1 has 9 Normal critters; Fast critters join
    from wave 2, Armored critters from wave 3 and a Boss from wave 5 (Normal: 8 + *n*, at most 20;
    Fast: 2(*n* − 1), at most 12; Armored: 2(*n* − 2), at most 12; Boss: *n* / 5, rounded down);
  - hit points grow by 10% per wave and speed by 0.1 cells/s per wave;
  - a critter's level is the wave number, so its reward and the coins it steals grow too.
  Fast critters enter first, then Normal, then Armored, then the Boss, so nobody waits behind a
  slower critter.
- Critters enter one after another at the entry, one per second, and follow the
  shortest path to the exit (`Map::findPath()`). They never move backwards.
  A critter that catches up with the one in front waits a full cell behind it, and the
  next critter only enters when the entry cell is free.
- Towers reduce a critter's hit points; it **dies at 0**.
- **Killing** a critter pays a reward **proportional to its level**: 5 coins per level
  (+50% for Armored critters, 4 times as much for a Boss).
- A critter that **reaches the exit steals coins** according to its **strength**:
  3 coins per point of strength (strength = level, +1 for Fast critters, +3 for a Boss).
  It also removes **half a heart** (a Boss a whole heart). The player starts the game with
  **3 hearts**; they are not refilled between waves, so the game ends once **6 critters in total**
  (fewer with bosses) have reached the exit. Each completed wave gives one heart back, up to 5,
  as a reward for surviving it. At 0 hearts the run ends on the game over screen.
- The player starts with 500 coins; gold never goes below 0.

### Sources
1. "Tower defense", *Wikipedia*. https://en.wikipedia.org/wiki/Tower_defense
2. "Bloons TD", *Wikipedia*. https://en.wikipedia.org/wiki/Bloons_TD
3. COMP 345 Fall 2026, *Assignment #1* specification (Parts 1–3), Concordia University.
4. COMP 345 Fall 2026, *Assignment #2* specification (Observer pattern, Parts 1–3), Concordia University.
5. COMP 345, *Project specifications* (Tower Defense game), Concordia University.
6. COMP 345 Fall 2026, *Assignment #3* specification (Strategy, Factory and Decorator patterns), Concordia University.
7. E. Gamma, R. Helm, R. Johnson and J. Vlissides, *Design Patterns: Elements of Reusable
   Object-Oriented Software*, Addison-Wesley, 1994 (Strategy, Factory Method, Decorator).

## Design

The game logic is kept separate from the graphics so each part can be tested
without a window (see `tests/tests.cpp`).

| Folder | Classes | Responsibility |
|---|---|---|
| `src/Map` | `Map`, `generateRandomMap()`, `makeMapExamples()`, `makePlayableMaps()`, `makeMapFromRows()`, `MapEditor` | Grid of cells, setters, tower placement, validity check, entry-to-exit path (breadth-first search); example valid/invalid maps for the demo; the hand-built maps the player can choose, written as rows of text (`E` entry, `X` exit, `.` path, `#` scenery); the editing rules of the map editor (one entry and one exit, what is missing, unused path cells). `Map` is an Observable |
| `src/Tower` | `Tower` (abstract), `DirectDamageTower`, `AreaDamageTower`, `SlowingTower`, `SniperTower`, `TargetingStrategy` and its four strategies, `TowerDecorator` and its four decorators, `TowerObserver`, `TowerObserverDriver` | Costs, levels, upgrade/sell, detect → select → shoot. Subclasses only change the shot's effect (`fireAt()`); the tower's `TargetingStrategy` (Strategy pattern) selects the target; decorators (Decorator pattern) add levels and special effects; `operator<<` writes a tower as one line of text (the A3 demos print with it). `Tower` is an Observable; `TowerObserverDriver` plugs in a `TowerObserver` and upgrades the tower so the view is printed again after each change |
| `src/Observer` | `Observable`, `Observer` | Subject/observer base. `attach` / `detach` / `notify` |
| `src/Critter` | `Critter`, `CritterFactory`, `CritterGroupGenerator`, `CritterObserver`, `CritterObserverDriver` | Critter stats and effects; `operator<<` writes a critter as one line of text; `CritterFactory` (Factory pattern) creates each critter and each wave from the wave number; the generator spawns the wave and moves it along the path, with rewards and theft. `Critter` is an Observable; `CritterObserver` prints and redraws the watched critters on every change; `CritterObserverDriver` is the Critter Observer Demo |
| `src/GUI` | `MapView`, `TowerView`, `CritterView`, `Hud`, `MapObserver`, `MapObserverDriver`, `TowerStrategyDriver`, `CritterFactoryDriver`, `TowerDecoratorDriver` | Drawing with SFML and the menus/sidebar. Views only read the game objects. `MapObserver` redraws the map in a window on every change; `MapObserverDriver` is the Map Observer demo; the other three drivers are the Assignment 3 demos |
| `src/main.cpp` | — | Driver: runs the tower observer driver in the console, then the start menu, then each frame spawn → move → pay coins and hearts → towers shoot → draw. At 0 hearts, the game over screen |

```
                 Tower (abstract)
                /       |        \
   DirectDamageTower  AreaDamageTower  SlowingTower

   Map ──findPath()──► CritterGroupGenerator ──owns──► Critter
                                 ▲                      ▲
   main.cpp (game loop) ─────────┴── Tower::update() ───┘ (damage / slow)
```

## Observer pattern (Assignment 2)

Each part follows Model-View-Controller with the Observer pattern from the course
slides. The model is an `Observable`; the view is an `Observer` that shows the model
again each time `update()` is called; the controller (a driver or the game) changes the model.

```
   Observable                         Observer
   + attach(Observer*)                + update(Observable*) = 0
   + detach(Observer*)                        ▲
   # notify()  ── calls update() ──►          │
        ▲                                     │
   Map, Tower, Critter            MapObserver, TowerObserver, CritterObserver
```

- **`attach` / `detach`**: `attach` ignores `nullptr` and an observer that is already
  attached. `notify()` loops over a copy of the list, so an observer can detach itself
  during `update()`.
- **Notify only on a real change.** A setter that is refused or leaves the state the same
  does not notify, so the view is redrawn exactly once per change.
- **Copying.** A copied subject starts with no observers (the observers were watching the
  original). Assigning into a subject keeps its own observers and notifies them, because
  its whole state changed.
- **Observer lifetime.** `MapObserver` attaches in its constructor and detaches in its
  destructor (like `DigitalClock` in the slides), and cannot be copied. The subject is
  created before the observer so it outlives it.

| Part | Model (Observable) | View (Observer) | Notifies on | Driver |
|---|---|---|---|---|
| 1 — Tower | `Tower` | `TowerObserver`: prints the tower's type, cell, level, range, power, rate of fire and refund value | `upgrade()` | `TowerObserverDriver`, run in the console when the game starts |
| 2 — Map | `Map` | `MapObserver`: redraws the map and its towers in a window | `setCell()`, `placeTower()`, `moveTower()`, `removeTower()`, `operator=` | `MapObserverDriver`: **Demos → Map Observer** |
| 3 — Critter | `Critter` | `CritterObserver`: prints each critter's kind, health, speed and position, and redraws the watched critters on the map in a window; adding (`plugInto()`) or removing (`unplug()`) a critter also redisplays the view | `takeDamage()`, `applySlow()`, `updateEffects()`, `addProgress()`, `setPosition()`, `setPathIndex()` | `CritterObserverDriver`: **Demos → Critter Observer** |

`tests/tests.cpp` checks that each change notifies the observer exactly once, that
refused changes and detached observers get no update, and that copies start with no observers.

## Design patterns (Assignment 3)

Each pattern has a driver under **Demos** in the start menu, and tests in `tests/tests.cpp`.
The patterns follow the course slides and Gamma et al. [7].

### Part 1: Strategy — how a tower chooses its target

```
   Tower ───────has a────────► TargetingStrategy (abstract)
   selectTarget(inRange)         + choose(tower, inRange) = 0
     = strategy->choose(...)     + getName() = 0
                                        ▲
        NearestToExitStrategy   NearestToTowerStrategy   StrongestStrategy   WeakestStrategy
```

| Role | Class |
|---|---|
| Context | `Tower`: owns a `std::unique_ptr<TargetingStrategy>`; `setStrategy()` replaces it, `cycleStrategies()` moves to the next one (the **Target** button) |
| Strategy | `TargetingStrategy`: `choose()` gets the living critters in range and returns one, or `nullptr` |
| Concrete strategies | `NearestToExitStrategy` (furthest path index), `NearestToTowerStrategy` (smallest distance), `StrongestStrategy` (most hit points), `WeakestStrategy` (fewest hit points) |

**Why Strategy:** the tower's detect → select → shoot loop stays the same; only the choice of
target changes. Each rule is its own class, so a new rule is a new class with no change to
`Tower` or its subclasses, and the player can swap the rule while the game runs. Ties go to the
first critter in the list, so the choice is always the same for the same critters.

**Driver:** `TowerStrategyDriver` (**Demos → Tower Strategy**).
**Tests:** each strategy picks a different critter from the same four; none is picked when nothing
is in range; dead critters are never picked; changing the strategy changes which critter is shot.

### Part 2: Factory — critter waves that get harder

```
   CritterGroupGenerator(waveNb) ──asks──► CritterFactory
                                             + createCritter(kind, waveNb) : Critter
                                             + planWave(waveNb) : WavePlan
                                             + createWave(waveNb) : vector<Critter>
```

| Role | Class |
|---|---|
| Factory | `CritterFactory`: the only place critters' hit points, speed and level are decided |
| Product | `Critter` (kind Normal, Fast or Armored) |
| Client | `CritterGroupGenerator`: asks for wave *n* and spawns what it gets; it does not know any numbers |

**Why Factory:** how hard wave *n* is depends only on *n*, and that decision is in one class.
`planWave()` decides how many critters of each kind wave *n* has, `createCritter()` gives each one
its stats for wave *n*, and `createWave()` puts the whole wave together in entry order.
Changing the game's difficulty means changing the factory only. The rules are in
*Critters and waves* above.

**Driver:** `CritterFactoryDriver` (**Demos → Critter Factory**).
**Tests:** each kind's stats; every value grows from wave 1 to wave 20; tougher kinds join at
waves 2 and 3; total hit points grow every wave; the wave the generator spawns is the factory's.

### Part 3: Decorator — upgrades and special effects

```
                Tower (abstract) ◄──────────────wraps──────┐
                  ▲            ▲                           │
   DirectDamageTower, ...    TowerDecorator ── inner : unique_ptr<Tower>
                                    ▲
          LevelUpDecorator  SplashDecorator  BurningDecorator  FreezingDecorator
```

| Role | Class |
|---|---|
| Component | `Tower`: the getters, `selectTarget()` and `fireAt()` are virtual |
| Concrete components | `DirectDamageTower`, `AreaDamageTower`, `SlowingTower` |
| Decorator | `TowerDecorator`: is a `Tower` and owns the tower it wraps; every function forwards to it |
| Concrete decorators | `LevelUpDecorator` (upgrades the wrapped tower), `SplashDecorator`, `BurningDecorator`, `FreezingDecorator` (each overrides `fireAt()`: the wrapped tower shoots first, then the effect is added) |

The game keeps each tower as a `std::unique_ptr<Tower>` and wraps it again at run time:

```cpp
towers[i] = std::make_unique<SplashDecorator>(std::move(towers[i]));
```

**Why Decorator:** effects can be added in any order and combined, so a class per combination
(Direct + Splash + Burn, …) would not scale. A decorator adds one behaviour to one tower while the
game runs, and the rest of the game still sees a `Tower`. `hasEffect()` stops the same effect
being bought twice, and `getEffectTags()` lists the effects for the sidebar, outermost first.

**Driver:** `TowerDecoratorDriver` (**Demos → Tower Decorator**).
**Tests:** a level-up keeps the tower's type and cell and raises its level, power and range;
splash hits a neighbour of the target but not a critter further away; burning keeps damaging the
target; freezing slows only the target; the target takes the same damage as from a plain tower;
four stacked decorators apply every effect in one shot.

## Tools and Libraries

### SFML 2.6 (Simple and Fast Multimedia Library) — graphical user interface

**Why SFML:**
- **Made for 2D games.** The game only needs coloured grid cells, simple shapes for towers
  and critters, mouse clicks and a frame loop. SFML provides these directly
  (`sf::RectangleShape`, `sf::CircleShape`, `sf::RenderWindow`, events).
- **Object-oriented C++ API**, which fits the course's focus on C++ classes.
  Lower-level C libraries such as SDL2 need more setup code for the same drawing.
- **Cross-platform.** The same code builds on Windows, Linux/WSL and macOS, so every
  team member and the lab computers can build it.
- **Lighter than a GUI toolkit such as Qt**, which is designed for forms and widgets
  rather than real-time games and is much larger to install.

**How it is used:**
- SFML is only used in `src/GUI/` and `src/main.cpp`. `Map`, `Tower` and `Critter` contain
  no SFML code: the views (`MapView`, `TowerView`, `CritterView`) read the game objects
  and draw them. This keeps the game logic independent of the display and testable
  without a window.
- Text is drawn with a small built-in bitmap font (`SimpleText`) instead of SFML fonts,
  which avoids depending on font files and FreeType linking problems on Windows/MinGW.
- We use version **2.6**, not 3.x: SFML 3 changed the event and drawing API, and 2.6 is
  the version packaged by Ubuntu 24.04 (`libsfml-dev`).

### CMake — build system
One build description for Windows (Visual Studio or MinGW) and Linux. It downloads
SFML 2.6.1 automatically (`FetchContent`) and links it statically, so no DLLs need to
be copied next to the program on Windows. It also builds the test program.

### Doxygen — documentation
Generates the documentation from the comments in the code, as required by the
assignment (`docs/Doxyfile`; see *Documentation* above).
