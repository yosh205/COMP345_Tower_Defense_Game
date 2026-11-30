/**
 * @file Critter.h
 * @brief Declares Critter: an enemy with hit points, speed, level, reward and strength.
 *
 * Critters are created in waves by CritterGroupGenerator, which also moves them
 * along the path. Towers damage and slow them through takeDamage() and applySlow().
 */
#ifndef Critter_h
#define Critter_h

#include <iosfwd>
#include <string>

#include "../Observer/Observable.h"

/** @brief Kind of critter; some towers deal bonus damage to certain kinds. */
enum class CritterKind {
    Normal,  ///< No special resistances or weaknesses.
    Armored, ///< Extra hit points; takes bonus damage from direct towers.
    Fast,    ///< Higher base speed; more affected by slow towers.
    Boss     ///< Joins the waves from wave 5: many hit points, slow, slowed only half
             ///< as much, pays a big reward and costs a whole heart if it escapes.
};

/**
 * @brief An enemy that walks the path and can be damaged or slowed by towers.
 *
 * Game rules: a critter dies when its hit points reach 0 and then pays its
 * reward (proportional to its level). If it reaches the exit first, it steals
 * coins according to its strength.
 */
class Critter : public Observable {
public:
    /**
     * @param kind      Critter kind (affects speed and some tower bonuses).
     * @param maxHitPoints Starting / maximum hit points.
     * @param baseSpeed Cells per second while not slowed.
     * @param row       Starting row (usually the entry).
     * @param col       Starting column (usually the entry).
     * @param level     Difficulty level, 1 or higher (values below 1 become 1).
     *                  The reward and strength are calculated from it.
     */
    Critter(CritterKind kind, int maxHitPoints, float baseSpeed, int row, int col,
            int level = 1);

    /** @return The kind of critter (Normal, Armored, Fast or Boss). */
    CritterKind getKind() const;
    /** @return Hit points left (0 means dead). */
    int getHitPoints() const;
    /** @return Hit points the critter started with. */
    int getMaxHitPoints() const;
    /** @return True while the critter has more than 0 hit points. */
    bool isAlive() const;

    /** @return Current movement speed (base speed after slow). */
    float getSpeed() const;
    /** @return Speed in cells per second when not slowed. */
    float getBaseSpeed() const;

    /** @return Current row; fractional while the critter is between two cells. */
    float getRow() const;
    /** @return Current column; fractional while the critter is between two cells. */
    float getCol() const;
    /**
     * @brief Places the critter at (row, col) on the map, in cells.
     * @param row Row (may be fractional between two cells).
     * @param col Column (may be fractional between two cells).
     */
    void setPosition(float row, float col);

    /**
     * @return Distance travelled along the path, in cells (e.g. 2.5 = halfway
     *         between the 3rd and 4th path cells). Used for smooth movement.
     */
    float getProgress() const;
    /**
     * @brief Adds cellsMoved to the distance travelled along the path.
     * @param cellsMoved Distance moved this frame, in cells.
     */
    void addProgress(float cellsMoved);
    /**
     * @brief Sets the distance travelled along the path. Used when a critter
     * must wait because the next tile is already occupied.
     * @param value Distance from the entry, in cells. Negative values become 0.
     */
    void setProgress(float value);

    /**
     * @brief How far along the path this critter is (0 = entry).
     * Towers that prefer "first" targets use the highest index in range.
     * @return Index of the path cell the critter is on.
     */
    int getPathIndex() const;
    /**
     * @brief Sets the index of the path cell the critter is on (0 = entry).
     * @param index Index into the path from Map::findPath().
     */
    void setPathIndex(int index);

    /**
     * @brief Reduces hit points; clamps at 0.
     * @param amount Damage to deal; 0 or less does nothing.
     */
    void takeDamage(int amount);

    /**
     * @brief Multiplies speed by factor for durationSeconds.
     * Stronger slows (lower factor) replace weaker ones; durations refresh.
     * A boss loses only half as much speed (a factor of 0.6 slows it to 0.8).
     * @param factor          Speed multiplier, between 0 and 1 (e.g. 0.6 = 60% speed).
     * @param durationSeconds How long the slow lasts, in seconds.
     */
    void applySlow(float factor, float durationSeconds);

    /**
     * @brief Starts (or refreshes) a burn that deals damagePerSecond for durationSeconds.
     * Used by BurningDecorator towers.
     * @param damagePerSecond Hit points removed each second while burning.
     * @param durationSeconds How long the burn lasts.
     */
    void applyBurn(float damagePerSecond, float durationSeconds);

    /**
     * @brief Advances slow and burn timers. Call once per frame with frame dt.
     * @param dt Seconds since the last frame.
     */
    void updateEffects(float dt);

    /**
     * @brief Euclidean distance in cells from this critter to (row, col).
     * @param row Row of the other position (e.g. a tower's cell).
     * @param col Column of the other position.
     * @return Straight-line distance, in cells.
     */
    float distanceTo(int row, int col) const;

    /** @return Difficulty level of this critter (1 = easiest). */
    int getLevel() const;

    /**
     * @return Coins the player earns for killing this critter.
     * Game rule: the reward is proportional to the level (5 coins per level),
     * plus 50% for Armored critters because they are harder to kill.
     */
    int getReward() const;

    /**
     * @return How dangerous this critter is when it reaches the exit.
     * Equal to its level, plus 1 for Fast critters because they are harder to stop.
     */
    int getStrength() const;

    /**
     * @return Coins stolen from the player when this critter reaches the exit.
     * Game rule: determined by strength (3 coins per point of strength).
     */
    int getCoinsStolen() const;

    /**
     * @return This critter's id, unique among all critters created so far.
     * Copies of a critter keep its id, so the game can find the same critter
     * again after the wave's vector moves critters around.
     */
    int getId() const;

private:
    CritterKind kind;     ///< Normal, Armored or Fast.
    int maxHitPoints;     ///< Starting hit points.
    int hitPoints;        ///< Hit points left; 0 = dead.
    float baseSpeed;      ///< Cells per second when not slowed.
    float slowFactor;     ///< 1 = normal; < 1 = slowed.
    float slowTimeLeft;   ///< Seconds remaining on the current slow.
    float burnDps = 0.f;      ///< Burn damage per second while burnTimeLeft > 0.
    float burnTimeLeft = 0.f; ///< Seconds remaining on the current burn.
    float burnCarry = 0.f;    ///< Fractional burn damage waiting to be applied.
    float row;            ///< Current row (fractional between cells).
    float col;            ///< Current column (fractional between cells).
    int pathIndex;        ///< Index of the path cell the critter is on (0 = entry).
    float progress = 0.f; ///< Cells travelled along the path.
    int level;     ///< Difficulty level, 1 or higher.
    int reward;    ///< Coins earned when killed (set from level and kind).
    int strength;  ///< Sets the coins stolen at the exit (set from level and kind).
    int id;             ///< Unique id, given by the constructor.
    static int nextID;  ///< Id for the next critter created: 0, 1, 2, ...
};

/**
 * @param kind A critter kind.
 * @return Its name, e.g. "Boss".
 */
std::string toString(CritterKind kind);

/**
 * @brief Writes a one-line description of a critter (operator overloading), e.g.
 * "Boss critter LV5: HP 750/750, speed 0.6, reward $100, steals $24".
 * @param out     The stream to write to (std::cout, a file, a std::ostringstream...).
 * @param critter The critter to describe.
 * @return out, so writes can be chained: std::cout << a << b.
 */
std::ostream& operator<<(std::ostream& out, const Critter& critter);

#endif // Critter_h
