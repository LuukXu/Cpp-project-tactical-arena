#include "Fighter.h"
#include <sstream>

Fighter::Fighter(const std::string& name, int maxHp, int attackPower,
                 int maxEnergy, bool playerControlled)
    : ArenaEntity(name, maxHp),
    attackPower(attackPower > 0 ? attackPower : 1),
    maxEnergy(maxEnergy > 0 ? maxEnergy : 3),
    energy(1),
    playerControlled(playerControlled),
    lastAttackMissed(false) {}

void Fighter::setLastAttackMissed(bool missed) {
    lastAttackMissed = missed;
}

bool Fighter::rollAttackHit() {
    if (!canMiss()) {
        lastAttackMissed = false;
        return true;
    }
    bool missed = ArenaEntity::rollChance(20);
    lastAttackMissed = missed;
    return !missed;
}

int Fighter::getAttackPower() const {
    return attackPower;
}

int Fighter::getEnergy() const {
    return energy;
}

int Fighter::getMaxEnergy() const {
    return maxEnergy;
}

bool Fighter::isPlayerControlled() const {
    return playerControlled;
}

bool Fighter::didLastAttackMiss() const {
    return lastAttackMissed;
}

bool Fighter::canMiss() const {
    return true;
}

std::string Fighter::onRoundStart() {
    return "";
}

void Fighter::addEnergy(int amount) {
    if (amount <= 0) {
        return;
    }
    energy += amount;
    if (energy > maxEnergy) {
        energy = maxEnergy;
    }
}

bool Fighter::consumeEnergy(int cost) {
    if (cost < 0 || energy < cost) {
        return false;
    }
    energy -= cost;
    return true;
}

std::string Fighter::performBasicAttack(ArenaEntity& target) {
    if (!rollAttackHit()) {
        return getName() + " mist de basis-aanval op " + target.getName() + " (MISS)!";
    }

    int dealt = target.takeDamage(attackPower);
    addEnergy(1);

    if (target.isInvisible()) {
        return target.getName() + " is onzichtbaar en kan niet geraakt worden (INVISIBLE)!";
    }

    if (target.wasLastHitDodged()) {
        return target.getName() + " ontwijkt de aanval van " + getName() + " (EVADE)!";
    }

    std::ostringstream oss;
    oss << getName() << " valt " << target.getName()
        << " aan voor " << dealt << " schade";
    if (target.hasDamageMitigation()) {
        oss << " (-50% shield)";
    }
    oss << " (+1 energie).";
    return oss.str();
}

std::string Fighter::getStatus() const {
    std::ostringstream oss;
    oss << "[" << getRole() << "] " << getName()
        << (playerControlled ? " (JIJ)" : " (AI)")
        << " | HP: " << getHp() << "/" << getMaxHp()
        << " | ATK: " << attackPower
        << " | Energie: " << energy << "/" << maxEnergy
        << (hasDamageMitigation() ? " | AEGIS -50%" : "")
        << (isInvisible() ? " | INVISIBLE" : "")
        << (isAlive() ? "" : " | KO");
    return oss.str();
}