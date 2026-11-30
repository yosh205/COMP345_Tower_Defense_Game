/**
 * @file Tower.cpp
 * @brief Implements shared tower buy / upgrade / sell / combat loop.
 */
#include "Tower.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>

namespace {
constexpr float kRefundRatio = 0.70f; // 70% of money spent when sold
}

Tower::Tower(int row, int col, int buyCost, float baseRange, int basePower,
    float baseFireRate, int maxLevel)
    : row(row),
    col(col),
    level(1),
    maxLevel(std::max(1, maxLevel)),
    buyCost(buyCost),
    totalSpent(buyCost),
    baseRange(baseRange),
    basePower(basePower),
    baseFireRate(baseFireRate),
    range(0.f),
    power(0),
    fireRate(0.f),
    cooldown(0.f), strategyID(0)
    {
    refreshStats();
    this->targetingStrategy = std::make_unique<NearestToExitStrategy>();
    }

int Tower::getRow() const { return row; }
int Tower::getCol() const { return col; }
int Tower::getLevel() const { return level; }
int Tower::getMaxLevel() const { return maxLevel; }
int Tower::getBuyCost() const { return buyCost; }

int Tower::getUpgradeCost() const {
    if (!canUpgrade()) {
        return 0;
    }
    // Each next level costs more than the last.
    return buyCost + level * (buyCost / 2);
}

int Tower::getRefundValue() const {
    return static_cast<int>(totalSpent * kRefundRatio);
}

float Tower::getRange() const { return range; }
int Tower::getPower() const { return power; }
float Tower::getFireRate() const { return fireRate; }
float Tower::getFacingDegrees() const { return facingDegrees; }
bool Tower::hasJustFired() const { return justFired; }
float Tower:: getLastTargetRow() const { return lastTargetRow; }
float Tower:: getLastTargetCol() const { return lastTargetCol; }

std::string Tower::getStrategy() const {
    return this->targetingStrategy->getName();
}

void Tower::setStrategy(std::unique_ptr<TargetingStrategy> newStrategy) {
    if (newStrategy == nullptr) return;
    this->targetingStrategy = std::move(newStrategy);
    notify();
}

void Tower::cycleStrategies() {
    // Cycle from whatever strategy is currently set (works after setStrategy too).
    const std::string name = targetingStrategy ? targetingStrategy->getName() : "";
    if (name == "NEAREST TO EXIT") {
        strategyID = 1;
        targetingStrategy = std::make_unique<NearestToTowerStrategy>();
    } else if (name == "NEAREST TO TOWER") {
        strategyID = 2;
        targetingStrategy = std::make_unique<StrongestStrategy>();
    } else if (name == "STRONGEST") {
        strategyID = 3;
        targetingStrategy = std::make_unique<WeakestStrategy>();
    } else {
        strategyID = 0;
        targetingStrategy = std::make_unique<NearestToExitStrategy>();
    }
    notify();
}

bool Tower::canUpgrade() const { return level < maxLevel; }

bool Tower::upgrade() {
    if (!canUpgrade()) {
        return false;
    }
    totalSpent += getUpgradeCost();
    ++level;
    refreshStats();
    // Stats changed: ask every attached observer to redraw this tower.
    notify();
    return true;
}

void Tower::refreshStats() {
    // Gradual capacity increase per level.
    const float levelBonus = 1.f + 0.25f * static_cast<float>(level - 1);
    range = baseRange * (1.f + 0.15f * static_cast<float>(level - 1));
    power = static_cast<int>(basePower * levelBonus);
    fireRate = baseFireRate * (1.f + 0.10f * static_cast<float>(level - 1));
}

std::vector<Critter*> Tower::detectTargets(const std::vector<Critter*>& critters) const {
    std::vector<Critter*> inRange;
    const float reach = getRange();
    const int r = getRow();
    const int c = getCol();
    for (Critter* critter : critters) {
        if (critter != nullptr && critter->isAlive() && critter->distanceTo(r, c) <= reach) {
            inRange.push_back(critter);
        }
    }
    return inRange;
}

Critter* Tower::selectTarget(const std::vector<Critter*>& inRange) const {
    return targetingStrategy->choose(*this, inRange);
}

Critter* Tower::peekTarget(const std::vector<Critter*>& critters) const {
    return selectTarget(detectTargets(critters));
}

bool Tower::hasEffect(const std::string& /*tag*/) const { return false; }

std::string Tower::getEffectTags() const { return ""; }

void Tower::addInvestment(int gold) {
    if (gold > 0) {
        totalSpent += gold;
        notify();
    }
}

void Tower::update(float dt, std::vector<Critter*>& critters) {
    justFired = false; // only true on the frame the towers actually shoot
    if (cooldown > 0.f) {
        cooldown -= dt;
    }

    // Detect and select every frame (not only when ready to fire) so the
    // tower keeps turning to follow its target while it reloads.
    // Virtual getters / fireAt() let an outer decorator change range and shots.
    const std::vector<Critter*> inRange = detectTargets(critters);

    Critter* target = selectTarget(inRange);
    if (target == nullptr) {
        return;
    }

    // Face the target. Screen y grows downward (+row), so atan2(row, col)
    // gives SFML's clockwise angle with 0 degrees pointing right.
    const float dRow = target->getRow() - static_cast<float>(getRow());
    const float dCol = target->getCol() - static_cast<float>(getCol());
    facingDegrees = std::atan2(dRow, dCol) * 180.f / 3.14159265f;

    if (cooldown > 0.f) {
        return; // still reloading
    }

    // Remember where the target is for the projectile, then shoot.
    lastTargetRow = target->getRow();
    lastTargetCol = target->getCol();
    fireAt(*target, critters);
    justFired = true;
    const float rate = getFireRate();
    cooldown = (rate > 0.f) ? (1.f / rate) : 1.f;
}
std::ostream& operator<<(std::ostream& out, const Tower& tower) {
    // Save the stream's number format, print decimals with one digit, then restore it.
    const std::ios::fmtflags flags = out.flags();
    const std::streamsize precision = out.precision();
    const std::string effects = tower.getEffectTags();
    out << tower.getTypeName() << " tower LV" << tower.getLevel()
        << " at (" << tower.getRow() << ", " << tower.getCol() << ")"
        << std::fixed << std::setprecision(1)
        << ": range " << tower.getRange() << ", power " << tower.getPower()
        << ", fire " << tower.getFireRate() << "/s"
        << ", target " << tower.getStrategy()
        << ", effects " << (effects.empty() ? "none" : effects);
    out.flags(flags);
    out.precision(precision);
    return out;
}
