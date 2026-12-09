#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "ArenaCanvas.h"
#include "GameEngine.h"
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>

// Vereiste XX: meaningful usage of a GUI (not just a screen that shows some text and a textfield)
// "MainWindow combineert een klasseselectiescherm (QStackedWidget) met een real-time 2D game-arena (ArenaCanvas), directe doelwitselectie via klikbare sprites, een skill-hotbar met sneltoetsen [1/2/3], getimede AI-animaties en een live combat feed."
class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    GameEngine engine;
    int selectedTargetIndex;
    int pendingAiIndex;
    bool waitingForAi;
    QTimer* aiTimer;

    QStackedWidget* pages;
    ArenaCanvas* arenaCanvas;
    QLabel* roundLabel;
    QLabel* bannerLabel;
    QLabel* targetHintLabel;

    QPushButton* basicAttackBtn;
    QPushButton* specialAttackBtn;
    QPushButton* chargeBtn;
    QPushButton* newGameBtn;
    QListWidget* logList;

    QWidget* createClassSelectPage();
    QWidget* createBattlePage();
    void ensureValidTarget();
    void startAiSequence();
    void refreshHud();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void startMatch(PlayerClass chosenClass);
    void onTargetSelected(int entityIndex);
    void onBasicAttackClicked();
    void onSpecialAttackClicked();
    void onChargeClicked();
    void runNextAiStep();
    void returnToClassSelect();

public:
    explicit MainWindow(QWidget* parent = nullptr);
};

#endif // MAIN_WINDOW_H