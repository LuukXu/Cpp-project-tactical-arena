#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "ArenaEntity.h"
#include "BattleLog.h"
#include "Fighter.h"
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

enum class PlayerClass {
    Duelist,
    Sentinel,
    Sniper
};

enum class ActionType {
    BasicAttack,
    Special,
    Charge
};

struct CombatEvent {
    int attackerIndex = 0;
    int targetIndex = 0;
    int damage = 0;
    int healAmount = 0;
    bool isSpecial = false;
    bool isCharge = false;
    bool missed = false;
    bool dodged = false;
    bool blockedByInvisible = false;
    bool mitigated = false;
    bool shieldActivated = false;
    bool invisibilityActivated = false;
    std::string message;
};

// Vereiste 6: 6. useful and correct object composition (explain why)
// "GameEngine bezit een eigen Energy Crate (ArenaEntity), een BattleLog en alle Fighter-objecten via std::unique_ptr ('has-a'-relatie met exclusief eigenaarschap). Wanneer een GameEngine-object wordt vernietigd, worden de log, de crate en alle vechters automatisch mee opgeruimd zonder geheugenlekken."
class GameEngine {
private:
    std::unique_ptr<ArenaEntity> energyCrate;
    BattleLog battleLog;
    std::vector<std::unique_ptr<Fighter>> fighters;
    int roundNumber;

    Fighter* getMutablePlayer();
    int findIndexOf(const Fighter* target) const;
    std::vector<Fighter*> getAliveOpponents(const Fighter& current) const;
    std::size_t countAliveFighters() const;
    int estimateSpecialDamage(const Fighter& fighter) const;
    Fighter* chooseBestAiTarget(const Fighter& ai, const std::vector<Fighter*>& opponents) const;
    std::vector<CombatEvent> triggerRoundStartPassives();
    void attackEnergyCrate(int attackerIndex, Fighter& attacker, bool useSpecial,
                           std::vector<CombatEvent>& outEvents);

public:
    GameEngine();

    std::vector<CombatEvent> startNewGame(PlayerClass chosenClass);
    bool executePlayerAction(ActionType action, int targetIndex,
                             std::vector<CombatEvent>& outEvents,
                             std::string& errorMessage);
    bool executeAiTurnAt(int aiIndex, std::vector<CombatEvent>& outEvents);
    std::vector<CombatEvent> finishRound();

    int getRoundNumber() const;
    bool isPlayerAlive() const;
    bool isGameOver() const;
    bool didPlayerWin() const;

    const Fighter* getPlayer() const;
    const std::vector<std::unique_ptr<Fighter>>& getFighters() const;
    const ArenaEntity& getEnergyCrate() const;
    const BattleLog& getBattleLog() const;
};

#endif // GAME_ENGINE_H