#ifndef DUELIST_H
#define DUELIST_H

#include "Fighter.h"
#include <string>

class Duelist : public Fighter {
private:
    bool invisibleActive;

public:
    Duelist(const std::string& name, bool playerControlled);

    bool isInvisible() const override;
    std::string onRoundStart() override;
    int takeDamage(int amount) override;

    std::string getRole() const override;
    std::string getPassiveName() const override;
    std::string getSpecialName() const override;
    int getSpecialCost() const override;
    std::string performSpecial(ArenaEntity& target) override;
};

#endif // DUELIST_H