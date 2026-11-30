/**
 * @file Tower.h
 * @brief Base tower: cost, levels, range, fire rate, and target selection.
 *
 * Subclasses differ mainly in fireAt() behaviour (direct, area, slow, …).
 */
#ifndef Tower_h
#define Tower_h

#include <string>
#include <vector>
#include <iostream>
#include <memory>

#include "../Critter/Critter.h"
#include "../Observer/Observable.h"

#include "TargetingStrategy.h"

/**
 * @brief Abstract tower placed on a scenery cell.
 *
 * Buying cost, refund value, range, power and rate of fire scale with level.
 * update() handles cooldown, finds targets in range, selects one, and shoots.
 *
 * Game rules:
 * - A tower is bought at level 1 for getBuyCost() and can only stand on a scenery cell.
 * - Each upgrade costs getUpgradeCost() and raises power by 25%, range by 15% and
 *   rate of fire by 10% (per level above 1), up to getMaxLevel().
 * - Selling refunds getRefundValue(): 70% of everything spent on the tower.
 * - When operating, the tower detects critters in range, selects the one furthest
 *   along the path, and shoots it. The effect of the shot depends on the subclass
 *   (DirectDamageTower, AreaDamageTower, SlowingTower).
 *
 * Tower is an Observable. upgrade() notifies attached observers after the new
 * level, range, power and rate of fire are in place, so a view can redraw.
 */
class Tower : public Observable {
public:
    /** @brief Virtual so towers can be deleted through a Tower pointer. */
    virtual ~Tower() = default;

    /** @return Short name for UI / logging (e.g. "Direct", "Area", "Slow"). */
    virtual std::string getTypeName() const = 0;

    /** @return Row of the map cell the tower stands on. */
    virtual int getRow() const;
    /** @return Column of the map cell the tower stands on. */
    virtual int getCol() const;
    /** @return Current level, from 1 to getMaxLevel(). */
    virtual int getLevel() const;
    /** @return Highest level this tower can be upgraded to. */
    virtual int getMaxLevel() const;

    /** @return Cost paid to buy this tower at level 1. */
    virtual int getBuyCost() const;

    /** @return Cost to upgrade from the current level to the next, or 0 if max. */
    virtual int getUpgradeCost() const;

    /** @return Sell refund for the current level (portion of money spent). */
    virtual int getRefundValue() const;

    /** @return Range at the current level, in map cells (distance from the tower's cell). */
    virtual float getRange() const;
    /** @return Damage (or effect strength) of one shot at the current level. */
    virtual int getPower() const;

    /** @return Shots per second at the current level. */
    virtual float getFireRate() const;

    /** @return Current targeting strategy's name for the sidebar. */
    virtual std::string getStrategy() const;

    /** @brief Replaces the tower's targeting strategy. */
    virtual void setStrategy(std::unique_ptr<TargetingStrategy> newStrategy);

    /** @return True if the tower is below its maximum level. */
    virtual bool canUpgrade() const;

    /**
     * @brief Pays upgradeCost (caller handles gold) and raises level by one.
     * @return true if upgraded, false if already at max level.
     */
    virtual bool upgrade();

    /**
     * @brief Each frame: tick cooldown, then detect / select / shoot.
     * Uses virtual getters and fireAt() so decorators on the outside take effect.
     * @param dt       Seconds since last frame.
     * @param critters Living and dead critters; dead ones are skipped.
     */
    virtual void update(float dt, std::vector<Critter*>& critters);

    /**
     * @brief Finds the critters this tower can currently shoot.
     * @param critters All critters on the map (null or dead ones are skipped).
     * @return Critters currently within range (alive only).
     */
    virtual std::vector<Critter*> detectTargets(const std::vector<Critter*>& critters) const;

    /**
     * @brief Asks the current TargetingStrategy which critter would be shot, without firing.
     * @param critters Living and dead critters; dead ones are skipped.
     * @return The chosen critter, or nullptr if none are in range.
     */
    Critter* peekTarget(const std::vector<Critter*>& critters) const;

    /**
     * @return Direction the tower is facing, in degrees: 0 = right (+col),
     *         90 = down (+row), clockwise as in SFML. Follows the current target.
     */
    float getFacingDegrees() const;

    /** @return True only during the update() in which the tower fired a shot. */
    bool hasJustFired() const;

    /** @return Row of the target at the moment of the last shot (for drawing the projectile). */
    float getLastTargetRow() const;

    /** @return Column of the target at the moment of the last shot. */
    float getLastTargetCol() const;

    /** @brief Cycles nearest-exit → nearest-tower → strongest → weakest. */
    virtual void cycleStrategies();

    /**
     * @brief Picks which detected critter to shoot (Strategy pattern).
     * @param inRange Critters returned by detectTargets().
     * @return The critter to shoot, or nullptr if there is none.
     */
    virtual Critter* selectTarget(const std::vector<Critter*>& inRange) const;

    /**
     * @brief Apply this tower's shot effect to the chosen target.
     * Public so decorators can call the wrapped tower's fireAt().
     * @param target     Selected critter (guaranteed alive and in range).
     * @param allCritters Full list (area towers may hit neighbours too).
     */
    virtual void fireAt(Critter& target, std::vector<Critter*>& allCritters) = 0;

    /**
     * @return True if this tower (or a decorator around it) has the given effect tag
     *         ("SPLASH", "BURN", "FREEZE").
     */
    virtual bool hasEffect(const std::string& tag) const;

    /** @return Space-separated decorator tags for the sidebar, or empty. */
    virtual std::string getEffectTags() const;

    /**
     * @brief Adds gold spent on special effects to the refund basis.
     * @param gold Amount paid for a decorator (or other investment).
     */
    virtual void addInvestment(int gold);

protected:
    /**
     * @brief Creates a level-1 tower. Only subclasses call this, with their own stats.
     * @param row           Placement row (scenery cell).
     * @param col           Placement column.
     * @param buyCost       Purchase price at level 1.
     * @param baseRange     Range in cells at level 1.
     * @param basePower     Damage (or effect strength) at level 1.
     * @param baseFireRate  Shots per second at level 1.
     * @param maxLevel      Highest level (inclusive), at least 1.
     */
    Tower(int row, int col, int buyCost, float baseRange, int basePower,
          float baseFireRate, int maxLevel);

    /** @brief Recalculates range, power and fire rate from level. */
    void refreshStats();

    int row;          ///< Row of the tower's cell.
    int col;          ///< Column of the tower's cell.
    int level;        ///< Current level (starts at 1).
    int maxLevel;     ///< Highest level allowed.
    int buyCost;      ///< Purchase price at level 1; also sets the upgrade costs.
    int totalSpent;   ///< Buy + all upgrades so far (basis for refund).
    float baseRange;  ///< Range at level 1, in cells.
    int basePower;    ///< Power at level 1.
    float baseFireRate; ///< Shots per second at level 1.
    float range;      ///< Range at the current level (set by refreshStats()).
    int power;        ///< Power at the current level (set by refreshStats()).
    float fireRate;   ///< Shots per second at the current level (set by refreshStats()).
    float cooldown;   ///< Seconds until the next shot is allowed.
    float facingDegrees = 0.f;  ///< Current aim; 0 = facing right.
    bool justFired = false;     ///< Set by update() on the frame a shot is fired.
    float lastTargetRow = 0.f;  ///< Target row at the last shot.
    float lastTargetCol = 0.f;  ///< Target column at the last shot.
    std::unique_ptr<TargetingStrategy> targetingStrategy;  ///< Chooses which critter to shoot (Strategy pattern).
    int strategyID;  ///< Current strategy: 0 nearest exit, 1 nearest tower, 2 strongest, 3 weakest.

};

/**
 * @brief Writes a one-line description of a tower (operator overloading), e.g.
 * "Direct tower LV2 at (1, 3): range 2.9, power 31, fire 1.3/s, target NEAREST TO EXIT, effects SPLASH".
 *
 * It only uses Tower's virtual getters, so it also describes a decorated tower correctly.
 * @param out   The stream to write to (std::cout, a file, a std::ostringstream...).
 * @param tower The tower to describe.
 * @return out, so writes can be chained: std::cout << a << b.
 */
std::ostream& operator<<(std::ostream& out, const Tower& tower);

#endif // Tower_h
