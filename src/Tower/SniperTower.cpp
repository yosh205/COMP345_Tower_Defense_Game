/**
 * @file SniperTower.cpp
 * @brief Implements SniperTower. Function docs are in SniperTower.h.
 */
#include "SniperTower.h"

#include <memory>

#include "TargetingStrategy.h"

SniperTower::SniperTower(int row, int col)
    : Tower(row, col,
            /*buyCost*/ 200,
            /*baseRange*/ 5.0f,
            /*basePower*/ 60,
            /*baseFireRate*/ 0.4f,
            /*maxLevel*/ 3) {
    // A sniper is best used on the toughest critter it can see.
    setStrategy(std::make_unique<StrongestStrategy>());
}

std::string SniperTower::getTypeName() const { return "Sniper"; }

void SniperTower::fireAt(Critter& target, std::vector<Critter*>& /*allCritters*/) {
    int damage = power;
    if (target.getKind() == CritterKind::Boss) {
        damage *= 2;
    }
    target.takeDamage(damage);
}
