#ifndef ARENA_CANVAS_H
#define ARENA_CANVAS_H

#include "GameEngine.h"
#include <QColor>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QTimer>
#include <QWidget>
#include <array>
#include <map>
#include <string>
#include <vector>

// Vereiste XX: useful Qt class (self made)
// "ArenaCanvas erft van QWidget met Q_OBJECT en implementeert een volledige 60-FPS 2D game-renderer met QPainter, automatisch bijgesneden character-sprites, klassenspecifieke wapenaanvallen (kunai, sniper beam, rifle burst, radianite orb), impact-effecten, screen shake en directe muisselectie op het speelveld."
class ArenaCanvas : public QWidget {
    Q_OBJECT

private:
    enum class AttackStyle {
        Kunai,
        KunaiStorm,
        SniperBullet,
        SniperBeam,
        RifleBurst,
        RadianiteOrb
    };

    struct Projectile {
        QPointF start;
        QPointF end;
        QPointF controlOffset;
        double delay;
        double progress;
        double speed;
        QColor primaryColor;
        QColor secondaryColor;
        AttackStyle style;
        bool triggersImpact;
    };

    struct ImpactEffect {
        QPointF pos;
        QColor color;
        double life;
        double maxLife;
        double maxRadius;
        bool isHealAura;
    };

    struct FloatingText {
        QPointF pos;
        QString text;
        QColor color;
        double life;
        double maxLife;
    };

    const GameEngine* engine;
    int selectedTargetIndex;
    int hoveredIndex;

    QTimer* frameTimer;
    double animTime;
    double shakeTime;
    double shakeIntensity;
    std::array<double, 4> hitFlash;
    std::array<double, 4> evadeTimer;

    std::vector<Projectile> projectiles;
    std::vector<ImpactEffect> impacts;
    std::vector<FloatingText> floatingTexts;
    std::map<std::string, QPixmap> spriteCache;

    static QPixmap trimTransparentBorder(const QPixmap& source);
    void loadExternalSprites();

    double getFighterHeight() const;
    double getCrateSize() const;
    QPointF getEntityPosition(int index) const;
    QPointF getMuzzlePosition(int index, const std::string& role, bool facingRight) const;
    QRectF getEntityHitBox(int index) const;
    int hitTestEntity(const QPointF& mousePos) const;

    void drawArenaBackground(QPainter& p) const;
    void drawTargetReticle(QPainter& p, const QPointF& pos, double radiusX, bool selected) const;
    void drawFighterSprite(QPainter& p, const Fighter& fighter, int index, const QPointF& pos) const;
    void drawCrateSprite(QPainter& p, const ArenaEntity& crate, const QPointF& pos) const;
    void drawOverheadHud(QPainter& p, const QPointF& topAnchor, const QString& label,
                         int hp, int maxHp, int energy, int maxEnergy,
                         bool isPlayer, bool alive) const;
    void drawProjectiles(QPainter& p) const;
    void drawImpacts(QPainter& p) const;
    void drawFloatingTexts(QPainter& p) const;

private slots:
    void onFrameTick();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

public:
    explicit ArenaCanvas(const GameEngine* engine, QWidget* parent = nullptr);

    void setSelectedTarget(int index);
    void triggerCombatEvents(const std::vector<CombatEvent>& events);
    void resetEffects();

signals:
    void targetSelected(int entityIndex);
};

#endif // ARENA_CANVAS_H