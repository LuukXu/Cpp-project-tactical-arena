#include "Sentinel.h"
#include <sstream>

Sentinel::Sentinel(const std::string& name, bool playerControlled)
    : Fighter(name, 200, 14, 4, playerControlled),
    armor(4),
    damageMitigationActive(false),
    healCycleTriggered(false),
    healRoundsRemaining(0) {}

int Sentinel::getArmor() const {
    return armor;
}

bool Sentinel::hasDamageMitigation() const {
    return isAlive() && damageMitigationActive;
}

int Sentinel::getRegenRoundsRemaining() const {
    return isAlive() ? healRoundsRemaining : 0;
}

std::string Sentinel::onRoundStart() {
    if (!isAlive()) {
        damageMitigationActive = false;
        healRoundsRemaining = 0;
        return "";
    }

    // Passive: 20% kans per ronde op Aegis Shield (-50% schade voor 1 ronde)
    damageMitigationActive = ArenaEntity::rollChance(20);

    // Alleen de ALLEREERSTE keer dat de passive proct start een Healing Cycle van 3 rondes (10 HP/ronde)
    bool startedHealCycleNow = false;
    if (damageMitigationActive && !healCycleTriggered) {
        healCycleTriggered = true;
        healRoundsRemaining = 3;
        startedHealCycleNow = true;
    }

    int healed = 0;
    bool tickedHeal = false;
    if (healRoundsRemaining > 0) {
        healed = heal(10);
        --healRoundsRemaining;
        tickedHeal = true;
    }

    std::ostringstream oss;
    if (damageMitigationActive) {
        oss << getName() << " activeert Aegis Shield (-50% schade deze ronde)";
        if (startedHealCycleNow) {
            oss << " en start Healing Cycle (+" << healed << " HP, nog "
                << healRoundsRemaining << " rondes)";
        } else if (tickedHeal) {
            oss << " | Healing Cycle: +" << healed << " HP (nog "
                << healRoundsRemaining << " rondes)";
        }
        oss << "!";
    } else if (tickedHeal) {
        oss << getName() << " Healing Cycle: +" << healed << " HP (nog "
            << healRoundsRemaining << " rondes).";
    }

    return oss.str();
}

int Sentinel::takeDamage(int amount) {
    setLastHitDodged(false);
    if (amount <= 0 || !isAlive()) {
        return 0;
    }

    int reduced = amount - armor;
    if (reduced < 1) {
        reduced = 1;
    }

    if (damageMitigationActive) {
        reduced = reduced / 2;
        if (reduced < 1) {
            reduced = 1;
        }
    }

    return ArenaEntity::takeDamage(reduced);
}

std::string Sentinel::getRole() const {
    return "Sentinel";
}

std::string Sentinel::getPassiveName() const {
    return "20% Aegis (-50%) + 1x Regen (3x10 HP)";
}

std::string Sentinel::getSpecialName() const {
    return "Nano Barrier";
}

int Sentinel::getSpecialCost() const {
    return 2;
}

std::string Sentinel::performSpecial(ArenaEntity& target) {
    if (!consumeEnergy(getSpecialCost())) {
        setLastAttackMissed(false);
        return getName() + " heeft te weinig energie voor " + getSpecialName() + ".";
    }

    int healed = heal(25);

    if (!rollAttackHit()) {
        std::ostringstream oss;
        oss << getName() << " gebruikt " << getSpecialName()
            << " (mist " << target.getName() << ", maar herstelt +" << healed << " HP)!";
        return oss.str();
    }

    int dealt = target.takeDamage(getAttackPower());
    if (target.isInvisible()) {
        std::ostringstream oss;
        oss << target.getName() << " is onzichtbaar (INVISIBLE), maar "
            << getName() << " herstelt +" << healed << " HP!";
        return oss.str();
    }
    if (target.wasLastHitDodged()) {
        std::ostringstream oss;
        oss << target.getName() << " ontwijkt " << getSpecialName() << " van "
            << getName() << " (EVADE), maar " << getName() << " herstelt +" << healed << " HP!";
        return oss.str();
    }

    std::ostringstream oss;
    oss << getName() << " gebruikt " << getSpecialName() << " op "
        << target.getName() << " (" << dealt << " schade, +" << healed << " HP)!";
    return oss.str();
}