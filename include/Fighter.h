#ifndef FIGHTER_H
#define FIGHTER_H

#include "ArenaEntity.h"
#include <string>

// Vereiste 8: 8. useful and correct abstract base class
// "Fighter is een abstracte basisklasse omdat een generieke vechter zonder specifieke rol of speciale vaardigheid niet mag bestaan in het spel. Door pure virtual functies (= 0) dwingt de compiler af dat elke concrete vechterklasse zijn eigen rol, passive, speciale aanval en energiekost implementeert."
//
// Vereiste 2: 2. useful and correct abstraction (explain why)
// "Fighter biedt een vereenvoudigde publieke interface (performBasicAttack(), performSpecial(), onRoundStart(), getSpecialCost(), getRole()) aan voor GameEngine. De game-engine kan volledige gevechtsrondes uitvoeren zonder te moeten weten hoe individuele klasses intern miss-kansen, dodge, armor of damage mitigation afhandelen."
class Fighter : public ArenaEntity {
private:
    int attackPower;
    int maxEnergy;
    int energy;
    bool playerControlled;
    bool lastAttackMissed;

protected:
    void setLastAttackMissed(bool missed);
    bool rollAttackHit();

public:
    Fighter(const std::string& name, int maxHp, int attackPower,
            int maxEnergy, bool playerControlled);
    ~Fighter() override = default;

    int getAttackPower() const;
    int getEnergy() const;
    int getMaxEnergy() const;
    bool isPlayerControlled() const;
    bool didLastAttackMiss() const;

    void addEnergy(int amount);
    bool consumeEnergy(int cost);

    std::string performBasicAttack(ArenaEntity& target);
    std::string getStatus() const override;

    virtual bool canMiss() const;
    virtual std::string onRoundStart();

    virtual std::string getRole() const = 0;
    virtual std::string getPassiveName() const = 0;
    virtual std::string getSpecialName() const = 0;
    virtual int getSpecialCost() const = 0;
    virtual std::string performSpecial(ArenaEntity& target) = 0;
};

#endif // FIGHTER_H