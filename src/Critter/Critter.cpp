/**
 * @file Critter.cpp
 * @brief Implements Critter. Function docs are in Critter.h.
 */
#include "Critter.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>

int Critter::nextID = 0;

Critter::Critter(CritterKind kind, int maxHitPoints, float baseSpeed, int row, int col,
                 int level)
    : kind(kind),
      maxHitPoints(maxHitPoints),
      hitPoints(maxHitPoints),
      baseSpeed(baseSpeed),
      slowFactor(1.f),
      slowTimeLeft(0.f),
      row(row),
      col(col),
      pathIndex(0),
      level(std::max(1, level)),
      reward(0),
      strength(0),
      id(nextID++) {
    // Reward is proportional to level; armored critters are worth 50% more
    // and a boss 4 times as much.
    reward = 5 * this->level;
    if (kind == CritterKind::Armored) {
        reward += reward / 2;
    } else if (kind == CritterKind::Boss) {
        reward *= 4;
    }

    // Strength grows with level; fast critters are one point stronger, a boss three.
    strength = this->level;
    if (kind == CritterKind::Fast) {
        strength += 1;
    } else if (kind == CritterKind::Boss) {
        strength += 3;
    }
}

CritterKind Critter::getKind() const { return kind; }
int Critter::getHitPoints() const { return hitPoints; }
int Critter::getMaxHitPoints() const { return maxHitPoints; }
bool Critter::isAlive() const { return hitPoints > 0; }

float Critter::getSpeed() const { return baseSpeed * slowFactor; }
float Critter::getBaseSpeed() const { return baseSpeed; }

float Critter::getRow() const { return row; }
float Critter::getCol() const { return col; }

float Critter::getProgress() const { return progress; }
void Critter::addProgress(float cellsMoved) {
    this->progress += cellsMoved;
    notify();
}

void Critter::setProgress(float value) {
    progress = std::max(0.f, value);
}

void Critter::setPosition(float row, float col) {
    this->row = row;
    this->col = col;
    notify();
}

int Critter::getPathIndex() const { return pathIndex; }
void Critter::setPathIndex(int index) {
    pathIndex = index;
    notify();
}

void Critter::takeDamage(int amount) {
    if (amount <= 0) {
        return;
    }
    hitPoints = std::max(0, hitPoints - amount);
    notify();
}

void Critter::applySlow(float factor, float durationSeconds) {
    if (factor <= 0.f || factor >= 1.f || durationSeconds <= 0.f) {
        return;
    }
    // A boss resists slows: it loses only half as much speed (60% speed becomes 80%).
    if (kind == CritterKind::Boss) {
        factor = 1.f - (1.f - factor) * 0.5f;
    }
    // Keep the stronger slow; always refresh duration when reapplied.
    if (factor < slowFactor) {
        slowFactor = factor;
    }
    slowTimeLeft = durationSeconds;
    notify();
}

void Critter::applyBurn(float damagePerSecond, float durationSeconds) {
    if (damagePerSecond <= 0.f || durationSeconds <= 0.f) {
        return;
    }
    // Keep the stronger burn; always refresh duration when reapplied.
    if (damagePerSecond > burnDps) {
        burnDps = damagePerSecond;
    }
    burnTimeLeft = durationSeconds;
    notify();
}

void Critter::updateEffects(float dt) {
    bool changed = false;

    if (slowTimeLeft > 0.f) {
        slowTimeLeft -= dt;
        if (slowTimeLeft <= 0.f) {
            slowTimeLeft = 0.f;
            slowFactor = 1.f;
        }
        changed = true;
    } else {
        slowFactor = 1.f;
    }

    if (burnTimeLeft > 0.f && burnDps > 0.f) {
        burnTimeLeft -= dt;
        burnCarry += burnDps * dt;
        const int ticks = static_cast<int>(burnCarry);
        if (ticks > 0) {
            burnCarry -= static_cast<float>(ticks);
            takeDamage(ticks);
        }
        if (burnTimeLeft <= 0.f) {
            burnTimeLeft = 0.f;
            burnDps = 0.f;
            burnCarry = 0.f;
        }
        changed = true;
    }

    if (changed) {
        notify();
    }
}

float Critter::distanceTo(int row, int col) const {
    const float dr = static_cast<float>(this->row - row);
    const float dc = static_cast<float>(this->col - col);
    return std::sqrt(dr * dr + dc * dc);
}

int Critter::getLevel() const { return level; }
int Critter::getReward() const { return reward; }
int Critter::getStrength() const { return strength; }
int Critter::getCoinsStolen() const { return 3 * strength; }
int Critter::getId() const { return id; }

std::string toString(CritterKind kind) {
    switch (kind) {
        case CritterKind::Normal:  return "Normal";
        case CritterKind::Armored: return "Armored";
        case CritterKind::Fast:    return "Fast";
        case CritterKind::Boss:    return "Boss";
    }
    return "?";
}

std::ostream& operator<<(std::ostream& out, const Critter& critter) {
    // Save the stream's number format, print speed with one decimal, then restore it.
    const std::ios::fmtflags flags = out.flags();
    const std::streamsize precision = out.precision();
    out << toString(critter.getKind()) << " critter LV" << critter.getLevel()
        << ": HP " << critter.getHitPoints() << "/" << critter.getMaxHitPoints()
        << ", speed " << std::fixed << std::setprecision(1) << critter.getSpeed()
        << ", reward $" << critter.getReward()
        << ", steals $" << critter.getCoinsStolen();
    out.flags(flags);
    out.precision(precision);
    return out;
}
