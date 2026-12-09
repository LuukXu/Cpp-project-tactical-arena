#include "ArenaEntity.h"
#include <random>
#include <sstream>

ArenaEntity::ArenaEntity(const std::string& name, int maxHp)
    : name(name.empty() ? "Unnamed Entity" : name),
    maxHp(maxHp > 0 ? maxHp : 1),
    hp(this->maxHp),
    lastHitDodged(false) {}

bool ArenaEntity::rollChance(int percent) {
    if (percent <= 0) {
        return false;
    }
    if (percent >= 100) {
        return true;
    }
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, 100);
    return dist(rng) <= percent;
}

void ArenaEntity::setLastHitDodged(bool dodged) {
    lastHitDodged = dodged;
}

const std::string& ArenaEntity::getName() const {
    return name;
}

int ArenaEntity::getHp() const {
    return hp;
}

int ArenaEntity::getMaxHp() const {
    return maxHp;
}

bool ArenaEntity::isAlive() const {
    return hp > 0;
}

bool ArenaEntity::wasLastHitDodged() const {
    return lastHitDodged;
}

bool ArenaEntity::hasDamageMitigation() const {
    return false;
}

bool ArenaEntity::isInvisible() const {
    return false;
}

int ArenaEntity::getRegenRoundsRemaining() const {
    return 0;
}

int ArenaEntity::takeDamage(int amount) {
    lastHitDodged = false;
    if (amount <= 0 || !isAlive()) {
        return 0;
    }
    int actualDamage = (amount > hp) ? hp : amount;
    hp -= actualDamage;
    return actualDamage;
}

int ArenaEntity::heal(int amount) {
    if (amount <= 0 || !isAlive()) {
        return 0;
    }
    int missingHp = maxHp - hp;
    int actualHeal = (amount > missingHp) ? missingHp : amount;
    hp += actualHeal;
    return actualHeal;
}

std::string ArenaEntity::getStatus() const {
    std::ostringstream oss;
    oss << "[Object] " << name << " | HP: " << hp << "/" << maxHp
        << (isAlive() ? "" : " (VERNIETIGD)");
    return oss.str();
}