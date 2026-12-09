#ifndef SNIPER_H
#define SNIPER_H

#include "Fighter.h"
#include <string>

class Sniper : public Fighter {
public:
    Sniper(const std::string& name, bool playerControlled);

    bool canMiss() const override;
    int takeDamage(int amount) override;

    std::string getRole() const override;
    std::string getPassiveName() const override;
    std::string getSpecialName() const override;
    int getSpecialCost() const override;
    std::string performSpecial(ArenaEntity& target) override;
};

#endif // SNIPER_H