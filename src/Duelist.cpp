#include "Duelist.h"
#include <sstream>

Duelist::Duelist(const std::string& name, bool playerControlled)
    : Fighter(name, 160, 18, 4, playerControlled),
    invisibleActive(false) {}

bool Duelist::isInvisible() const {
    return isAlive() && invisibleActive;
}

std::string Duelist::onRoundStart() {
    if (!isAlive()) {
        invisibleActive = false;
        return "";
    }

    // Passive: 15% kans bij start van de ronde om onzichtbaar te worden voor 1 ronde
    invisibleActive = ArenaEntity::rollChance(15);
    if (invisibleActive) {
        return getName() + " wordt ONZICHTBAAR deze ronde (kan niet geraakt worden)!";
    }
    return "";
}

int Duelist::takeDamage(int amount) {
    setLastHitDodged(false);
    if (amount <= 0 || !isAlive() || invisibleActive) {
        return 0;
    }
    return ArenaEntity::takeDamage(amount);
}

std::string Duelist::getRole() const {
    return "Duelist";
}

std::string Duelist::getPassiveName() const {
    return "15% kans/ronde: Invisible";
}

std::string Duelist::getSpecialName() const {
    return "Phantom Strike";
}

int Duelist::getSpecialCost() const {
    return 2;
}

std::string Duelist::performSpecial(ArenaEntity& target) {
    if (!consumeEnergy(getSpecialCost())) {
        setLastAttackMissed(false);
        return getName() + " heeft te weinig energie voor " + getSpecialName() + ".";
    }

    if (!rollAttackHit()) {
        return getName() + " mist " + getSpecialName() + " op " + target.getName() + " (MISS)!";
    }

    int dealt = target.takeDamage(34);
    if (target.isInvisible()) {
        return target.getName() + " is onzichtbaar en ontwijkt " + getSpecialName() + " (INVISIBLE)!";
    }
    if (target.wasLastHitDodged()) {
        return target.getName() + " ontwijkt " + getSpecialName() + " van " + getName() + " (EVADE)!";
    }

    std::ostringstream oss;
    oss << getName() << " gebruikt " << getSpecialName() << " op "
        << target.getName() << " voor " << dealt << " burst-schade";
    if (target.hasDamageMitigation()) {
        oss << " (-50% shield)";
    }
    oss << "!";
    return oss.str();
}