#include "Sniper.h"
#include <sstream>

Sniper::Sniper(const std::string& name, bool playerControlled)
    : Fighter(name, 145, 20, 5, playerControlled) {}

bool Sniper::canMiss() const {
    // Passive: Sniper kan nooit missen
    return false;
}

int Sniper::takeDamage(int amount) {
    if (amount <= 0 || !isAlive()) {
        setLastHitDodged(false);
        return 0;
    }

    // Passive: 40% kans om niet geraakt te worden
    if (ArenaEntity::rollChance(40)) {
        setLastHitDodged(true);
        return 0;
    }

    return ArenaEntity::takeDamage(amount);
}

std::string Sniper::getRole() const {
    return "Sniper";
}

std::string Sniper::getPassiveName() const {
    return "Mist nooit + 40% ontwijkkans";
}

std::string Sniper::getSpecialName() const {
    return "Headshot";
}

int Sniper::getSpecialCost() const {
    return 3;
}

std::string Sniper::performSpecial(ArenaEntity& target) {
    if (!consumeEnergy(getSpecialCost())) {
        setLastAttackMissed(false);
        return getName() + " heeft te weinig energie voor " + getSpecialName() + ".";
    }

    rollAttackHit(); // Altijd raak bij Sniper

    int dealt = target.takeDamage(46);
    if (target.isInvisible()) {
        return target.getName() + " is onzichtbaar en ontwijkt " + getSpecialName() + " (INVISIBLE)!";
    }
    if (target.wasLastHitDodged()) {
        return target.getName() + " ontwijkt " + getSpecialName() + " van " + getName() + " (EVADE)!";
    }

    std::ostringstream oss;
    oss << getName() << " gebruikt " << getSpecialName() << " op "
        << target.getName() << " voor " << dealt << " kritieke schade";
    if (target.hasDamageMitigation()) {
        oss << " (-50% shield)";
    }
    oss << "!";
    return oss.str();
}