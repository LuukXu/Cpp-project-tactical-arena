#ifndef ARENA_ENTITY_H
#define ARENA_ENTITY_H

#include <string>

// Vereiste 7: 7. useful and correct base class
// "ArenaEntity is een concrete, instantieerbare basisklasse voor elk object in de arena dat levenspunten heeft. Ze bundelt gedeelde eigenschappen (naam, HP, maxHP) en schade/heling-logica, en wordt rechtstreeks geinstantieerd voor de breekbare Energy Crate in de arena."
//
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// "hp en maxHp zijn private zodat buitenstaande code geen ongeldige waarden kan instellen (zoals negatieve HP of HP boven maxHp). Alle wijzigingen verlopen via takeDamage() en heal(), die elke waarde strikt begrenzen tussen 0 en maxHp."
class ArenaEntity {
private:
    std::string name;
    int maxHp;
    int hp;
    bool lastHitDodged;

protected:
    void setLastHitDodged(bool dodged);

public:
    ArenaEntity(const std::string& name, int maxHp);
    virtual ~ArenaEntity() = default;

    static bool rollChance(int percent);

    const std::string& getName() const;
    int getHp() const;
    int getMaxHp() const;
    bool isAlive() const;
    bool wasLastHitDodged() const;

    // Vereiste 9: 9. useful and correct virtual function
    // "takeDamage(), getStatus(), hasDamageMitigation() en isInvisible() zijn virtual zodat afgeleide klassen hun eigen gedrag kunnen invullen via een ArenaEntity-referentie: Sniper ontwijkt 66% van inkomende aanvallen, Duelist blokkeert schade tijdens invisibility en Sentinel vermindert schade met armor en Aegis Shield."
    virtual int takeDamage(int amount);
    virtual bool hasDamageMitigation() const;
    virtual bool isInvisible() const;
    virtual int getRegenRoundsRemaining() const;
    virtual std::string getStatus() const;

    int heal(int amount);
};

#endif // ARENA_ENTITY_H