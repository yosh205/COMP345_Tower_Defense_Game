/**
 * @file CritterGroupGenerator.h
 * @brief Declares CritterGroupGenerator, which creates a wave of critters and runs it on the map.
 */
#ifndef CritterGroupGenerator_h
#define CritterGroupGenerator_h

#include "Critter.h"
#include <string>
#include <vector>
#include <queue>
#include "../Map/Map.h"

/**
 * @brief Creates the group of critters for one wave and moves them along the path.
 *
 * Game rules:
 * - A new generator is created at the start of each wave (when the player clicks
 *   Start Wave). Its critters are adapted to the wave number: their level equals
 *   the wave number, and their hit points and speed grow with it, so every wave
 *   is harder than the one before.
 * - Critters wait in a queue and enter the map one after another at the entry
 *   (findNextCritter()), then walk toward the exit along Map::findPath() (moveAlongPath()).
 * - By default each path tile holds at most one critter: a critter stays a full
 *   cell behind the one in front of it, and the next critter does not enter
 *   while the entry tile is taken. setAllowOverlap(true) lets critters stack.
 * - A critter killed by towers gives the player its reward; a critter that reaches
 *   the exit steals coins. The game collects these with collectCoinsEarned() and
 *   collectCoinsStolen().
 */
class CritterGroupGenerator {
public:
	/**
	 * @brief Creates the critters of a wave and puts them in the waiting queue.
	 *
	 * The critters come from CritterFactory::createWave(): the number of each kind
	 * and their stats depend on the wave number, so every wave is harder than the last.
	 * @param waveNb The wave number, starting at 1. Also used as every critter's level.
	 */
	CritterGroupGenerator(int waveNb);

	/**
	 * @brief Chooses whether two critters may occupy the same path tile.
	 * Overlap is off until this is called. The choice applies to critters
	 * already on the map as well as those still waiting to enter.
	 * @param allow True to let critters stack on a tile, false to keep one per tile.
	 */
	void setAllowOverlap(bool allow);

	/** @return True when critters may share a path tile. */
	bool allowsOverlap() const;

	/**
	 * @brief Moves the next waiting critter onto the map at the entry.
	 * Does nothing when no critters are waiting, or when overlap is off and
	 * another critter is still on the entry tile.
	 * @param path The route from Map::findPath(); the critter is placed on path[0] (the entry).
	 * @return True if a critter entered the map.
	 */
	bool findNextCritter(const std::vector<Position> path);

	/**
	 * @brief Moves every critter on the map forward along the path for one frame.
	 *
	 * For each critter, in this order:
	 * 1. If it was killed (0 hit points), its reward is added to the coins earned and it is removed.
	 * 2. Otherwise it moves getSpeed() * dt cells toward the exit (slows included), never backwards.
	 *    When overlap is off, it stops at the edge of a tile that another critter still occupies.
	 * 3. If it reaches the exit, the coins it steals are added to the coins stolen and it is removed.
	 *
	 * @param path The route from Map::findPath(), entry first and exit last.
	 * @param dt   Seconds since the last frame.
	 */
	void moveAlongPath(std::vector<Position> path, float dt);

	/**
	 * @brief Removes the critter at critterIndex from the critters on the map.
	 * Does nothing if the index is out of range. Does not pay any reward or theft.
	 * @param critterIndex Index into getActiveCritters().
	 * @return Always 0.
	 */
	int deleteCritter(int critterIndex);

	/**
	 * @brief Coins earned from critters killed since the last call, then resets to 0.
	 * Game rule: each killed critter gives Critter::getReward() coins (proportional to its level).
	 * Call once per frame and add the result to the player's gold.
	 * @return Coins earned since the last call.
	 */
	int collectCoinsEarned();

	/**
	 * @brief Coins stolen by critters that reached the exit since the last call, then resets to 0.
	 * Game rule: each escaped critter steals Critter::getCoinsStolen() coins (based on its strength).
	 * Call once per frame and subtract the result from the player's gold.
	 * @return Coins stolen since the last call.
	 */
	int collectCoinsStolen();

	/**
	 * @brief Critters that reached the exit since the last call, then resets to 0.
	 * Each one costs the player half a heart; a boss counts twice (a whole heart).
	 * Call once per frame.
	 * @return Half hearts lost to escapes since the last call.
	 */
	int collectCrittersEscaped();

	/** @return Number of critters currently on the map (not counting those still waiting). */
	int activeCrittersLeft();

	/**
	 * @brief Critters of this wave not yet killed or escaped: those waiting to
	 * enter plus those on the map. The wave is over when this reaches 0.
	 * @return Number of critters still in play in this wave.
	 */
	int crittersRemaining() const;

	/** @return Read-only access to the critters on the map, for drawing (see CritterView). */
	const std::vector<Critter>& getActiveCritters() const { return activeCritters; }

	/**
	 * @brief Pointers to the critters currently on the map, for towers to target.
	 *
	 * Towers take Critter* so their shots (damage, slow) change the critters
	 * stored in this group. getActiveCritters() cannot be used for that because
	 * it only gives read-only access.
	 *
	 * The pointers point into activeCritters, a std::vector. When critters are
	 * added or removed (findNextCritter / moveAlongPath) the vector may move its
	 * elements, which would make old pointers invalid. So call this again every
	 * frame instead of keeping the list.
	 *
	 * @return One pointer per active critter, in the same order as getActiveCritters().
	 */
	std::vector<Critter*> getActiveCritterPointers();


private:
	int difficultyLevel;                  ///< Not used yet (the wave number passed to the constructor sets the difficulty).
	std::vector<Critter> activeCritters;  ///< Critters currently walking on the map.
	std::queue<Critter> pendingCritters;  ///< Critters of this wave waiting to enter, in order.

	/**
	 * @brief Adds a critter to the end of the waiting queue.
	 * @param crit The critter to add (copied into the queue).
	 * @return Always 0.
	 */
	int addCritterToGroup(Critter crit);

	bool allowOverlap = false; ///< False: at most one critter on each path tile.

	int coinsEarned = 0;     ///< Rewards from killed critters, not yet collected.
	int coinsStolen = 0;     ///< Coins taken by escaped critters, not yet collected.
	int crittersEscaped = 0; ///< Critters that reached the exit, not yet collected.
};

#endif
