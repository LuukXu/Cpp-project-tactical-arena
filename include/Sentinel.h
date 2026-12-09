#ifndef SENTINEL_H
#define SENTINEL_H

#include "Fighter.h"
#include <string>

// Vereiste 4: 4. useful and correct inheritance (explain why)
// "Sentinel erft publiek van Fighter (en indirect van ArenaEntity) omdat een Sentinel een specifiek type Fighter is ('is-a'-relatie). Alle basisfunctionaliteit zoals HP, energie en basisaanvallen wordt hergebruikt zonder duplicatie, terwijl Sentinel specifiek een armor-attribuut, Aegis Shield (-50% schade) met eenmalige 3-ronde Healing Cycle en een zelfhelende special toevoegt."
class Sentinel : public Fighter {
private:
    int armor;
    bool damageMitigationActive;
    bool healCycleTriggered;
    int healRoundsRemaining;

public:
    Sentinel(const std::string& name, bool playerControlled);

    int getArmor() const;
    bool hasDamageMitigation() const override;
    int getRegenRoundsRemaining() const override;
    std::string onRoundStart() override;
    int takeDamage(int amount) override;

    std::string getRole() const override;
    std::string getPassiveName() const override;
    std::string getSpecialName() const override;
    int getSpecialCost() const override;
    std::string performSpecial(ArenaEntity& target) override;
};

#endif // SENTINEL_H