/**
 * @file tests.cpp
 * @brief Test cases for the game rules: map, towers, critters (A1), observers (A2),
 *        critter factory, targeting strategies and tower decorators (A3), and the
 *        Boss critter, Sniper tower and operator<< (final project).
 *
 * Each test function checks one game rule from the assignment. The program
 * prints PASS or FAIL for every check and returns a non-zero exit code if any
 * check fails. It does not use SFML, so it runs without a screen.
 */
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include "Critter/Critter.h"
#include "Critter/CritterFactory.h"
#include "Critter/CritterGroupGenerator.h"
#include "Map/Map.h"
#include "Map/MapExamples.h"
#include "Map/MapEditor.h"
#include "Map/MapLibrary.h"
#include "Observer/Observer.h"
#include "Tower/AreaDamageTower.h"
#include "Tower/DirectDamageTower.h"
#include "Tower/SlowingTower.h"
#include "Tower/SniperTower.h"
#include "Tower/TargetingStrategy.h"
#include "Tower/TowerDecorator.h"
#include "Tower/TowerObserverDriver.h"

#include <sstream>

namespace {

int failures = 0;
int checks = 0;

/** @brief Prints PASS or FAIL for one condition and counts failures. */
#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (cond) {                                                          \
            std::cout << "  PASS: " #cond "\n";                              \
        } else {                                                             \
            std::cout << "  FAIL: " #cond "  (line " << __LINE__ << ")\n";   \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

/** @brief Checks that an expression throws std::invalid_argument. */
#define CHECK_THROWS(expr)                                                   \
    do {                                                                     \
        bool threw = false;                                                  \
        try {                                                                \
            expr;                                                            \
        } catch (const std::invalid_argument&) {                             \
            threw = true;                                                    \
        }                                                                    \
        CHECK(threw && "throws: " #expr);                                    \
    } while (0)

const float kFrame = 1.f / 60.f;  ///< One frame at 60 frames per second.

/** @brief Builds a valid 3x5 map: Entry at (1,0), path along row 1, Exit at (1,4). */
Map makeStraightMap() {
    Map map(3, 5);
    map.setCell(1, 0, CellType::Entry);
    for (int c = 1; c <= 3; ++c) {
        map.setCell(1, c, CellType::Path);
    }
    map.setCell(1, 4, CellType::Exit);
    return map;
}

/**
 * @brief Moves every critter waiting in the wave onto the map at once.
 * They all stand on the entry, so overlap is turned on for this wave.
 */
void spawnAll(CritterGroupGenerator& wave, const std::vector<Position>& path) {
    wave.setAllowOverlap(true);
    while (wave.crittersRemaining() > wave.activeCrittersLeft()) {
        wave.findNextCritter(path);
    }
}

// ---------------------------------------------------------------- Part 1: Map

void testMapCreation() {
    std::cout << "\n[Map] A blank map of the requested size is all scenery\n";
    Map map(4, 6);
    CHECK(map.getLength() == 4);
    CHECK(map.getWidth() == 6);
    CHECK(map.getCellType(3, 5) == CellType::Scenery);
    CHECK(!map.isValid());  // no entry and no exit yet
    CHECK_THROWS(Map(0, 5));
    CHECK_THROWS(Map(5, -1));
}

void testMapSetters() {
    std::cout << "\n[Map] Any cell can be set, but only inside the map\n";
    Map map(3, 3);
    CHECK(map.setCell(2, 2, CellType::Path));
    CHECK(map.getCellType(2, 2) == CellType::Path);
    CHECK(!map.setCell(3, 0, CellType::Path));   // row out of bounds
    CHECK(!map.setCell(0, -1, CellType::Path));  // column out of bounds
}

void testMapValidity() {
    std::cout << "\n[Map] Valid only with one entry, one exit and a connected path\n";
    CHECK(makeStraightMap().isValid());

    Map noExit = makeStraightMap();
    noExit.setCell(1, 4, CellType::Path);
    CHECK(!noExit.isValid());

    Map twoEntries = makeStraightMap();
    twoEntries.setCell(0, 0, CellType::Entry);
    CHECK(!twoEntries.isValid());

    Map twoExits = makeStraightMap();
    twoExits.setCell(2, 4, CellType::Exit);
    CHECK(!twoExits.isValid());

    Map gap = makeStraightMap();
    gap.setCell(1, 2, CellType::Scenery);
    CHECK(!gap.isValid());

    // Diagonal cells are not connected: critters move up/down/left/right only.
    Map diagonal(2, 2);
    diagonal.setCell(0, 0, CellType::Entry);
    diagonal.setCell(1, 1, CellType::Exit);
    CHECK(!diagonal.isValid());
}

void testMapPath() {
    std::cout << "\n[Map] findPath returns the route from entry to exit\n";
    std::vector<Position> path = makeStraightMap().findPath();
    CHECK(path.size() == 5);
    CHECK(path.front().row == 1 && path.front().col == 0);  // entry first
    CHECK(path.back().row == 1 && path.back().col == 4);    // exit last

    Map gap = makeStraightMap();
    gap.setCell(1, 2, CellType::Scenery);
    CHECK(gap.findPath().empty());
}

void testMapTowerPlacement() {
    std::cout << "\n[Map] Towers go on scenery; critters walk on path cells\n";
    Map map = makeStraightMap();
    CHECK(map.canPlaceTower(0, 0));   // scenery
    CHECK(!map.canPlaceTower(1, 2));  // path
    CHECK(!map.canPlaceTower(1, 0));  // entry
    CHECK(!map.canPlaceTower(9, 9));  // outside the map
    CHECK(map.isWalkable(1, 0) && map.isWalkable(1, 2) && map.isWalkable(1, 4));
    CHECK(!map.isWalkable(0, 0));
}

void testMapExamples() {
    std::cout << "\n[Map] The driver's demo maps: only the first is valid, each other breaks one rule\n";
    const std::vector<MapExample> examples = makeMapExamples();
    CHECK(examples.size() == 7);
    CHECK(examples.front().map.isValid());

    bool othersInvalid = true;
    for (std::size_t i = 1; i < examples.size(); ++i) {
        othersInvalid = othersInvalid && !examples[i].map.isValid();
    }
    CHECK(othersInvalid);
}

void testMapEditor() {
    std::cout << "\n[Map editor] The player draws a map; one entry and one exit at most\n";
    MapEditor editor(3, 5);
    CHECK(!editor.isValid());
    CHECK(editor.getProblem() == "PLACE AN ENTRY");

    editor.setTool(EditorTool::Entry);
    CHECK(editor.paint(1, 0));
    CHECK(editor.paint(2, 0));  // a second entry moves it
    CHECK(editor.getMap().getCellType(1, 0) == CellType::Scenery);
    CHECK(editor.getMap().getCellType(2, 0) == CellType::Entry);
    CHECK(editor.paint(1, 0));  // move it back
    CHECK(editor.getProblem() == "PLACE AN EXIT");

    editor.setTool(EditorTool::Exit);
    CHECK(editor.paint(1, 4));
    CHECK(!editor.isValid());
    CHECK(editor.getProblem() != "");  // not connected yet
    CHECK(editor.getUnusedPathCells() == 0);

    editor.setTool(EditorTool::Path);
    for (int col = 1; col <= 3; ++col) {
        editor.paint(1, col);
    }
    CHECK(!editor.paint(1, 2));  // already a path cell: nothing changes
    CHECK(!editor.paint(9, 9));  // outside the map
    CHECK(editor.isValid());
    CHECK(editor.getProblem() == "");
    CHECK(editor.getUnusedPathCells() == 0);

    editor.paint(0, 2);  // a branch off the route
    CHECK(editor.isValid());
    CHECK(editor.getUnusedPathCells() == 1);

    CHECK(editor.erase(1, 2));  // cut the path
    CHECK(!editor.isValid());
    CHECK(!editor.erase(1, 2));  // already scenery

    // Editing a copy leaves the original map alone.
    const Map original = makeStraightMap();
    MapEditor copy(original);
    CHECK(copy.isValid());
    copy.clear();
    CHECK(!copy.isValid());
    CHECK(copy.getMap().getLength() == 3 && copy.getMap().getWidth() == 5);
    CHECK(original.isValid());
}

void testPlayableMaps() {
    std::cout << "\n[Map] The start menu's maps are valid and have no shortcuts\n";
    const Map small = makeMapFromRows({"E.#", "#.X"});
    CHECK(small.getLength() == 2 && small.getWidth() == 3);
    CHECK(small.getCellType(0, 0) == CellType::Entry);
    CHECK(small.getCellType(0, 2) == CellType::Scenery);
    CHECK(small.getCellType(1, 2) == CellType::Exit);
    CHECK(small.isValid());
    CHECK_THROWS(makeMapFromRows({}));
    CHECK_THROWS(makeMapFromRows({"E..", "#X"}));   // rows of different lengths
    CHECK_THROWS(makeMapFromRows({"E.?", "#.X"}));  // unknown character

    const std::vector<NamedMap> maps = makePlayableMaps();
    CHECK(maps.size() == 4);
    for (const NamedMap& choice : maps) {
        // Every path cell is on the route, so critters cannot cut across.
        std::size_t walkable = 0;
        for (int row = 0; row < choice.map.getLength(); ++row) {
            for (int col = 0; col < choice.map.getWidth(); ++col) {
                walkable += choice.map.getCellType(row, col) != CellType::Scenery ? 1 : 0;
            }
        }
        CHECK(!choice.name.empty());
        CHECK(choice.map.isValid());
        CHECK(choice.map.findPath().size() == walkable);
    }
}

// ------------------------------------------------------------- Part 2: Towers

void testTowerLevels() {
    std::cout << "\n[Tower] Upgrading raises the level and capacities, up to the max level\n";
    DirectDamageTower tower(0, 0);
    const int power1 = tower.getPower();
    const float range1 = tower.getRange();
    CHECK(tower.getLevel() == 1);
    CHECK(tower.getUpgradeCost() > 0);

    CHECK(tower.upgrade());
    CHECK(tower.getLevel() == 2);
    CHECK(tower.getPower() > power1);
    CHECK(tower.getRange() > range1);

    while (tower.canUpgrade()) {
        tower.upgrade();
    }
    CHECK(tower.getLevel() == tower.getMaxLevel());
    CHECK(!tower.upgrade());  // cannot go past the max level
    CHECK(tower.getUpgradeCost() == 0);
}

void testTowerSelling() {
    std::cout << "\n[Tower] Selling refunds part of the money spent, more at higher levels\n";
    DirectDamageTower tower(0, 0);
    const int refund1 = tower.getRefundValue();
    CHECK(refund1 > 0 && refund1 < tower.getBuyCost());
    tower.upgrade();
    CHECK(tower.getRefundValue() > refund1);
}

void testTowerTargeting() {
    std::cout << "\n[Tower] Detects critters in range, then shoots the one furthest along\n";
    DirectDamageTower tower(0, 0);  // range 2.5 cells at level 1
    Critter near(CritterKind::Normal, 100, 1.f, 0, 1);
    Critter ahead(CritterKind::Normal, 100, 1.f, 0, 2);
    Critter far(CritterKind::Normal, 100, 1.f, 0, 9);
    near.setPathIndex(1);
    ahead.setPathIndex(2);
    far.setPathIndex(9);
    std::vector<Critter*> critters = {&near, &ahead, &far};

    CHECK(tower.detectTargets(critters).size() == 2);  // 'far' is out of range

    tower.update(0.f, critters);
    CHECK(ahead.getHitPoints() < 100);  // furthest along in range is shot
    CHECK(near.getHitPoints() == 100);
    CHECK(far.getHitPoints() == 100);

    // Rate of fire: right after shooting, the tower waits for its cooldown.
    const int hpAfterFirstShot = ahead.getHitPoints();
    tower.update(0.01f, critters);
    CHECK(ahead.getHitPoints() == hpAfterFirstShot);
}

void testTowerTypes() {
    std::cout << "\n[Tower] The three tower types behave differently\n";

    // Direct: bonus damage against armored critters.
    DirectDamageTower directA(0, 0);
    DirectDamageTower directB(0, 0);
    Critter normal(CritterKind::Normal, 100, 1.f, 0, 1);
    Critter armored(CritterKind::Armored, 100, 1.f, 0, 1);
    std::vector<Critter*> onlyNormal = {&normal};
    std::vector<Critter*> onlyArmored = {&armored};
    directA.update(0.f, onlyNormal);
    directB.update(0.f, onlyArmored);
    CHECK(100 - armored.getHitPoints() > 100 - normal.getHitPoints());

    // Area: the target and a critter next to it are both damaged.
    AreaDamageTower area(0, 0);
    Critter target(CritterKind::Normal, 100, 1.f, 0, 1);
    Critter neighbour(CritterKind::Normal, 100, 1.f, 1, 1);
    Critter distant(CritterKind::Normal, 100, 1.f, 0, 20);
    target.setPathIndex(5);
    std::vector<Critter*> group = {&target, &neighbour, &distant};
    area.update(0.f, group);
    CHECK(target.getHitPoints() < 100);
    CHECK(neighbour.getHitPoints() < 100);
    CHECK(neighbour.getHitPoints() > target.getHitPoints());  // splash is weaker
    CHECK(distant.getHitPoints() == 100);

    // Slow: the target moves slower for a while, then recovers.
    SlowingTower slow(0, 0);
    Critter runner(CritterKind::Normal, 100, 2.f, 0, 1);
    std::vector<Critter*> onlyRunner = {&runner};
    slow.update(0.f, onlyRunner);
    CHECK(runner.getSpeed() < runner.getBaseSpeed());
    runner.updateEffects(slow.getSlowDuration() + 0.1f);
    CHECK(runner.getSpeed() == runner.getBaseSpeed());
}

// ----------------------------------------------------------- Part 3: Critters

void testCritterStats() {
    std::cout << "\n[Critter] Reward is proportional to level; strength sets coins stolen\n";
    Critter level1(CritterKind::Normal, 10, 1.f, 0, 0, 1);
    Critter level4(CritterKind::Normal, 10, 1.f, 0, 0, 4);
    CHECK(level4.getReward() == 4 * level1.getReward());
    CHECK(level4.getStrength() > level1.getStrength());
    CHECK(level4.getCoinsStolen() > level1.getCoinsStolen());

    Critter armored(CritterKind::Armored, 10, 1.f, 0, 0, 4);
    Critter fast(CritterKind::Fast, 10, 1.f, 0, 0, 4);
    CHECK(armored.getReward() > level4.getReward());      // armored worth more
    CHECK(fast.getStrength() > level4.getStrength());     // fast steals more

    Critter defaultLevel(CritterKind::Normal, 10, 1.f, 0, 0);
    Critter badLevel(CritterKind::Normal, 10, 1.f, 0, 0, 0);
    CHECK(defaultLevel.getLevel() == 1);
    CHECK(badLevel.getLevel() == 1);  // levels below 1 become 1
}

void testCritterDamage() {
    std::cout << "\n[Critter] Towers reduce hit points; the critter dies at zero\n";
    Critter critter(CritterKind::Normal, 30, 1.f, 0, 0);
    critter.takeDamage(10);
    CHECK(critter.getHitPoints() == 20);
    CHECK(critter.isAlive());
    critter.takeDamage(50);
    CHECK(critter.getHitPoints() == 0);  // never below zero
    CHECK(!critter.isAlive());
}

void testCritterFactory() {
    std::cout << "\n[Critter factory] The factory creates critters and waves from the wave number\n";
    const Critter normal = CritterFactory::createCritter(CritterKind::Normal, 1);
    const Critter fast = CritterFactory::createCritter(CritterKind::Fast, 1);
    const Critter armored = CritterFactory::createCritter(CritterKind::Armored, 1);
    CHECK(normal.getKind() == CritterKind::Normal && normal.getLevel() == 1);
    CHECK(normal.getMaxHitPoints() == 110);  // 100 + 10% for wave 1
    CHECK(fast.getKind() == CritterKind::Fast && fast.getBaseSpeed() > normal.getBaseSpeed());
    CHECK(fast.getMaxHitPoints() < normal.getMaxHitPoints());
    CHECK(armored.getKind() == CritterKind::Armored && armored.getMaxHitPoints() > normal.getMaxHitPoints());
    CHECK(armored.getBaseSpeed() < normal.getBaseSpeed());
    const Critter boss = CritterFactory::createCritter(CritterKind::Boss, 1);
    CHECK(boss.getMaxHitPoints() > 3 * armored.getMaxHitPoints());
    CHECK(boss.getBaseSpeed() < armored.getBaseSpeed());
    CHECK(CritterFactory::createCritter(CritterKind::Normal, 0).getLevel() == 1);  // wave 0 counts as 1

    // Every kind gets stronger and faster from one wave to the next.
    bool kindsGrow = true;
    for (CritterKind kind : {CritterKind::Normal, CritterKind::Fast, CritterKind::Armored,
                             CritterKind::Boss}) {
        for (int wave = 1; wave < 20; ++wave) {
            const Critter now = CritterFactory::createCritter(kind, wave);
            const Critter next = CritterFactory::createCritter(kind, wave + 1);
            kindsGrow = kindsGrow && next.getMaxHitPoints() > now.getMaxHitPoints() &&
                        next.getBaseSpeed() > now.getBaseSpeed() && next.getLevel() == wave + 1;
        }
    }
    CHECK(kindsGrow);

    // Tougher kinds join as more waves are destroyed.
    const WavePlan first = CritterFactory::planWave(1);
    CHECK(first.normal > 0 && first.fast == 0 && first.armored == 0);
    CHECK(CritterFactory::planWave(2).fast > 0 && CritterFactory::planWave(2).armored == 0);
    CHECK(CritterFactory::planWave(3).armored > 0);
    CHECK(CritterFactory::planWave(4).boss == 0 && CritterFactory::planWave(5).boss == 1);
    CHECK(CritterFactory::planWave(9).boss == 1 && CritterFactory::planWave(10).boss == 2);

    // Each wave is harder than the one before: at least as many critters, more hit points in total.
    bool wavesGrow = true;
    int previousCount = 0;
    int previousHp = 0;
    for (int wave = 1; wave <= 20; ++wave) {
        int totalHp = 0;
        for (const Critter& c : CritterFactory::createWave(wave)) {
            totalHp += c.getMaxHitPoints();
        }
        const int count = CritterFactory::planWave(wave).total();
        wavesGrow = wavesGrow && count >= previousCount && totalHp > previousHp;
        previousCount = count;
        previousHp = totalHp;
    }
    CHECK(wavesGrow);

    // createWave() follows the plan, fastest kind first and the boss last.
    const std::vector<Critter> wave5 = CritterFactory::createWave(5);
    const WavePlan plan5 = CritterFactory::planWave(5);
    CHECK(static_cast<int>(wave5.size()) == plan5.total());
    CHECK(wave5.front().getKind() == CritterKind::Fast);
    CHECK(wave5.back().getKind() == CritterKind::Boss);
    int fastCount = 0;
    for (const Critter& c : wave5) {
        fastCount += c.getKind() == CritterKind::Fast ? 1 : 0;
    }
    CHECK(fastCount == plan5.fast);
}

void testWaveCreation() {
    std::cout << "\n[Critter waves] A wave is the group of critters the factory makes for it\n";
    const std::vector<Position> path = makeStraightMap().findPath();
    CritterGroupGenerator wave1(1);
    CritterGroupGenerator wave3(3);

    CHECK(wave1.crittersRemaining() == CritterFactory::planWave(1).total());
    CHECK(wave3.crittersRemaining() == CritterFactory::planWave(3).total());
    CHECK(wave1.activeCrittersLeft() == 0);  // nobody on the map before spawning

    spawnAll(wave3, path);
    bool allLevel3 = true;
    for (const Critter& c : wave3.getActiveCritters()) {
        allLevel3 = allLevel3 && c.getLevel() == 3;
    }
    CHECK(allLevel3);  // level = wave number
}

void testWaveSpawning() {
    std::cout << "\n[Critter waves] Critters appear one after the other at the entry\n";
    const std::vector<Position> path = makeStraightMap().findPath();
    CritterGroupGenerator wave(1);

    wave.findNextCritter(path);
    CHECK(wave.activeCrittersLeft() == 1);
    CHECK(wave.crittersRemaining() == CritterFactory::planWave(1).total());  // 1 on the map, the rest waiting
    const Critter& first = wave.getActiveCritters().front();
    CHECK(first.getRow() == path.front().row && first.getCol() == path.front().col);

    // The next critter enters once the first one has left the entry.
    while (wave.getActiveCritters().front().getProgress() < 1.f) {
        wave.moveAlongPath(path, kFrame);
    }
    wave.findNextCritter(path);
    CHECK(wave.activeCrittersLeft() == 2);
}

void testWaveMovement() {
    std::cout << "\n[Critter waves] Critters move toward the exit at their speed, never back\n";
    const std::vector<Position> path = makeStraightMap().findPath();  // 4 cells long
    CritterGroupGenerator wave(1);
    wave.findNextCritter(path);
    const float speed = wave.getActiveCritters().front().getSpeed();
    const float expectedSeconds = static_cast<float>(path.size() - 1) / speed;

    float seconds = 0.f;
    int lastIndex = 0;
    bool neverBackwards = true;
    while (wave.activeCrittersLeft() > 0 && seconds < 60.f) {
        wave.moveAlongPath(path, kFrame);
        seconds += kFrame;
        if (wave.activeCrittersLeft() > 0) {
            const int index = wave.getActiveCritters().front().getPathIndex();
            neverBackwards = neverBackwards && index >= lastIndex;
            lastIndex = index;
        }
    }
    CHECK(neverBackwards);
    CHECK(wave.activeCrittersLeft() == 0);  // removed once it reached the exit
    CHECK(seconds > expectedSeconds - 0.1f && seconds < expectedSeconds + 0.1f);
}

void testWaveCoins() {
    std::cout << "\n[Critter waves] Killed critters pay a reward; escaped ones steal coins\n";
    const std::vector<Position> path = makeStraightMap().findPath();

    // Escape: a critter that reaches the exit steals getCoinsStolen() coins.
    CritterGroupGenerator escaping(2);
    escaping.findNextCritter(path);
    const int toSteal = escaping.getActiveCritters().front().getCoinsStolen();
    for (int i = 0; i < 60 * 60 && escaping.activeCrittersLeft() > 0; ++i) {
        escaping.moveAlongPath(path, kFrame);
    }
    CHECK(escaping.collectCoinsStolen() == toSteal);
    CHECK(escaping.collectCoinsEarned() == 0);
    CHECK(escaping.collectCrittersEscaped() == 1);  // one escape costs half a heart
    CHECK(escaping.collectCoinsStolen() == 0);  // collecting resets the count
    CHECK(escaping.collectCrittersEscaped() == 0);

    // Kill: a critter with no hit points pays getReward() coins and is removed.
    CritterGroupGenerator killed(2);
    killed.findNextCritter(path);
    Critter* victim = killed.getActiveCritterPointers().front();
    const int reward = victim->getReward();
    victim->takeDamage(victim->getMaxHitPoints());
    killed.moveAlongPath(path, kFrame);
    CHECK(killed.activeCrittersLeft() == 0);
    CHECK(killed.collectCoinsEarned() == reward);
    CHECK(killed.collectCoinsStolen() == 0);
    CHECK(killed.collectCrittersEscaped() == 0);  // a kill is not an escape

    // A critter killed right next to the exit pays its reward and never steals,
    // even if this frame's movement would have carried it onto the exit.
    CritterGroupGenerator lastSecond(2);
    lastSecond.findNextCritter(path);
    for (int i = 0; i < 60 * 60; ++i) {
        lastSecond.moveAlongPath(path, kFrame);
        if (lastSecond.getActiveCritters().front().getPathIndex() >= 3) {
            break;  // one cell before the exit
        }
    }
    Critter* nearExit = lastSecond.getActiveCritterPointers().front();
    const int nearExitReward = nearExit->getReward();  // read now: the critter is removed below
    nearExit->takeDamage(nearExit->getMaxHitPoints());
    lastSecond.moveAlongPath(path, 10.f);  // a huge step that would pass the exit
    CHECK(lastSecond.collectCoinsStolen() == 0);
    CHECK(lastSecond.collectCoinsEarned() == nearExitReward);
    CHECK(lastSecond.collectCrittersEscaped() == 0);
}

/**
 * @brief Counts update() calls so the test can see that the tower notifies.
 */
class CountingObserver : public Observer {
public:
    int updates = 0;
    Observable* last = nullptr;

    void update(Observable* subject) override {
        ++updates;
        last = subject;
    }
};

void testTowerObserver() {
    std::cout << "\n[Tower observer] A change notifies the observer, which redisplays the view\n";
    DirectDamageTower tower(1, 4);
    CountingObserver counter;
    tower.attach(&counter);
    tower.attach(&counter);  // plugging twice does not add a second observer
    CHECK(tower.getObserverCount() == 1);

    CHECK(tower.upgrade());
    CHECK(counter.updates == 1);
    CHECK(counter.last == &tower);
    Tower* seen = dynamic_cast<Tower*>(counter.last);
    CHECK(seen != nullptr && seen->getLevel() == 2);

    CHECK(tower.upgrade());
    CHECK(counter.updates == 2);
    seen = dynamic_cast<Tower*>(counter.last);
    CHECK(seen != nullptr && seen->getLevel() == 3);

    CHECK(!tower.upgrade());  // already at max: nothing changed, so no notify
    CHECK(counter.updates == 2);

    tower.detach(&counter);
    CHECK(tower.getObserverCount() == 0);

    // The driver plugs a TowerObserver in and upgrades twice. Each upgrade
    // prints one tower view, so both new levels show up in the output.
    std::ostringstream shown;
    TowerObserverDriver driver;
    driver.run(shown);
    const std::string view = shown.str();
    CHECK(view.find("Level: 2/3") != std::string::npos);
    CHECK(view.find("Level: 3/3") != std::string::npos);
    CHECK(view.find("Type: Direct") != std::string::npos);
    CHECK(view.find("Cell: (1, 4)") != std::string::npos);
    CHECK(view.find("Level: 1/3") == std::string::npos);  // the view is only redrawn after a change
}

void testMapObserver() {
    std::cout << "\n[Map observer] Each change to the map notifies the observer once\n";
    Map map = makeStraightMap();
    CountingObserver counter;
    map.attach(&counter);
    CHECK(map.getObserverCount() == 1);

    CHECK(map.setCell(2, 2, CellType::Path));
    CHECK(counter.updates == 1);
    CHECK(counter.last == &map);
    CHECK(map.setCell(2, 2, CellType::Path));  // same type again: nothing changed, so no notify
    CHECK(counter.updates == 1);
    CHECK(!map.setCell(9, 9, CellType::Path));  // out of bounds: no notify
    CHECK(counter.updates == 1);

    CHECK(map.placeTower(0, 0));
    CHECK(counter.updates == 2);
    CHECK(!map.placeTower(0, 0));  // already a tower there
    CHECK(!map.placeTower(1, 1));  // path cell
    CHECK(counter.updates == 2);

    CHECK(map.moveTower(0, 0, 0, 4));  // one move is one change
    CHECK(counter.updates == 3);
    CHECK(!map.hasTower(0, 0) && map.hasTower(0, 4));
    CHECK(!map.moveTower(0, 0, 0, 3));  // no tower to move
    CHECK(counter.updates == 3);

    CHECK(map.removeTower(0, 4));
    CHECK(counter.updates == 4);
    CHECK(!map.removeTower(0, 4));
    CHECK(counter.updates == 4);

    // Assigning a new map changes the whole map: the observer stays attached and is told.
    map = Map(3, 5);
    CHECK(counter.updates == 5);
    CHECK(map.getObserverCount() == 1);
    Map& same = map;
    map = same;  // assigning a map to itself changes nothing
    CHECK(counter.updates == 5);

    // A copy is a new subject: it starts with no observers.
    Map copy(map);
    CHECK(copy.getObserverCount() == 0);
    copy.setCell(0, 0, CellType::Path);
    CHECK(counter.updates == 5);

    map.detach(&counter);
    CHECK(map.getObserverCount() == 0);
    map.setCell(0, 0, CellType::Path);
    CHECK(counter.updates == 5);
}

void testCritterObserver() {
    std::cout << "\n[Critter observer] A change notifies the observer, which can redisplay the view\n";
    Critter critter(CritterKind::Normal, 30, 1.f, 1, 2);
    CountingObserver counter;
    critter.attach(&counter);
    critter.attach(&counter);  // plugging twice does not add a second observer
    CHECK(critter.getObserverCount() == 1);

    critter.takeDamage(5);
    CHECK(counter.updates == 1);
    CHECK(counter.last == &critter);
    Critter* seen = dynamic_cast<Critter*>(counter.last);
    CHECK(seen != nullptr && seen->getHitPoints() == 25);

    critter.takeDamage(0);  // no damage: nothing changed, so no notify
    CHECK(counter.updates == 1);

    critter.setPosition(1.f, 3.f);
    CHECK(counter.updates == 2);
    CHECK(critter.getCol() == 3.f);

    critter.applySlow(0.5f, 1.f);
    CHECK(counter.updates == 3);

    critter.detach(&counter);
    CHECK(critter.getObserverCount() == 0);
    critter.takeDamage(5);
    CHECK(counter.updates == 3);
}

void testCritterOverlap() {
    std::cout << "\n[Critter waves] Overlap can be turned off so one tile holds one critter\n";
    const std::vector<Position> path = makeStraightMap().findPath();

    CritterGroupGenerator stacked(1);
    stacked.setAllowOverlap(true);
    CHECK(stacked.allowsOverlap());
    CHECK(stacked.findNextCritter(path));
    CHECK(stacked.findNextCritter(path));  // same entry tile is allowed
    CHECK(stacked.activeCrittersLeft() == 2);

    CritterGroupGenerator wave(1);
    CHECK(!wave.allowsOverlap());  // one critter per tile by default
    CHECK(wave.findNextCritter(path));
    CHECK(!wave.findNextCritter(path));  // entry tile is taken
    CHECK(wave.activeCrittersLeft() == 1);

    while (wave.getActiveCritterPointers().front()->getProgress() < 1.f) {
        wave.moveAlongPath(path, kFrame);
    }
    CHECK(wave.findNextCritter(path));
    CHECK(wave.activeCrittersLeft() == 2);

    // Play the whole wave. The critter in front is kept slowed (as by a Slow
    // tower), so the others catch up with it, but on every frame each critter
    // must stay a full cell behind the one in front.
    float closest = 1e9f;
    for (int step = 0; step < 60 * 600 && wave.crittersRemaining() > 0; ++step) {
        if (wave.crittersRemaining() > wave.activeCrittersLeft()) {
            wave.findNextCritter(path);
        }
        if (wave.activeCrittersLeft() > 0) {
            wave.getActiveCritterPointers().front()->applySlow(0.3f, 1.f);
        }
        wave.moveAlongPath(path, kFrame);
        const std::vector<Critter>& onMap = wave.getActiveCritters();
        for (std::size_t i = 0; i < onMap.size(); ++i) {
            for (std::size_t j = i + 1; j < onMap.size(); ++j) {
                // On this straight path, progress is the on-screen distance in cells.
                closest = std::min(closest, std::abs(onMap[i].getProgress() - onMap[j].getProgress()));
            }
        }
    }
    CHECK(wave.crittersRemaining() == 0);  // the line still moves: nobody is stuck
    CHECK(closest >= 0.999f);
}

void testWaveEnds() {
    std::cout << "\n[Critter waves] The wave is over once every critter is killed or escaped\n";
    const std::vector<Position> path = makeStraightMap().findPath();
    CritterGroupGenerator wave(1);
    spawnAll(wave, path);
    for (Critter* c : wave.getActiveCritterPointers()) {
        c->takeDamage(c->getMaxHitPoints());
    }
    wave.moveAlongPath(path, kFrame);
    CHECK(wave.crittersRemaining() == 0);
    CHECK(wave.collectCoinsEarned() > 0);
}

// ------------------------------------------------- Assignment 3: Strategy

void testTargetingStrategies() {
    std::cout << "\n[Strategy] Each targeting strategy picks a different critter in range\n";
    // Tower at (0,0), range 2.5. Four critters in range, each best for one strategy:
    //   nearTower: closest to the tower      exitMost: furthest along the path
    //   strong:    most hit points           weak:     fewest hit points
    DirectDamageTower tower(0, 0);
    Critter nearTower(CritterKind::Normal, 60, 1.f, 0, 1);  // distance 1
    Critter exitMost(CritterKind::Normal, 100, 1.f, 0, 2);  // distance 2
    Critter strong(CritterKind::Normal, 150, 1.f, 1, 1);    // distance 1.41
    Critter weak(CritterKind::Normal, 20, 1.f, 1, 2);       // distance 2.24
    nearTower.setPathIndex(1);
    exitMost.setPathIndex(3);
    strong.setPathIndex(0);
    weak.setPathIndex(2);
    const std::vector<Critter*> inRange = {&nearTower, &exitMost, &strong, &weak};

    const NearestToTowerStrategy nearestTower;
    const NearestToExitStrategy nearestExit;
    const StrongestStrategy strongest;
    const WeakestStrategy weakest;
    CHECK(nearestTower.choose(tower, inRange) == &nearTower);
    CHECK(nearestExit.choose(tower, inRange) == &exitMost);
    CHECK(strongest.choose(tower, inRange) == &strong);
    CHECK(weakest.choose(tower, inRange) == &weak);

    // Nothing in range: every strategy returns nullptr.
    const std::vector<Critter*> none;
    CHECK(nearestTower.choose(tower, none) == nullptr);
    CHECK(nearestExit.choose(tower, none) == nullptr);
    CHECK(strongest.choose(tower, none) == nullptr);
    CHECK(weakest.choose(tower, none) == nullptr);

    // A dead critter is never chosen.
    weak.takeDamage(weak.getMaxHitPoints());
    CHECK(weakest.choose(tower, inRange) == &nearTower);

    CHECK(nearestTower.getName() == "NEAREST TO TOWER");
    CHECK(nearestExit.getName() == "NEAREST TO EXIT");
    CHECK(strongest.getName() == "STRONGEST");
    CHECK(weakest.getName() == "WEAKEST");
}

void testTowerStrategySwitching() {
    std::cout << "\n[Strategy] A tower's strategy can be changed while the game runs\n";
    DirectDamageTower tower(0, 0);
    Critter front(CritterKind::Normal, 50, 1.f, 0, 2);  // furthest along
    Critter tank(CritterKind::Normal, 200, 1.f, 0, 1);  // most hit points
    front.setPathIndex(2);
    tank.setPathIndex(1);
    std::vector<Critter*> critters = {&front, &tank};

    CHECK(tower.getStrategy() == "NEAREST TO EXIT");  // default
    CHECK(tower.peekTarget(critters) == &front);

    // Same tower class, new strategy: it now shoots a different critter.
    tower.setStrategy(std::make_unique<StrongestStrategy>());
    CHECK(tower.getStrategy() == "STRONGEST");
    CHECK(tower.peekTarget(critters) == &tank);
    tower.update(0.f, critters);
    CHECK(tank.getHitPoints() < 200);
    CHECK(front.getHitPoints() == 50);

    tower.setStrategy(nullptr);  // ignored
    CHECK(tower.getStrategy() == "STRONGEST");

    // The TARGET button cycles: exit -> tower -> strongest -> weakest -> exit.
    DirectDamageTower cycling(0, 0);
    cycling.cycleStrategies();
    CHECK(cycling.getStrategy() == "NEAREST TO TOWER");
    cycling.cycleStrategies();
    CHECK(cycling.getStrategy() == "STRONGEST");
    cycling.cycleStrategies();
    CHECK(cycling.getStrategy() == "WEAKEST");
    cycling.cycleStrategies();
    CHECK(cycling.getStrategy() == "NEAREST TO EXIT");
}

// ------------------------------------------------ Assignment 3: Decorator

/** @brief Fires one shot from tower at the critters (the tower is ready at the start). */
void fireOnce(Tower& tower, std::vector<Critter*>& critters) {
    tower.update(0.f, critters);
}

void testLevelUpDecorator() {
    std::cout << "\n[Decorator] Wrapping a tower in LevelUpDecorator upgrades it\n";
    std::unique_ptr<Tower> tower = std::make_unique<DirectDamageTower>(2, 3);
    const int power1 = tower->getPower();
    const float range1 = tower->getRange();
    const std::string typeName = tower->getTypeName();

    tower = std::make_unique<LevelUpDecorator>(std::move(tower));
    CHECK(tower->getLevel() == 2);
    CHECK(tower->getPower() > power1);
    CHECK(tower->getRange() > range1);
    // Still the same tower: same type and cell.
    CHECK(tower->getTypeName() == typeName);
    CHECK(tower->getRow() == 2 && tower->getCol() == 3);

    // Strategy and upgrades reach the wrapped tower.
    tower->setStrategy(std::make_unique<WeakestStrategy>());
    CHECK(tower->getStrategy() == "WEAKEST");
    CHECK(tower->upgrade());
    CHECK(tower->getLevel() == 3);
}

void testEffectDecorators() {
    std::cout << "\n[Decorator] Splash, burning and freezing add effects to a tower's shots\n";
    // The tower shoots 'target' (furthest along); 'beside' is 1 cell from it
    // and 'away' is more than 1.25 cells from it.
    auto makeCritters = [](Critter& target, Critter& beside, Critter& away) {
        target.setPathIndex(5);
        beside.setPathIndex(1);
        away.setPathIndex(0);
        return std::vector<Critter*>{&target, &beside, &away};
    };

    // Without decorators: only the target is hit, no burn, no slow.
    Critter t0(CritterKind::Normal, 100, 1.f, 0, 1), b0(CritterKind::Normal, 100, 1.f, 0, 2),
        a0(CritterKind::Normal, 100, 1.f, 2, 0);
    std::vector<Critter*> plainCritters = makeCritters(t0, b0, a0);
    DirectDamageTower plain(0, 0);
    CHECK(plain.getEffectTags().empty());
    fireOnce(plain, plainCritters);
    const int hpAfterPlainShot = t0.getHitPoints();
    CHECK(hpAfterPlainShot < 100);
    CHECK(b0.getHitPoints() == 100);
    t0.updateEffects(1.f);
    CHECK(t0.getHitPoints() == hpAfterPlainShot);  // no burn
    CHECK(t0.getSpeed() == t0.getBaseSpeed());     // no slow

    // Splash: the critter beside the target is hit too, the one further away is not.
    Critter t1(CritterKind::Normal, 100, 1.f, 0, 1), b1(CritterKind::Normal, 100, 1.f, 0, 2),
        a1(CritterKind::Normal, 100, 1.f, 2, 0);
    std::vector<Critter*> splashCritters = makeCritters(t1, b1, a1);
    std::unique_ptr<Tower> splash =
        std::make_unique<SplashDecorator>(std::make_unique<DirectDamageTower>(0, 0));
    CHECK(splash->hasEffect("SPLASH") && !splash->hasEffect("BURN"));
    fireOnce(*splash, splashCritters);
    CHECK(t1.getHitPoints() == hpAfterPlainShot);  // the target takes the same damage
    CHECK(b1.getHitPoints() < 100);
    CHECK(a1.getHitPoints() == 100);

    // Burning: the target keeps losing hit points after the shot.
    Critter t2(CritterKind::Normal, 100, 1.f, 0, 1), b2(CritterKind::Normal, 100, 1.f, 0, 2),
        a2(CritterKind::Normal, 100, 1.f, 2, 0);
    std::vector<Critter*> burnCritters = makeCritters(t2, b2, a2);
    std::unique_ptr<Tower> burning =
        std::make_unique<BurningDecorator>(std::make_unique<DirectDamageTower>(0, 0));
    fireOnce(*burning, burnCritters);
    CHECK(t2.getHitPoints() == hpAfterPlainShot);
    t2.updateEffects(1.f);
    CHECK(t2.getHitPoints() < hpAfterPlainShot);
    CHECK(b2.getHitPoints() == 100);  // only the target burns

    // Freezing: the target is slowed down.
    Critter t3(CritterKind::Normal, 100, 1.f, 0, 1), b3(CritterKind::Normal, 100, 1.f, 0, 2),
        a3(CritterKind::Normal, 100, 1.f, 2, 0);
    std::vector<Critter*> freezeCritters = makeCritters(t3, b3, a3);
    std::unique_ptr<Tower> freezing =
        std::make_unique<FreezingDecorator>(std::make_unique<DirectDamageTower>(0, 0));
    fireOnce(*freezing, freezeCritters);
    CHECK(t3.getSpeed() < t3.getBaseSpeed());
    CHECK(b3.getSpeed() == b3.getBaseSpeed());
}

void testStackedDecorators() {
    std::cout << "\n[Decorator] Decorators stack: one shot applies every effect\n";
    std::unique_ptr<Tower> tower = std::make_unique<DirectDamageTower>(0, 0);
    tower = std::make_unique<SplashDecorator>(std::move(tower));
    tower = std::make_unique<FreezingDecorator>(std::move(tower));
    tower = std::make_unique<BurningDecorator>(std::move(tower));
    tower = std::make_unique<LevelUpDecorator>(std::move(tower));

    CHECK(tower->hasEffect("SPLASH") && tower->hasEffect("FREEZE") && tower->hasEffect("BURN"));
    CHECK(tower->getEffectTags() == "BURN FREEZE SPLASH");  // outermost first
    CHECK(tower->getLevel() == 2);

    Critter target(CritterKind::Normal, 300, 1.f, 0, 1);
    Critter beside(CritterKind::Normal, 300, 1.f, 0, 2);
    target.setPathIndex(5);
    beside.setPathIndex(1);
    std::vector<Critter*> critters = {&target, &beside};
    fireOnce(*tower, critters);
    const int hpAfterShot = target.getHitPoints();
    CHECK(hpAfterShot < 300);
    CHECK(beside.getHitPoints() < 300);           // splash
    CHECK(target.getSpeed() < target.getBaseSpeed());  // freeze
    target.updateEffects(1.f);
    CHECK(target.getHitPoints() < hpAfterShot);   // burn
}

// ------------------------------------------- Final project: Boss and Sniper

void testBossCritter() {
    std::cout << "\n[Boss] The boss is tough, slow, resists slows and costs a whole heart\n";
    const Critter normal = CritterFactory::createCritter(CritterKind::Normal, 5);
    Critter boss = CritterFactory::createCritter(CritterKind::Boss, 5);
    CHECK(boss.getReward() == 4 * normal.getReward());
    CHECK(boss.getStrength() == normal.getStrength() + 3);

    // A slow to 60% speed only slows a boss to 80%.
    boss.applySlow(0.6f, 2.f);
    CHECK(std::fabs(boss.getSpeed() - 0.8f * boss.getBaseSpeed()) < 0.001f);

    // Wave 5 ends with one boss. If only the boss gets through, the player loses
    // a whole heart (two halves) and the boss's coins.
    const std::vector<Position> path = makeStraightMap().findPath();
    CritterGroupGenerator wave(5);
    spawnAll(wave, path);
    int toSteal = 0;
    for (Critter* c : wave.getActiveCritterPointers()) {
        if (c->getKind() == CritterKind::Boss) {
            toSteal = c->getCoinsStolen();
        } else {
            c->takeDamage(c->getMaxHitPoints());
        }
    }
    wave.collectCoinsEarned();
    for (int i = 0; i < 60 * 60 && wave.activeCrittersLeft() > 0; ++i) {
        wave.moveAlongPath(path, kFrame);
    }
    CHECK(toSteal > 0);
    CHECK(wave.collectCoinsStolen() == toSteal);
    CHECK(wave.collectCrittersEscaped() == 2);
}

void testSniperTower() {
    std::cout << "\n[Sniper] Long range, slow fire, aims at the strongest, double damage to a boss\n";
    SniperTower sniper(0, 0);
    DirectDamageTower direct(0, 0);
    CHECK(sniper.getTypeName() == "Sniper");
    CHECK(sniper.getBuyCost() > direct.getBuyCost());
    CHECK(sniper.getRange() >= 2.f * direct.getRange());  // at least twice as far
    CHECK(sniper.getPower() > direct.getPower());
    CHECK(sniper.getFireRate() < direct.getFireRate());
    CHECK(sniper.getStrategy() == "STRONGEST");

    // Two critters in range: the sniper shoots the one with more hit points.
    Critter weak(CritterKind::Normal, 100, 1.f, 0, 4);
    Critter tough(CritterKind::Normal, 300, 1.f, 0, 3);
    weak.setPathIndex(4);
    tough.setPathIndex(3);
    std::vector<Critter*> critters = {&weak, &tough};
    sniper.update(0.f, critters);
    CHECK(weak.getHitPoints() == 100);
    CHECK(tough.getHitPoints() == 300 - sniper.getPower());

    // Against a boss the same shot does double damage.
    SniperTower bossHunter(0, 0);
    Critter boss(CritterKind::Boss, 1000, 0.5f, 0, 2);
    std::vector<Critter*> bossOnly = {&boss};
    bossHunter.update(0.f, bossOnly);
    CHECK(boss.getHitPoints() == 1000 - 2 * bossHunter.getPower());

    // Upgrades and decorators work on it like on every other tower.
    std::unique_ptr<Tower> wrapped = std::make_unique<SniperTower>(1, 1);
    wrapped = std::make_unique<FreezingDecorator>(std::move(wrapped));
    wrapped = std::make_unique<LevelUpDecorator>(std::move(wrapped));
    CHECK(wrapped->getTypeName() == "Sniper" && wrapped->getLevel() == 2);
    CHECK(wrapped->hasEffect("FREEZE"));
}

void testStreamOperators() {
    std::cout << "\n[operator<<] Towers and critters can be written to any stream\n";
    std::ostringstream critterText;
    const Critter boss = CritterFactory::createCritter(CritterKind::Boss, 5);
    critterText << boss;
    CHECK(critterText.str() == "Boss critter LV5: HP 750/750, speed 0.6, reward $100, steals $24");

    std::ostringstream towerText;
    std::unique_ptr<Tower> tower = std::make_unique<DirectDamageTower>(1, 3);
    tower = std::make_unique<SplashDecorator>(std::move(tower));
    towerText << *tower;  // a decorated tower is described through its virtual getters
    CHECK(towerText.str() == "Direct tower LV1 at (1, 3): range 2.5, power 25, fire 1.2/s, "
                             "target NEAREST TO EXIT, effects SPLASH");

    // Writes chain, and the stream's own number format is left as it was.
    std::ostringstream chained;
    chained << 1.25 << " " << boss << " " << 1.25;
    CHECK(chained.str().rfind("1.25 Boss critter", 0) == 0);
    CHECK(chained.str().substr(chained.str().size() - 4) == "1.25");
}

}  // namespace

int main() {
    std::cout << "Tower Defense - tests\n";

    testMapCreation();
    testMapSetters();
    testMapValidity();
    testMapPath();
    testMapTowerPlacement();
    testMapExamples();
    testPlayableMaps();
    testMapEditor();

    testTowerLevels();
    testTowerSelling();
    testTowerTargeting();
    testTowerTypes();
    testTowerObserver();
    testMapObserver();
    testCritterObserver();

    testCritterStats();
    testCritterDamage();
    testCritterFactory();
    testWaveCreation();
    testWaveSpawning();
    testWaveMovement();
    testWaveCoins();
    testCritterOverlap();
    testWaveEnds();

    testTargetingStrategies();
    testTowerStrategySwitching();
    testLevelUpDecorator();
    testEffectDecorators();
    testStackedDecorators();

    testBossCritter();
    testSniperTower();
    testStreamOperators();

    std::cout << "\n" << (checks - failures) << " / " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
