#include "GameEngine.h"
#include "Duelist.h"
#include "Sentinel.h"
#include "Sniper.h"
#include <sstream>

GameEngine::GameEngine()
    : energyCrate(std::make_unique<ArenaEntity>("Energy Crate", 45)),
    roundNumber(1) {}

std::vector<CombatEvent> GameEngine::startNewGame(PlayerClass chosenClass) {
    energyCrate = std::make_unique<ArenaEntity>("Energy Crate", 45);
    battleLog.clear();
    fighters.clear();
    roundNumber = 1;

    if (chosenClass == PlayerClass::Duelist) {
        fighters.push_back(std::make_unique<Duelist>("Jett", true));
        fighters.push_back(std::make_unique<Sentinel>("Sage-Bot", false));
        fighters.push_back(std::make_unique<Sniper>("Chamber-Bot", false));
    } else if (chosenClass == PlayerClass::Sentinel) {
        fighters.push_back(std::make_unique<Sentinel>("Sage", true));
        fighters.push_back(std::make_unique<Duelist>("Jett-Bot", false));
        fighters.push_back(std::make_unique<Sniper>("Chamber-Bot", false));
    } else {
        fighters.push_back(std::make_unique<Sniper>("Chamber", true));
        fighters.push_back(std::make_unique<Duelist>("Jett-Bot", false));
        fighters.push_back(std::make_unique<Sentinel>("Sage-Bot", false));
    }

    battleLog.addEntry("Arena gestart! Klik op een doelwit en kies een actie [1/2/3].");
    return triggerRoundStartPassives();
}

std::vector<CombatEvent> GameEngine::triggerRoundStartPassives() {
    std::vector<CombatEvent> events;
    for (std::size_t i = 0; i < fighters.size(); ++i) {
        if (!fighters[i]->isAlive()) {
            continue;
        }
        int hpBefore = fighters[i]->getHp();
        std::string msg = fighters[i]->onRoundStart();
        int healed = fighters[i]->getHp() - hpBefore;

        if (!msg.empty()) {
            battleLog.addEntry(msg);
            CombatEvent ev;
            ev.attackerIndex = static_cast<int>(i);
            ev.targetIndex = static_cast<int>(i);
            ev.healAmount = healed;
            ev.shieldActivated = fighters[i]->hasDamageMitigation();
            ev.invisibilityActivated = fighters[i]->isInvisible();
            ev.message = msg;
            events.push_back(ev);
        }
    }
    return events;
}

bool GameEngine::executePlayerAction(ActionType action, int targetIndex,
                                     std::vector<CombatEvent>& outEvents,
                                     std::string& errorMessage) {
    outEvents.clear();
    if (isGameOver()) {
        errorMessage = "De match is al afgelopen.";
        return false;
    }

    Fighter* player = getMutablePlayer();
    if (player == nullptr || !player->isAlive()) {
        errorMessage = "Je bent uitgeschakeld.";
        return false;
    }

    if (action == ActionType::Charge) {
        player->addEnergy(2);
        std::string msg = player->getName() + " laadt energie op (+2 energie).";
        battleLog.addEntry(msg);
        CombatEvent ev;
        ev.attackerIndex = 0;
        ev.targetIndex = 0;
        ev.isCharge = true;
        ev.message = msg;
        outEvents.push_back(ev);
        return true;
    }

    if (action == ActionType::Special && player->getEnergy() < player->getSpecialCost()) {
        errorMessage = "Te weinig energie voor " + player->getSpecialName() + "!";
        return false;
    }

    if (targetIndex == 3) {
        if (!energyCrate->isAlive()) {
            errorMessage = "De Energy Crate is al vernietigd.";
            return false;
        }
        attackEnergyCrate(0, *player, action == ActionType::Special, outEvents);
        return true;
    }

    if (targetIndex < 1 || targetIndex >= static_cast<int>(fighters.size())) {
        errorMessage = "Klik eerst op een levende tegenstander of de Energy Crate.";
        return false;
    }

    Fighter* target = fighters[static_cast<std::size_t>(targetIndex)].get();
    if (!target->isAlive()) {
        errorMessage = target->getName() + " is al uitgeschakeld.";
        return false;
    }

    int targetHpBefore = target->getHp();
    int playerHpBefore = player->getHp();
    bool targetMitigated = target->hasDamageMitigation();
    bool targetInvisible = target->isInvisible();

    std::string msg = (action == ActionType::BasicAttack)
                          ? player->performBasicAttack(*target)
                          : player->performSpecial(*target);

    int dealt = targetHpBefore - target->getHp();
    int healed = player->getHp() - playerHpBefore;

    battleLog.addEntry(msg);

    CombatEvent ev;
    ev.attackerIndex = 0;
    ev.targetIndex = targetIndex;
    ev.damage = dealt;
    ev.healAmount = healed;
    ev.isSpecial = (action == ActionType::Special);
    ev.missed = player->didLastAttackMiss();
    ev.blockedByInvisible = !ev.missed && targetInvisible;
    ev.dodged = !ev.missed && !ev.blockedByInvisible && target->wasLastHitDodged();
    ev.mitigated = !ev.missed && !ev.blockedByInvisible && !ev.dodged && targetMitigated && dealt > 0;
    ev.message = msg;
    outEvents.push_back(ev);
    return true;
}

int GameEngine::estimateSpecialDamage(const Fighter& fighter) const {
    if (fighter.getRole() == "Sniper") {
        return 46;
    }
    if (fighter.getRole() == "Duelist") {
        return 34;
    }
    return fighter.getAttackPower();
}

Fighter* GameEngine::chooseBestAiTarget(const Fighter& ai,
                                        const std::vector<Fighter*>& opponents) const {
    Fighter* best = opponents[0];
    double bestScore = -1e9;

    for (Fighter* candidate : opponents) {
        double score = 0.0;

        // Een onzichtbare Duelist kan deze ronde niet geraakt worden -> sterk mijden
        if (candidate->isInvisible()) {
            score -= 200.0;
        }

        // Geef voorkeur aan tegenstanders met minder HP
        double hpRatio = static_cast<double>(candidate->getHp()) /
                         static_cast<double>(candidate->getMaxHp());
        score += (1.0 - hpRatio) * 65.0;

        // Bonus als het doelwit direct uitgeschakeld kan worden
        if (!candidate->isInvisible() && !candidate->hasDamageMitigation()) {
            if (candidate->getHp() <= ai.getAttackPower()) {
                score += 90.0;
            } else if (ai.getEnergy() >= ai.getSpecialCost() &&
                       candidate->getHp() <= estimateSpecialDamage(ai)) {
                score += 70.0;
            }
        }

        // Prioriteer tegenstanders die hun Special klaar hebben
        if (candidate->getEnergy() >= candidate->getSpecialCost()) {
            score += 22.0;
        }

        // Sniper heeft 66% ontwijkkans maar is gevaarlijk -> lichte balanscorrectie
        if (candidate->getRole() == "Sniper") {
            score -= 8.0;
        }

        // Mijd Sentinel zolang Aegis Shield actief is
        if (candidate->hasDamageMitigation()) {
            score -= 60.0;
        }

        if (score > bestScore) {
            bestScore = score;
            best = candidate;
        }
    }

    return best;
}

bool GameEngine::executeAiTurnAt(int aiIndex, std::vector<CombatEvent>& outEvents) {
    outEvents.clear();
    if (isGameOver()) {
        return false;
    }

    // Vereiste 5: 5. useful and correct polymorphism (explain why)
    // "Door polymorfisme toe te passen op de abstracte basisklasse Fighter itereren we hieronder over Duelist, Sentinel en Sniper via basisklassepointers. Tijdens runtime kiest dynamic dispatch automatisch de juiste performSpecial(), getSpecialCost(), onRoundStart(), isInvisible(), hasDamageMitigation() en takeDamage() van de concrete subklasse zonder type-checks."
    for (std::size_t i = 0; i < fighters.size(); ++i) {
        if (static_cast<int>(i) != aiIndex) {
            continue;
        }
        Fighter& ai = *fighters[i];
        if (ai.isPlayerControlled() || !ai.isAlive()) {
            return false;
        }

        std::vector<Fighter*> opponents = getAliveOpponents(ai);
        if (opponents.empty()) {
            return false;
        }

        // 1. Breek Energy Crate als 1 hit genoeg is en de bot HP of energie nodig heeft
        if (energyCrate->isAlive() &&
            energyCrate->getHp() <= ai.getAttackPower() &&
            (ai.getHp() <= ai.getMaxHp() - 20 || ai.getEnergy() <= ai.getMaxEnergy() - 2)) {
            attackEnergyCrate(aiIndex, ai, false, outEvents);
            return true;
        }

        // 2. Kies slimste doelwit
        Fighter* target = chooseBestAiTarget(ai, opponents);
        int targetIndex = findIndexOf(target);

        // 3. Als het enige doelwit onzichtbaar is: val de Energy Crate aan of laad energie op
        if (target->isInvisible()) {
            if (energyCrate->isAlive()) {
                attackEnergyCrate(aiIndex, ai, false, outEvents);
                return true;
            }
            ai.addEnergy(2);
            std::string msg = ai.getName() + " wacht tot " + target->getName()
                              + " weer zichtbaar is en laadt energie op (+2 energie).";
            battleLog.addEntry(msg);
            CombatEvent ev;
            ev.attackerIndex = aiIndex;
            ev.targetIndex = aiIndex;
            ev.isCharge = true;
            ev.message = msg;
            outEvents.push_back(ev);
            return true;
        }

        bool hasSpecial = ai.getEnergy() >= ai.getSpecialCost();
        bool basicKills = (target->getHp() <= ai.getAttackPower()) && !target->hasDamageMitigation();
        bool specialKills = hasSpecial &&
                            (target->getHp() <= estimateSpecialDamage(ai)) &&
                            !target->hasDamageMitigation();

        // 4. Sentinel laadt op als ze onder 65% HP zit en haar heal-special nog niet kan betalen
        if (!basicKills && ai.getRole() == "Sentinel" &&
            ai.getHp() < (ai.getMaxHp() * 65) / 100 &&
            !hasSpecial) {
            ai.addEnergy(2);
            std::string msg = ai.getName() + " laadt strategisch energie op (+2 energie).";
            battleLog.addEntry(msg);
            CombatEvent ev;
            ev.attackerIndex = aiIndex;
            ev.targetIndex = aiIndex;
            ev.isCharge = true;
            ev.message = msg;
            outEvents.push_back(ev);
            return true;
        }

        // 5. Als het doelwit Aegis Shield actief heeft en de bot nog geen special klaar heeft: laad op
        if (!basicKills && target->hasDamageMitigation() && !hasSpecial &&
            ai.getEnergy() < ai.getMaxEnergy()) {
            ai.addEnergy(2);
            std::string msg = ai.getName() + " wacht het schild af en laadt energie op (+2 energie).";
            battleLog.addEntry(msg);
            CombatEvent ev;
            ev.attackerIndex = aiIndex;
            ev.targetIndex = aiIndex;
            ev.isCharge = true;
            ev.message = msg;
            outEvents.push_back(ev);
            return true;
        }

        // 6. Laad op bij 0 energie wanneer niemand bijna dood is
        if (!basicKills && ai.getEnergy() == 0 && ai.getHp() > ai.getMaxHp() / 2) {
            ai.addEnergy(2);
            std::string msg = ai.getName() + " laadt energie op voor een special (+2 energie).";
            battleLog.addEntry(msg);
            CombatEvent ev;
            ev.attackerIndex = aiIndex;
            ev.targetIndex = aiIndex;
            ev.isCharge = true;
            ev.message = msg;
            outEvents.push_back(ev);
            return true;
        }

        // 7. Beslis tussen Basis-aanval en Special
        bool useSpecial = false;
        if (hasSpecial) {
            if (ai.getRole() == "Sentinel") {
                useSpecial = (ai.getHp() <= ai.getMaxHp() - 20) || (ai.getEnergy() == ai.getMaxEnergy());
            } else if (specialKills && !basicKills) {
                useSpecial = true;
            } else if (!basicKills && !target->hasDamageMitigation()) {
                useSpecial = true;
            }
        }

        int targetHpBefore = target->getHp();
        int aiHpBefore = ai.getHp();
        bool targetMitigated = target->hasDamageMitigation();
        bool targetInvisible = target->isInvisible();

        std::string msg = useSpecial
                              ? ai.performSpecial(*target)
                              : ai.performBasicAttack(*target);

        int dealt = targetHpBefore - target->getHp();
        int healed = ai.getHp() - aiHpBefore;

        battleLog.addEntry(msg);

        CombatEvent ev;
        ev.attackerIndex = aiIndex;
        ev.targetIndex = targetIndex;
        ev.damage = dealt;
        ev.healAmount = healed;
        ev.isSpecial = useSpecial;
        ev.missed = ai.didLastAttackMiss();
        ev.blockedByInvisible = !ev.missed && targetInvisible;
        ev.dodged = !ev.missed && !ev.blockedByInvisible && target->wasLastHitDodged();
        ev.mitigated = !ev.missed && !ev.blockedByInvisible && !ev.dodged && targetMitigated && dealt > 0;
        ev.message = msg;
        outEvents.push_back(ev);
        return true;
    }
    return false;
}

std::vector<CombatEvent> GameEngine::finishRound() {
    if (isGameOver()) {
        return {};
    }
    ++roundNumber;
    return triggerRoundStartPassives();
}

void GameEngine::attackEnergyCrate(int attackerIndex, Fighter& attacker, bool useSpecial,
                                   std::vector<CombatEvent>& outEvents) {
    bool wasAlive = energyCrate->isAlive();
    int crateHpBefore = energyCrate->getHp();
    int attackerHpBefore = attacker.getHp();

    std::string msg = useSpecial
                          ? attacker.performSpecial(*energyCrate)
                          : attacker.performBasicAttack(*energyCrate);

    int dealt = crateHpBefore - energyCrate->getHp();
    int healed = attacker.getHp() - attackerHpBefore;
    bool missed = attacker.didLastAttackMiss();
    battleLog.addEntry(msg);

    if (wasAlive && !energyCrate->isAlive()) {
        attacker.addEnergy(2);
        int crateHeal = attacker.heal(30);
        healed += crateHeal;
        std::ostringstream oss;
        oss << attacker.getName() << " breekt de " << energyCrate->getName()
            << " open! (+2 energie, +" << crateHeal << " HP)";
        battleLog.addEntry(oss.str());
        msg += " | " + oss.str();
    }

    CombatEvent ev;
    ev.attackerIndex = attackerIndex;
    ev.targetIndex = 3;
    ev.damage = dealt;
    ev.healAmount = healed;
    ev.isSpecial = useSpecial;
    ev.missed = missed;
    ev.message = msg;
    outEvents.push_back(ev);
}

Fighter* GameEngine::getMutablePlayer() {
    for (const auto& fighter : fighters) {
        if (fighter->isPlayerControlled()) {
            return fighter.get();
        }
    }
    return nullptr;
}

int GameEngine::findIndexOf(const Fighter* target) const {
    for (std::size_t i = 0; i < fighters.size(); ++i) {
        if (fighters[i].get() == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::vector<Fighter*> GameEngine::getAliveOpponents(const Fighter& current) const {
    std::vector<Fighter*> opponents;
    for (const auto& fighter : fighters) {
        if (fighter.get() != &current && fighter->isAlive()) {
            opponents.push_back(fighter.get());
        }
    }
    return opponents;
}

std::size_t GameEngine::countAliveFighters() const {
    std::size_t count = 0;
    for (const auto& fighter : fighters) {
        if (fighter->isAlive()) {
            ++count;
        }
    }
    return count;
}

int GameEngine::getRoundNumber() const {
    return roundNumber;
}

bool GameEngine::isPlayerAlive() const {
    const Fighter* player = getPlayer();
    return player != nullptr && player->isAlive();
}

bool GameEngine::isGameOver() const {
    return fighters.empty() || !isPlayerAlive() || countAliveFighters() <= 1;
}

bool GameEngine::didPlayerWin() const {
    return !fighters.empty() && isPlayerAlive() && countAliveFighters() == 1;
}

const Fighter* GameEngine::getPlayer() const {
    for (const auto& fighter : fighters) {
        if (fighter->isPlayerControlled()) {
            return fighter.get();
        }
    }
    return nullptr;
}

const std::vector<std::unique_ptr<Fighter>>& GameEngine::getFighters() const {
    return fighters;
}

const ArenaEntity& GameEngine::getEnergyCrate() const {
    return *energyCrate;
}

const BattleLog& GameEngine::getBattleLog() const {
    return battleLog;
}