#include "MainWindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    selectedTargetIndex(1),
    pendingAiIndex(1),
    waitingForAi(false),
    aiTimer(new QTimer(this)),
    pages(new QStackedWidget(this)),
    arenaCanvas(nullptr),
    roundLabel(nullptr),
    bannerLabel(nullptr),
    targetHintLabel(nullptr),
    basicAttackBtn(nullptr),
    specialAttackBtn(nullptr),
    chargeBtn(nullptr),
    newGameBtn(nullptr),
    logList(nullptr) {
    setWindowTitle("Tactical Arena 2D");
    resize(1020, 690);
    setStyleSheet(
        "QMainWindow { background-color: #020617; }"
        "QLabel { color: #f8fafc; }"
        "QPushButton { background-color: #111c33; color: #f8fafc; border: 2px solid #334155; "
        "border-radius: 10px; padding: 10px 14px; font-weight: bold; font-size: 13px; }"
        "QPushButton:hover { background-color: #1e293b; border-color: #38bdf8; }"
        "QPushButton:disabled { background-color: #0b1120; color: #475569; border-color: #1e293b; }"
        "QListWidget { background-color: #090f1e; color: #cbd5e1; border: 1px solid #1e293b; "
        "border-radius: 8px; padding: 4px; font-size: 11px; }"
        );

    aiTimer->setSingleShot(true);

    // Vereiste XX: useful usage of signals/slots
    // "Signals en slots verbinden klik-events op 2D sprites in ArenaCanvas, actieknoppen in de HUD en de QTimer voor sequentiele AI-beurten rechtstreeks met de spelflow in MainWindow."
    connect(aiTimer, &QTimer::timeout, this, &MainWindow::runNextAiStep);

    pages->addWidget(createClassSelectPage());
    pages->addWidget(createBattlePage());
    setCentralWidget(pages);
}

QWidget* MainWindow::createClassSelectPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(48, 48, 48, 48);
    layout->setSpacing(22);

    auto* title = new QLabel("TACTICAL ARENA 2D", page);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 36px; font-weight: bold; color: #38bdf8; letter-spacing: 3px;");

    auto* subtitle = new QLabel("Kies je agent (20% basis-miss-kans voor iedereen behalve Sniper)", page);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("font-size: 15px; color: #94a3b8;");

    auto* row = new QHBoxLayout();
    row->setSpacing(18);

    auto* duelistBtn = new QPushButton(
        "DUELIST (Jett)\n\nHP: 160  |  ATK: 18\nPassive: 15% kans/ronde op Invisible\n(kan die ronde niet geraakt worden)\nSpecial: Phantom Strike (2 EN -> 34 DMG)", page);
    duelistBtn->setMinimumHeight(215);
    duelistBtn->setStyleSheet(
        "QPushButton { background-color: #0b1d2e; border: 2px solid #0284c7; font-size: 13px; }"
        "QPushButton:hover { background-color: #0f2c44; border-color: #38bdf8; }"
        );

    auto* sentinelBtn = new QPushButton(
        "SENTINEL (Sage)\n\nHP: 200  |  ATK: 14  |  4 Armor\nPassive: 20% Aegis Shield (-50% DMG)\n+ 1x Healing Cycle (10 HP x 3 rondes)\nSpecial: Nano Barrier (2 EN -> aanval + 25 HP)", page);
    sentinelBtn->setMinimumHeight(215);
    sentinelBtn->setStyleSheet(
        "QPushButton { background-color: #09221b; border: 2px solid #059669; font-size: 13px; }"
        "QPushButton:hover { background-color: #0d3328; border-color: #34d399; }"
        );

    auto* sniperBtn = new QPushButton(
        "SNIPER (Chamber)\n\nHP: 145  |  ATK: 20\nPassive: Mist nooit (100% ACC)\n+ 40% kans om niet geraakt te worden\nSpecial: Headshot (3 EN -> 46 DMG)", page);
    sniperBtn->setMinimumHeight(215);
    sniperBtn->setStyleSheet(
        "QPushButton { background-color: #210e2b; border: 2px solid #9333ea; font-size: 13px; }"
        "QPushButton:hover { background-color: #311440; border-color: #f43f5e; }"
        );

    connect(duelistBtn, &QPushButton::clicked, this, [this]() { startMatch(PlayerClass::Duelist); });
    connect(sentinelBtn, &QPushButton::clicked, this, [this]() { startMatch(PlayerClass::Sentinel); });
    connect(sniperBtn, &QPushButton::clicked, this, [this]() { startMatch(PlayerClass::Sniper); });

    row->addWidget(duelistBtn);
    row->addWidget(sentinelBtn);
    row->addWidget(sniperBtn);

    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addLayout(row);
    layout->addStretch();

    return page;
}

QWidget* MainWindow::createBattlePage() {
    auto* page = new QWidget(this);
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    roundLabel = new QLabel("RONDE 1", page);
    roundLabel->setStyleSheet(
        "font-size: 16px; font-weight: bold; color: #38bdf8; "
        "background: #0f172a; border: 1px solid #1e293b; border-radius: 8px; padding: 6px 14px;"
        );

    bannerLabel = new QLabel("Klik op een vijand of Energy Crate in de arena!", page);
    bannerLabel->setAlignment(Qt::AlignCenter);
    bannerLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #f8fafc;");

    newGameBtn = new QPushButton("Agent kiezen", page);
    connect(newGameBtn, &QPushButton::clicked, this, &MainWindow::returnToClassSelect);

    topBar->addWidget(roundLabel);
    topBar->addWidget(bannerLabel, 1);
    topBar->addWidget(newGameBtn);
    root->addLayout(topBar);

    arenaCanvas = new ArenaCanvas(&engine, page);
    connect(arenaCanvas, &ArenaCanvas::targetSelected, this, &MainWindow::onTargetSelected);
    root->addWidget(arenaCanvas, 4);

    auto* bottomHud = new QHBoxLayout();
    bottomHud->setSpacing(12);

    auto* hotbarCol = new QVBoxLayout();
    hotbarCol->setSpacing(8);

    targetHintLabel = new QLabel("Doelwit: -", page);
    targetHintLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #f87171;");

    auto* skillRow = new QHBoxLayout();
    skillRow->setSpacing(10);

    basicAttackBtn = new QPushButton("[1] Basis-aanval", page);
    basicAttackBtn->setMinimumHeight(62);

    specialAttackBtn = new QPushButton("[2] Special", page);
    specialAttackBtn->setMinimumHeight(62);

    chargeBtn = new QPushButton("[3] Opladen\n+2 Energie", page);
    chargeBtn->setMinimumHeight(62);

    connect(basicAttackBtn, &QPushButton::clicked, this, &MainWindow::onBasicAttackClicked);
    connect(specialAttackBtn, &QPushButton::clicked, this, &MainWindow::onSpecialAttackClicked);
    connect(chargeBtn, &QPushButton::clicked, this, &MainWindow::onChargeClicked);

    skillRow->addWidget(basicAttackBtn);
    skillRow->addWidget(specialAttackBtn);
    skillRow->addWidget(chargeBtn);

    hotbarCol->addWidget(targetHintLabel);
    hotbarCol->addLayout(skillRow);

    logList = new QListWidget(page);
    logList->setFixedHeight(96);

    bottomHud->addLayout(hotbarCol, 3);
    bottomHud->addWidget(logList, 2);
    root->addLayout(bottomHud, 1);

    return page;
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (pages->currentIndex() == 1 && !waitingForAi && !engine.isGameOver()) {
        if (event->key() == Qt::Key_1) {
            onBasicAttackClicked();
            return;
        }
        if (event->key() == Qt::Key_2 && specialAttackBtn->isEnabled()) {
            onSpecialAttackClicked();
            return;
        }
        if (event->key() == Qt::Key_3) {
            onChargeClicked();
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::startMatch(PlayerClass chosenClass) {
    aiTimer->stop();
    waitingForAi = false;
    selectedTargetIndex = 1;

    std::vector<CombatEvent> startEvents = engine.startNewGame(chosenClass);
    arenaCanvas->resetEffects();
    arenaCanvas->setSelectedTarget(selectedTargetIndex);
    arenaCanvas->triggerCombatEvents(startEvents);

    bannerLabel->setText("Jouw beurt! Klik op een sprite en kies [1], [2] of [3].");
    bannerLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #f8fafc;");
    pages->setCurrentIndex(1);
    refreshHud();
}

void MainWindow::onTargetSelected(int entityIndex) {
    if (waitingForAi || engine.isGameOver()) {
        return;
    }
    selectedTargetIndex = entityIndex;
    arenaCanvas->setSelectedTarget(entityIndex);
    refreshHud();
}

void MainWindow::onBasicAttackClicked() {
    if (waitingForAi) {
        return;
    }
    std::vector<CombatEvent> events;
    std::string error;
    if (!engine.executePlayerAction(ActionType::BasicAttack, selectedTargetIndex, events, error)) {
        bannerLabel->setText(QString::fromStdString(error));
        return;
    }
    arenaCanvas->triggerCombatEvents(events);
    if (engine.isGameOver()) {
        refreshHud();
        return;
    }
    startAiSequence();
}

void MainWindow::onSpecialAttackClicked() {
    if (waitingForAi) {
        return;
    }
    std::vector<CombatEvent> events;
    std::string error;
    if (!engine.executePlayerAction(ActionType::Special, selectedTargetIndex, events, error)) {
        bannerLabel->setText(QString::fromStdString(error));
        return;
    }
    arenaCanvas->triggerCombatEvents(events);
    if (engine.isGameOver()) {
        refreshHud();
        return;
    }
    startAiSequence();
}

void MainWindow::onChargeClicked() {
    if (waitingForAi) {
        return;
    }
    std::vector<CombatEvent> events;
    std::string error;
    if (!engine.executePlayerAction(ActionType::Charge, selectedTargetIndex, events, error)) {
        bannerLabel->setText(QString::fromStdString(error));
        return;
    }
    arenaCanvas->triggerCombatEvents(events);
    startAiSequence();
}

void MainWindow::startAiSequence() {
    waitingForAi = true;
    pendingAiIndex = 1;
    bannerLabel->setText("Tegenstanders zijn aan zet...");
    refreshHud();
    aiTimer->start(650);
}

void MainWindow::runNextAiStep() {
    if (engine.isGameOver()) {
        waitingForAi = false;
        refreshHud();
        return;
    }

    while (pendingAiIndex <= 2) {
        std::vector<CombatEvent> events;
        bool acted = engine.executeAiTurnAt(pendingAiIndex, events);
        ++pendingAiIndex;

        if (acted) {
            arenaCanvas->triggerCombatEvents(events);
            refreshHud();
            if (!engine.isGameOver() && pendingAiIndex <= 2) {
                aiTimer->start(650);
                return;
            }
            break;
        }
    }

    std::vector<CombatEvent> roundEvents = engine.finishRound();
    arenaCanvas->triggerCombatEvents(roundEvents);

    waitingForAi = false;
    if (!engine.isGameOver()) {
        bannerLabel->setText("Jouw beurt! Klik op een doelwit en kies [1], [2] of [3].");
    }
    refreshHud();
}

void MainWindow::returnToClassSelect() {
    aiTimer->stop();
    waitingForAi = false;
    arenaCanvas->resetEffects();
    pages->setCurrentIndex(0);
}

void MainWindow::ensureValidTarget() {
    const auto& fighters = engine.getFighters();
    if (fighters.size() < 3) {
        return;
    }

    bool valid = (selectedTargetIndex == 1 && fighters[1]->isAlive()) ||
                 (selectedTargetIndex == 2 && fighters[2]->isAlive()) ||
                 (selectedTargetIndex == 3 && engine.getEnergyCrate().isAlive());

    if (!valid) {
        if (fighters[1]->isAlive()) {
            selectedTargetIndex = 1;
        } else if (fighters[2]->isAlive()) {
            selectedTargetIndex = 2;
        } else if (engine.getEnergyCrate().isAlive()) {
            selectedTargetIndex = 3;
        }
        arenaCanvas->setSelectedTarget(selectedTargetIndex);
    }
}

void MainWindow::refreshHud() {
    const auto& fighters = engine.getFighters();
    if (fighters.size() < 3) {
        return;
    }

    ensureValidTarget();
    roundLabel->setText(QString("RONDE %1").arg(engine.getRoundNumber()));

    const Fighter* player = engine.getPlayer();
    if (player != nullptr) {
        basicAttackBtn->setText(QString("[1] Basis-aanval\n%1 DMG  |  +1 EN").arg(player->getAttackPower()));
        specialAttackBtn->setText(QString("[2] %1\nKost %2 EN")
                                      .arg(QString::fromStdString(player->getSpecialName()))
                                      .arg(player->getSpecialCost()));

        bool canAct = !waitingForAi && !engine.isGameOver();
        basicAttackBtn->setEnabled(canAct);
        chargeBtn->setEnabled(canAct);
        specialAttackBtn->setEnabled(canAct && player->getEnergy() >= player->getSpecialCost());
    }

    if (selectedTargetIndex == 1) {
        targetHintLabel->setText("Doelwit (klik sprite): " + QString::fromStdString(fighters[1]->getName()));
    } else if (selectedTargetIndex == 2) {
        targetHintLabel->setText("Doelwit (klik sprite): " + QString::fromStdString(fighters[2]->getName()));
    } else if (selectedTargetIndex == 3) {
        targetHintLabel->setText("Doelwit (klik sprite): Energy Crate");
    }

    if (engine.isGameOver()) {
        if (engine.didPlayerWin()) {
            bannerLabel->setText("VICTORY! Je hebt de Tactical Arena gewonnen!");
            bannerLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #22c55e;");
        } else {
            bannerLabel->setText("DEFEAT: Je bent uitgeschakeld.");
            bannerLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #ef4444;");
        }
    }

    logList->clear();
    const auto& entries = engine.getBattleLog().getEntries();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        logList->addItem(QString("%1. %2").arg(i + 1).arg(QString::fromStdString(entries[i])));
    }
    logList->scrollToBottom();
    arenaCanvas->update();
}