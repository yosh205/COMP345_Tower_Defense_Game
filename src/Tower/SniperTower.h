/**
 * @file SniperTower.h
 * @brief Long-range tower that hits hard but fires slowly.
 */
#ifndef SniperTower_h
#define SniperTower_h

#include "Tower.h"

/**
 * @brief Long-range tower: one powerful shot every few seconds.
 *
 * Costs 200; range 5 cells, power 60, 0.4 shots per second at level 1; up to level 3.
 * Deals double damage to Boss critters. A new sniper aims at the STRONGEST critter
 * in range (Strategy pattern); the player can change this with the TARGET button.
 */
class SniperTower : public Tower {
public:
    /**
     * @brief Creates a level-1 Sniper tower.
     * @param row Row of the scenery cell it is placed on.
     * @param col Column of the scenery cell it is placed on.
     */
    SniperTower(int row, int col);

    std::string getTypeName() const override;

protected:
    /**
     * @brief Deals power damage to the target, doubled against a Boss.
     * @param target      The critter selected by selectTarget().
     * @param allCritters All critters on the map (unused here).
     */
    void fireAt(Critter& target, std::vector<Critter*>& allCritters) override;
};

#endif // SniperTower_h
