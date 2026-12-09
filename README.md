# TacticalArena 2D (C++17 / Qt 6 OOP Project)

**TacticalArena** is een turn-based 1v1v1 2D arena-game geschreven in **C++17** met **Qt 6 Widgets** en een eigen 60-FPS `QPainter`-renderer (`ArenaCanvas`). Je kiest een agent (**Duelist**, **Sentinel** of **Sniper**), klikt rechtstreeks op sprites in de arena om je doelwit te kiezen en gebruikt klassenspecifieke aanvallen, specials, passives en een breekbare **Energy Crate** om als laatste over te blijven.

---

## Vereiste 1: 1. UML diagram of the entire planned project

```mermaid
classDiagram
    class ArenaEntity {
        -string name
        -int maxHp
        -int hp
        -bool lastHitDodged
        #setLastHitDodged(dodged) void
        +ArenaEntity(name, maxHp)
        +~ArenaEntity()
        +rollChance(percent)$ bool
        +getName() string
        +getHp() int
        +getMaxHp() int
        +isAlive() bool
        +wasLastHitDodged() bool
        +takeDamage(amount) int*
        +hasDamageMitigation() bool*
        +isInvisible() bool*
        +getRegenRoundsRemaining() int*
        +getStatus() string*
        +heal(amount) int
    }

    class Fighter {
        <<abstract>>
        -int attackPower
        -int maxEnergy
        -int energy
        -bool playerControlled
        -bool lastAttackMissed
        #setLastAttackMissed(missed) void
        #rollAttackHit() bool
        +Fighter(name, maxHp, attackPower, maxEnergy, playerControlled)
        +~Fighter()
        +getAttackPower() int
        +getEnergy() int
        +getMaxEnergy() int
        +isPlayerControlled() bool
        +didLastAttackMiss() bool
        +addEnergy(amount) void
        +consumeEnergy(cost) bool
        +performBasicAttack(target) string
        +getStatus() string
        +canMiss() bool*
        +onRoundStart() string*
        +getRole()* string
        +getPassiveName()* string
        +getSpecialName()* string
        +getSpecialCost()* int
        +performSpecial(target)* string
    }

    class Duelist {
        -bool invisibleActive
        +Duelist(name, playerControlled)
        +isInvisible() bool
        +onRoundStart() string
        +takeDamage(amount) int
        +getRole() string
        +getPassiveName() string
        +getSpecialName() string
        +getSpecialCost() int
        +performSpecial(target) string
    }

    class Sentinel {
        -int armor
        -bool damageMitigationActive
        -bool healCycleTriggered
        -int healRoundsRemaining
        +Sentinel(name, playerControlled)
        +getArmor() int
        +hasDamageMitigation() bool
        +getRegenRoundsRemaining() int
        +onRoundStart() string
        +takeDamage(amount) int
        +getRole() string
        +getPassiveName() string
        +getSpecialName() string
        +getSpecialCost() int
        +performSpecial(target) string
    }

    class Sniper {
        +Sniper(name, playerControlled)
        +canMiss() bool
        +takeDamage(amount) int
        +getRole() string
        +getPassiveName() string
        +getSpecialName() string
        +getSpecialCost() int
        +performSpecial(target) string
    }

    class BattleLog {
        -vector~string~ entries
        +addEntry(entry) void
        +printFullLog() void
        +getEntries() vector~string~
        +size() size_t
        +clear() void
    }

    class GameEngine {
        -unique_ptr~ArenaEntity~ energyCrate
        -BattleLog battleLog
        -vector~unique_ptr~Fighter~~ fighters
        -int roundNumber
        +GameEngine()
        +startNewGame(chosenClass) vector~CombatEvent~
        +executePlayerAction(action, targetIndex, outEvents, errorMessage) bool
        +executeAiTurnAt(aiIndex, outEvents) bool
        +finishRound() vector~CombatEvent~
        +isGameOver() bool
        +didPlayerWin() bool
    }

    class ArenaCanvas {
        -const GameEngine* engine
        -int selectedTargetIndex
        -QTimer* frameTimer
        -vector~Projectile~ projectiles
        -vector~ImpactEffect~ impacts
        -vector~FloatingText~ floatingTexts
        -map~string, QPixmap~ spriteCache
        +ArenaCanvas(engine, parent)
        +setSelectedTarget(index) void
        +triggerCombatEvents(events) void
        +resetEffects() void
        +targetSelected(entityIndex) signal
    }

    class MainWindow {
        -GameEngine engine
        -ArenaCanvas* arenaCanvas
        -QStackedWidget* pages
        -QTimer* aiTimer
        -QListWidget* logList
        +MainWindow(parent)
    }

    ArenaEntity <|-- Fighter
    Fighter <|-- Duelist
    Fighter <|-- Sentinel
    Fighter <|-- Sniper
    GameEngine *-- ArenaEntity : owns energyCrate
    GameEngine *-- BattleLog : owns
    GameEngine *-- Fighter : owns 3
    MainWindow *-- GameEngine : owns
    MainWindow *-- ArenaCanvas : owns
    ArenaCanvas --> GameEngine : reads state
```

---

## Gameplay & Mechanics

Elke aanval heeft standaard **20% kans om te missen** (`MISS!`), behalve voor de Sniper.

| Agent | Rol | HP | ATK | Passive | Special |
| :--- | :--- | :---: | :---: | :--- | :--- |
| **Jett** | Duelist | 160 | 18 | **15% kans/ronde op Invisible** (kan die ronde niet geraakt worden) | **Phantom Strike** (2 EN → 34 burst-schade, 5 kunai's) |
| **Sage** | Sentinel | 200 | 14 | **4 Armor** + **20% kans/ronde op Aegis Shield (-50% DMG)**; eerste proc start eenmalig **Healing Cycle (10 HP × 3 rondes)** | **Nano Barrier** (2 EN → aanval + 25 HP heal) |
| **Chamber** | Sniper | 145 | 20 | **Mist nooit (100% ACC)** + **40% ontwijkkans (`EVADE!`)** | **Headshot** (3 EN → 46 kritieke schade, railgun beam) |

* **Energy Crate (45 HP):** Staat centraal in de arena. Wie de crate kapotschiet krijgt direct **+30 HP** en **+2 energie**.
* **Besturing:** Klik op een vijand of de Energy Crate in het 2D-speelveld om je doelwit te kiezen en gebruik de knoppen onderaan of sneltoetsen **`1`** (Basis-aanval), **`2`** (Special) en **`3`** (Opladen).

---

## Projectstructuur

```text
TacticalArena/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── assets/                  # Optionele custom PNG-sprites (automatisch meegebouwd)
│   ├── duelist.png
│   ├── sentinel.png
│   ├── sniper.png
│   └── crate.png
│   
├── include/
│   ├── ArenaEntity.h
│   ├── Fighter.h
│   ├── Duelist.h
│   ├── Sentinel.h
│   ├── Sniper.h
│   ├── BattleLog.h
│   ├── GameEngine.h
│   ├── ArenaCanvas.h
│   └── MainWindow.h
└── src/
    ├── ArenaEntity.cpp
    ├── Fighter.cpp
    ├── Duelist.cpp
    ├── Sentinel.cpp
    ├── Sniper.cpp
    ├── BattleLog.cpp
    ├── GameEngine.cpp
    ├── ArenaCanvas.cpp
    ├── MainWindow.cpp
    └── main.cpp
```

---

## Build & Run instructies (vanaf nul op een propere pc)

### Vereisten
* **Qt 6** (met de component **Qt 6 Widgets**) en **Qt Creator**
* Een **C++17-compatibele compiler** (bijv. MinGW 64-bit op Windows, of `g++`/`clang++` op Linux/macOS)
* **CMake 3.16** of hoger (wordt standaard meegeleverd met Qt Creator)

### Stappen in Qt Creator
1. Clone deze repository:
   ```bash
   git clone https://github.com/JOUW-GEBRUIKERSNAAM/TacticalArena.git
   ```
2. Open **Qt Creator** en kies **File → Open File or Project...**.
3. Selecteer het bestand **`CMakeLists.txt`** in de map `TacticalArena` en klik op **Open**.
4. Kies in het scherm **Configure Project** een geïnstalleerde **Desktop Qt 6 (C++17)** kit (bijv. *Desktop Qt 6.x MinGW 64-bit*) en klik op **Configure Project**.
5. Druk op **Ctrl + R** (of klik linksonder op de groene **Run**-knop) om het project te bouwen en het spel te starten.

> **Opmerking over sprites:** Alle PNG-bestanden in `assets/` worden automatisch door `CMakeLists.txt` via `qt_add_resources` in de executable ingebakken. Als er geen PNG's aanwezig zijn, valt `ArenaCanvas` automatisch terug op ingebouwde 2D-vectorgraphics.

---

## Geïmplementeerde Vereisten

* **Basis (1–10):** UML-diagram, abstractie (`Fighter`), encapsulatie (`ArenaEntity` e.a.), overerving (`Duelist`/`Sentinel`/`Sniper`), polymorfisme (`GameEngine::executeAiTurnAt`), objectcompositie (`GameEngine` & `MainWindow`), concrete basisklasse (`ArenaEntity`), abstracte basisklasse (`Fighter`), virtual functies (`takeDamage`, `onRoundStart`, `getStatus`, ...) en foutloze OOP-opzet.
* **Uitbreiding (Qt 6):** Zelfgemaakte Qt-klasse (`ArenaCanvas` met `Q_OBJECT` en 60-FPS `QPainter`-rendering), `signals`/`slots` tussen canvas, knoppen en `QTimer`, en een volwaardige 2D game-GUI (`MainWindow`).
