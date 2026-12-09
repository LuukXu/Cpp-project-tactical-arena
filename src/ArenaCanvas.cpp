#include "ArenaCanvas.h"
#include <QCoreApplication>
#include <QDir>
#include <QFont>
#include <QImage>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>
#include <QTransform>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;

QPointF bezierPoint(const QPointF& a, const QPointF& control, const QPointF& b, double t) {
    double u = 1.0 - t;
    return (u * u) * a + (2.0 * u * t) * control + (t * t) * b;
}
}

ArenaCanvas::ArenaCanvas(const GameEngine* engine, QWidget* parent)
    : QWidget(parent),
    engine(engine),
    selectedTargetIndex(1),
    hoveredIndex(-1),
    frameTimer(new QTimer(this)),
    animTime(0.0),
    shakeTime(0.0),
    shakeIntensity(0.0),
    hitFlash{0.0, 0.0, 0.0, 0.0},
    evadeTimer{0.0, 0.0, 0.0, 0.0} {
    setMinimumSize(780, 400);
    setMouseTracking(true);
    loadExternalSprites();

    connect(frameTimer, &QTimer::timeout, this, &ArenaCanvas::onFrameTick);
    frameTimer->start(16);
}

QPixmap ArenaCanvas::trimTransparentBorder(const QPixmap& source) {
    QImage img = source.toImage().convertToFormat(QImage::Format_ARGB32);
    int minX = img.width();
    int minY = img.height();
    int maxX = -1;
    int maxY = -1;

    for (int y = 0; y < img.height(); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            if (qAlpha(line[x]) > 18) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }
        }
    }

    if (maxX < minX || maxY < minY) {
        return source;
    }

    QRect bounds(minX, minY, maxX - minX + 1, maxY - minY + 1);
    return QPixmap::fromImage(img.copy(bounds));
}

void ArenaCanvas::loadExternalSprites() {
    const std::array<std::pair<std::string, QString>, 5> files = {{
        {"Duelist", "duelist.png"},
        {"Sentinel", "sentinel.png"},
        {"Sniper", "sniper.png"},
        {"Crate", "crate.png"},
        {"Background", "arena_bg.png"}
    }};

    QString diskDir = QCoreApplication::applicationDirPath() + "/assets/";
    for (const auto& item : files) {
        QPixmap pix(":/assets/" + item.second);
        if (pix.isNull()) {
            pix.load(diskDir + item.second);
        }
        if (!pix.isNull()) {
            if (item.first != "Background") {
                pix = trimTransparentBorder(pix);
            }
            spriteCache[item.first] = pix;
        }
    }
}

void ArenaCanvas::setSelectedTarget(int index) {
    selectedTargetIndex = index;
    update();
}

void ArenaCanvas::resetEffects() {
    projectiles.clear();
    impacts.clear();
    floatingTexts.clear();
    hitFlash.fill(0.0);
    evadeTimer.fill(0.0);
    shakeTime = 0.0;
    hoveredIndex = -1;
    update();
}

double ArenaCanvas::getFighterHeight() const {
    return std::clamp(static_cast<double>(height()) * 0.28, 132.0, 235.0);
}

double ArenaCanvas::getCrateSize() const {
    return std::clamp(static_cast<double>(height()) * 0.16, 82.0, 140.0);
}

QPointF ArenaCanvas::getEntityPosition(int index) const {
    double w = static_cast<double>(width());
    double h = static_cast<double>(height());
    double fh = getFighterHeight();

    double topEnemyY = std::max(h * 0.30, fh * 0.55 + 78.0);
    double botEnemyY = std::min(h * 0.74, h - fh * 0.48 - 18.0);

    switch (index) {
    case 0: return QPointF(w * 0.21, h * 0.54);
    case 1: return QPointF(w * 0.76, topEnemyY);
    case 2: return QPointF(w * 0.80, botEnemyY);
    case 3: return QPointF(w * 0.49, h * 0.54);
    default: return QPointF(w * 0.50, h * 0.50);
    }
}

QPointF ArenaCanvas::getMuzzlePosition(int index, const std::string& role, bool facingRight) const {
    QPointF center = getEntityPosition(index);
    double fh = getFighterHeight();
    double dir = facingRight ? 1.0 : -1.0;

    if (role == "Sniper") {
        // Recht uit de loop van Chamber's gouden sniper rifle
        return center + QPointF(dir * fh * 0.36, -fh * 0.10);
    }
    if (role == "Sentinel") {
        // Vanuit Sage's rad-orb / wapen
        return center + QPointF(dir * fh * 0.22, -fh * 0.14);
    }
    // Duelist (Jett's kunai-handen)
    return center + QPointF(dir * fh * 0.18, -fh * 0.10);
}

QRectF ArenaCanvas::getEntityHitBox(int index) const {
    QPointF center = getEntityPosition(index);
    if (index == 3) {
        double cs = getCrateSize();
        return QRectF(center.x() - cs * 0.60, center.y() - cs * 0.60, cs * 1.20, cs * 1.20);
    }
    double fh = getFighterHeight();
    double fw = fh * 0.72;
    return QRectF(center.x() - fw * 0.5, center.y() - fh * 0.54, fw, fh * 1.06);
}

void ArenaCanvas::triggerCombatEvents(const std::vector<CombatEvent>& events) {
    if (engine == nullptr) {
        return;
    }

    const double fh = getFighterHeight();
    const double cs = getCrateSize();

    auto textAnchorFor = [&](int idx) -> QPointF {
        QPointF p = getEntityPosition(idx);
        double offset = (idx == 3) ? (cs * 0.55 + 56.0) : (fh * 0.55 + 64.0);
        return p + QPointF(0.0, -offset);
    };

    for (const CombatEvent& ev : events) {
        QPointF fromCenter = getEntityPosition(ev.attackerIndex);
        QPointF toCenter = getEntityPosition(ev.targetIndex);
        QPointF fromText = textAnchorFor(ev.attackerIndex);
        QPointF toText = textAnchorFor(ev.targetIndex);

        // Ronde-start passives (Aegis Shield, Healing Cycle, Invisibility)
        if (ev.shieldActivated || ev.invisibilityActivated ||
            (ev.attackerIndex == ev.targetIndex && ev.healAmount > 0 && !ev.isCharge)) {
            double yShift = 0.0;
            if (ev.shieldActivated) {
                impacts.push_back({fromCenter, QColor(52, 211, 153), 0.55, 0.55, fh * 0.52, true});
                floatingTexts.push_back({
                    fromText + QPointF(0, yShift),
                    "AEGIS -50%!",
                    QColor(52, 211, 153),
                    1.5,
                    1.5
                });
                yShift -= 24.0;
            }
            if (ev.invisibilityActivated) {
                impacts.push_back({fromCenter, QColor(34, 211, 238), 0.55, 0.55, fh * 0.50, true});
                floatingTexts.push_back({
                    fromText + QPointF(0, yShift),
                    "INVISIBLE!",
                    QColor(34, 211, 238),
                    1.6,
                    1.6
                });
                yShift -= 24.0;
            }
            if (ev.healAmount > 0) {
                impacts.push_back({fromCenter, QColor(74, 222, 128), 0.55, 0.55, fh * 0.45, true});
                floatingTexts.push_back({
                    fromText + QPointF(0, yShift),
                    QString("+%1 HP").arg(ev.healAmount),
                    QColor(74, 222, 128),
                    1.4,
                    1.4
                });
            }
            continue;
        }

        if (ev.isCharge) {
            impacts.push_back({fromCenter, QColor(56, 189, 248), 0.50, 0.50, fh * 0.46, true});
            floatingTexts.push_back({
                fromText,
                "+2 ENERGIE",
                QColor(56, 189, 248),
                1.25,
                1.25
            });
            continue;
        }

        std::string role = "Duelist";
        bool facingRight = true;
        const auto& fighters = engine->getFighters();
        if (ev.attackerIndex >= 0 && ev.attackerIndex < static_cast<int>(fighters.size())) {
            const Fighter& attacker = *fighters[static_cast<std::size_t>(ev.attackerIndex)];
            role = attacker.getRole();
            facingRight = attacker.isPlayerControlled();
        }

        if (ev.attackerIndex != ev.targetIndex) {
            QPointF muzzle = getMuzzlePosition(ev.attackerIndex, role, facingRight);
            QPointF targetPoint = toCenter + QPointF(0.0, ev.targetIndex == 3 ? 0.0 : -fh * 0.12);
            if (ev.missed) {
                targetPoint += QPointF(facingRight ? 55.0 : -55.0, -fh * 0.34);
            }
            bool hitTarget = !ev.missed && !ev.dodged && !ev.blockedByInvisible;

            if (role == "Duelist") {
                if (ev.isSpecial) {
                    // Blade Storm: waaier van 5 gloeiende cyan kunai-messen
                    const std::array<double, 5> arcs = {-65.0, -32.0, 0.0, 32.0, 65.0};
                    for (int k = 0; k < 5; ++k) {
                        projectiles.push_back({
                            muzzle,
                            targetPoint + QPointF(0.0, (k - 2) * 8.0),
                            QPointF(0.0, arcs[static_cast<std::size_t>(k)]),
                            k * 0.055,
                            0.0,
                            3.6,
                            QColor(34, 211, 238),
                            QColor(224, 242, 254),
                            AttackStyle::KunaiStorm,
                            hitTarget && (k == 2 || k == 4)
                        });
                    }
                } else {
                    projectiles.push_back({
                        muzzle,
                        targetPoint,
                        QPointF(0.0, -14.0),
                        0.0,
                        0.0,
                        3.8,
                        QColor(56, 189, 248),
                        QColor(224, 242, 254),
                        AttackStyle::Kunai,
                        hitTarget
                    });
                }
            } else if (role == "Sniper") {
                if (ev.isSpecial) {
                    // Tour de Force Headshot: directe goud-paarse railgun laserbeam
                    projectiles.push_back({
                        muzzle,
                        targetPoint,
                        QPointF(0.0, 0.0),
                        0.0,
                        0.0,
                        2.3,
                        QColor(250, 204, 21),
                        QColor(192, 132, 252),
                        AttackStyle::SniperBeam,
                        false
                    });
                    impacts.push_back({muzzle, QColor(250, 204, 21), 0.25, 0.25, 34.0, false});
                    if (hitTarget) {
                        impacts.push_back({targetPoint, QColor(192, 132, 252), 0.45, 0.45, 76.0, false});
                    }
                } else {
                    // Hoge snelheid gouden sniper-kogel
                    projectiles.push_back({
                        muzzle,
                        targetPoint,
                        QPointF(0.0, 0.0),
                        0.0,
                        0.0,
                        5.2,
                        QColor(251, 191, 36),
                        QColor(255, 251, 235),
                        AttackStyle::SniperBullet,
                        hitTarget
                    });
                    impacts.push_back({muzzle, QColor(251, 191, 36), 0.18, 0.18, 22.0, false});
                }
            } else {
                // Sentinel (Sage)
                if (ev.isSpecial) {
                    // Nano Barrier: gloeiende smaragdgroene Radianite-orb + helende aura op Sage
                    projectiles.push_back({
                        muzzle,
                        targetPoint,
                        QPointF(0.0, -45.0),
                        0.0,
                        0.0,
                        2.5,
                        QColor(16, 185, 129),
                        QColor(167, 243, 208),
                        AttackStyle::RadianiteOrb,
                        hitTarget
                    });
                } else {
                    // 3-schots tactische rifle burst
                    for (int b = 0; b < 3; ++b) {
                        projectiles.push_back({
                            muzzle,
                            targetPoint + QPointF(0.0, (b - 1) * 7.0),
                            QPointF(0.0, 0.0),
                            b * 0.08,
                            0.0,
                            4.5,
                            QColor(52, 211, 153),
                            QColor(236, 253, 245),
                            AttackStyle::RifleBurst,
                            hitTarget && (b == 2)
                        });
                    }
                }
            }
        }

        if (ev.missed) {
            floatingTexts.push_back({toText, "MISS!", QColor(148, 163, 184), 1.3, 1.3});
        } else if (ev.blockedByInvisible) {
            floatingTexts.push_back({toText, "INVISIBLE!", QColor(34, 211, 238), 1.4, 1.4});
        } else if (ev.dodged) {
            if (ev.targetIndex >= 0 && ev.targetIndex < 4) {
                evadeTimer[static_cast<std::size_t>(ev.targetIndex)] = 0.32;
            }
            floatingTexts.push_back({toText, "EVADE!", QColor(192, 132, 252), 1.35, 1.35});
        } else if (ev.targetIndex >= 0 && ev.targetIndex < 4 && ev.damage > 0) {
            hitFlash[static_cast<std::size_t>(ev.targetIndex)] = 0.35;
            QString dmgText;
            if (ev.mitigated) {
                dmgText = QString("-%1 (-50%)").arg(ev.damage);
            } else if (ev.isSpecial) {
                dmgText = QString("-%1 CRIT!").arg(ev.damage);
            } else {
                dmgText = QString("-%1").arg(ev.damage);
            }
            QColor dmgColor = ev.mitigated
                                  ? QColor(52, 211, 153)
                                  : (ev.isSpecial ? QColor(244, 63, 94) : QColor(251, 191, 36));
            floatingTexts.push_back({toText, dmgText, dmgColor, 1.35, 1.35});

            if (ev.isSpecial) {
                shakeTime = 0.25;
                shakeIntensity = 7.5;
            } else {
                shakeTime = 0.12;
                shakeIntensity = 3.0;
            }
        }

        if (ev.healAmount > 0) {
            impacts.push_back({fromCenter, QColor(74, 222, 128), 0.55, 0.55, fh * 0.48, true});
            floatingTexts.push_back({
                fromText + QPointF(0.0, -24.0),
                QString("+%1 HP").arg(ev.healAmount),
                QColor(74, 222, 128),
                1.35,
                1.35
            });
        }
    }
}

void ArenaCanvas::onFrameTick() {
    constexpr double dt = 0.016;
    animTime += dt;

    if (shakeTime > 0.0) {
        shakeTime = std::max(0.0, shakeTime - dt);
    }

    for (double& flash : hitFlash) {
        if (flash > 0.0) {
            flash = std::max(0.0, flash - dt);
        }
    }

    for (double& ev : evadeTimer) {
        if (ev > 0.0) {
            ev = std::max(0.0, ev - dt);
        }
    }

    for (Projectile& proj : projectiles) {
        if (proj.delay > 0.0) {
            proj.delay -= dt;
            continue;
        }
        proj.progress += proj.speed * dt;
        if (proj.progress >= 1.0 && proj.triggersImpact) {
            double rad = (proj.style == AttackStyle::KunaiStorm || proj.style == AttackStyle::RadianiteOrb)
            ? 56.0
            : 34.0;
            impacts.push_back({proj.end, proj.primaryColor, 0.34, 0.34, rad, false});
        }
    }
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
                       [](const Projectile& p) { return p.progress >= 1.0; }),
        projectiles.end()
        );

    for (ImpactEffect& imp : impacts) {
        imp.life -= dt;
    }
    impacts.erase(
        std::remove_if(impacts.begin(), impacts.end(),
                       [](const ImpactEffect& imp) { return imp.life <= 0.0; }),
        impacts.end()
        );

    for (FloatingText& ft : floatingTexts) {
        ft.life -= dt;
        ft.pos.ry() -= 28.0 * dt;
    }
    floatingTexts.erase(
        std::remove_if(floatingTexts.begin(), floatingTexts.end(),
                       [](const FloatingText& ft) { return ft.life <= 0.0; }),
        floatingTexts.end()
        );

    update();
}

int ArenaCanvas::hitTestEntity(const QPointF& mousePos) const {
    if (engine == nullptr) {
        return -1;
    }
    const auto& fighters = engine->getFighters();
    if (fighters.size() < 3) {
        return -1;
    }

    for (int idx : {1, 2, 3}) {
        bool alive = (idx == 3)
        ? engine->getEnergyCrate().isAlive()
        : fighters[static_cast<std::size_t>(idx)]->isAlive();
        if (!alive) {
            continue;
        }
        if (getEntityHitBox(idx).contains(mousePos)) {
            return idx;
        }
    }
    return -1;
}

void ArenaCanvas::mouseMoveEvent(QMouseEvent* event) {
    int hit = hitTestEntity(event->position());
    if (hit != hoveredIndex) {
        hoveredIndex = hit;
        setCursor(hoveredIndex != -1 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void ArenaCanvas::mousePressEvent(QMouseEvent* event) {
    int hit = hitTestEntity(event->position());
    if (hit != -1) {
        emit targetSelected(hit);
    }
    QWidget::mousePressEvent(event);
}

void ArenaCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (shakeTime > 0.0) {
        double ox = std::sin(animTime * 95.0) * shakeIntensity * (shakeTime / 0.25);
        double oy = std::cos(animTime * 110.0) * shakeIntensity * (shakeTime / 0.25);
        p.translate(ox, oy);
    }

    drawArenaBackground(p);

    if (engine == nullptr || engine->getFighters().size() < 3) {
        return;
    }

    const auto& fighters = engine->getFighters();
    const ArenaEntity& crate = engine->getEnergyCrate();
    const double fh = getFighterHeight();
    const double cs = getCrateSize();

    // Richtvizier onder het geselecteerde / gehoverde doelwit
    if (selectedTargetIndex >= 1 && selectedTargetIndex <= 3 && !engine->isGameOver()) {
        bool alive = (selectedTargetIndex == 3)
        ? crate.isAlive()
        : fighters[static_cast<std::size_t>(selectedTargetIndex)]->isAlive();
        if (alive) {
            double rx = (selectedTargetIndex == 3) ? cs * 0.62 : fh * 0.34;
            double footY = (selectedTargetIndex == 3) ? cs * 0.44 : fh * 0.44;
            drawTargetReticle(p, getEntityPosition(selectedTargetIndex) + QPointF(0, footY), rx, true);
        }
    }
    if (hoveredIndex >= 1 && hoveredIndex <= 3 && hoveredIndex != selectedTargetIndex) {
        double rx = (hoveredIndex == 3) ? cs * 0.60 : fh * 0.32;
        double footY = (hoveredIndex == 3) ? cs * 0.44 : fh * 0.44;
        drawTargetReticle(p, getEntityPosition(hoveredIndex) + QPointF(0, footY), rx, false);
    }

    drawCrateSprite(p, crate, getEntityPosition(3));

    for (int i = 0; i < 3; ++i) {
        drawFighterSprite(p, *fighters[static_cast<std::size_t>(i)], i, getEntityPosition(i));
    }

    drawProjectiles(p);
    drawImpacts(p);
    drawFloatingTexts(p);
}

void ArenaCanvas::drawArenaBackground(QPainter& p) const {
    QRectF r = rect();

    auto bgIt = spriteCache.find("Background");
    if (bgIt != spriteCache.end()) {
        QPixmap scaled = bgIt->second.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (width() - scaled.width()) / 2;
        int y = (height() - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
        p.fillRect(r, QColor(2, 6, 23, 85));
        return;
    }

    // Strakke, moderne donkerblauwe arena-gradient
    QRadialGradient bg(r.center(), r.width() * 0.62);
    bg.setColorAt(0.0, QColor(20, 36, 74));
    bg.setColorAt(0.55, QColor(10, 18, 40));
    bg.setColorAt(1.0, QColor(3, 7, 20));
    p.fillRect(r, bg);

    // Subtiel tactisch vloerraster
    p.setPen(QPen(QColor(56, 189, 248, 16), 1));
    const int step = 48;
    for (int x = 0; x < width(); x += step) {
        p.drawLine(x, 0, x, height());
    }
    for (int y = 0; y < height(); y += step) {
        p.drawLine(0, y, width(), y);
    }

    // Strakke arenakader + hoekaccenten
    QRectF field = r.adjusted(22, 16, -22, -16);
    p.setPen(QPen(QColor(56, 189, 248, 55), 1.8));
    p.drawRoundedRect(field, 18, 18);

    // Middenlijn & centrale site-ring rond de Energy Crate
    p.setPen(QPen(QColor(148, 163, 184, 28), 1.5, Qt::DashLine));
    p.drawLine(QPointF(r.center().x(), field.top() + 10), QPointF(r.center().x(), field.bottom() - 10));

    double fh = getFighterHeight();
    double cs = getCrateSize();

    // Subtiele vloer-pads & spotlights zodat sprites helder afsteken
    auto drawSpotlightPad = [&](const QPointF& pos, double rx, double ry, const QColor& col) {
        QRadialGradient glow(pos, rx * 1.45);
        QColor inner = col;
        inner.setAlpha(48);
        QColor outer = col;
        outer.setAlpha(0);
        glow.setColorAt(0.0, inner);
        glow.setColorAt(1.0, outer);
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(pos, rx * 1.45, ry * 1.55);

        QColor ring = col;
        ring.setAlpha(75);
        p.setPen(QPen(ring, 1.6));
        p.setBrush(QColor(col.red(), col.green(), col.blue(), 14));
        p.drawEllipse(pos, rx, ry);
    };

    drawSpotlightPad(getEntityPosition(3) + QPointF(0, cs * 0.36), cs * 0.72, cs * 0.32, QColor(34, 211, 238));
    drawSpotlightPad(getEntityPosition(0) + QPointF(0, fh * 0.44), fh * 0.38, fh * 0.16, QColor(34, 197, 94));
    drawSpotlightPad(getEntityPosition(1) + QPointF(0, fh * 0.44), fh * 0.36, fh * 0.15, QColor(239, 68, 68));
    drawSpotlightPad(getEntityPosition(2) + QPointF(0, fh * 0.44), fh * 0.36, fh * 0.15, QColor(239, 68, 68));
}

void ArenaCanvas::drawTargetReticle(QPainter& p, const QPointF& pos, double radiusX, bool selected) const {
    p.save();
    p.translate(pos.x(), pos.y());

    double pulse = 1.0 + 0.06 * std::sin(animTime * 6.0);
    double rx = radiusX * pulse;
    double ry = rx * 0.42;

    QColor col = selected ? QColor(239, 68, 68) : QColor(56, 189, 248, 175);
    p.setPen(QPen(col, selected ? 3.0 : 2.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(0, 0), rx, ry);

    if (selected) {
        double angle = animTime * 1.7;
        for (int i = 0; i < 4; ++i) {
            double a = angle + i * (kPi / 2.0);
            QPointF p1(std::cos(a) * (rx * 0.80), std::sin(a) * (ry * 0.80));
            QPointF p2(std::cos(a) * (rx * 1.18), std::sin(a) * (ry * 1.18));
            p.drawLine(p1, p2);
        }
    }
    p.restore();
}

void ArenaCanvas::drawFighterSprite(QPainter& p, const Fighter& fighter, int index, const QPointF& pos) const {
    bool alive = fighter.isAlive();
    bool facingRight = fighter.isPlayerControlled();
    bool shielded = fighter.hasDamageMitigation();
    bool invisible = fighter.isInvisible();
    int regenRounds = fighter.getRegenRoundsRemaining();

    double fh = getFighterHeight();
    double bob = alive ? std::sin(animTime * 3.4 + index * 1.4) * 4.0 : 0.0;
    double flash = hitFlash[static_cast<std::size_t>(index)];
    double evT = evadeTimer[static_cast<std::size_t>(index)];
    double evadeShiftX = (evT > 0.0) ? std::sin((evT / 0.32) * kPi) * (facingRight ? -26.0 : 26.0) : 0.0;

    QPointF drawPos(pos.x() + evadeShiftX, pos.y());

    p.save();

    // Zachte achtergrond-gloed achter het personage voor betere leesbaarheid op donkere vloer
    if (alive) {
        QColor rimCol(56, 189, 248, 42);
        if (fighter.getRole() == "Sentinel") {
            rimCol = QColor(16, 185, 129, 44);
        } else if (fighter.getRole() == "Sniper") {
            rimCol = QColor(250, 204, 21, 38);
        }
        QRadialGradient backGlow(drawPos + QPointF(0, -fh * 0.05), fh * 0.56);
        backGlow.setColorAt(0.0, rimCol);
        backGlow.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(backGlow);
        p.drawEllipse(drawPos + QPointF(0, -fh * 0.05), fh * 0.56, fh * 0.56);
    }

    // Grondschaduw onder de voeten
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, alive ? (invisible ? 45 : 140) : 60));
    p.drawEllipse(QPointF(drawPos.x(), pos.y() + fh * 0.45), fh * 0.25, fh * 0.08);

    // Visuele Aegis Shield aura (-50% schade) rond Sentinel
    if (alive && shielded) {
        double pulse = 1.0 + 0.04 * std::sin(animTime * 7.0);
        p.setPen(QPen(QColor(52, 211, 153, 225), 3.2));
        p.setBrush(QColor(16, 185, 129, 36));
        p.drawEllipse(QPointF(drawPos.x(), pos.y() - fh * 0.04 + bob), fh * 0.48 * pulse, fh * 0.54 * pulse);
    }

    // Visuele stealth-ring rond een onzichtbare Duelist
    if (alive && invisible) {
        double pulse = 1.0 + 0.04 * std::sin(animTime * 8.0);
        p.setPen(QPen(QColor(34, 211, 238, 190), 2.4, Qt::DashLine));
        p.setBrush(QColor(34, 211, 238, 22));
        p.drawEllipse(QPointF(drawPos.x(), pos.y() - fh * 0.04 + bob), fh * 0.44 * pulse, fh * 0.52 * pulse);
    }

    p.translate(drawPos.x(), pos.y() + bob);
    if (!alive) {
        p.setOpacity(0.32);
    } else if (invisible) {
        p.setOpacity(0.30 + 0.10 * std::sin(animTime * 9.0));
    } else if (evT > 0.0) {
        p.setOpacity(0.65);
    }

    auto it = spriteCache.find(fighter.getRole());
    if (it != spriteCache.end()) {
        int targetH = static_cast<int>(fh);
        QPixmap pix = it->second.scaledToHeight(targetH, Qt::SmoothTransformation);
        if (!facingRight) {
            pix = pix.transformed(QTransform().scale(-1, 1));
        }
        p.drawPixmap(-pix.width() / 2, static_cast<int>(-fh * 0.52), pix);

        if (flash > 0.0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(239, 68, 68, static_cast<int>(135 * (flash / 0.35))));
            p.drawEllipse(QPointF(0, -fh * 0.05), fh * 0.32, fh * 0.42);
        }
    } else {
        // Fallback als een PNG ontbreekt
        double scale = fh / 110.0;
        p.scale(facingRight ? scale : -scale, scale);

        std::string role = fighter.getRole();
        QColor primary(56, 189, 248);
        QColor accent(34, 211, 238);
        QColor armorDark(30, 41, 59);
        if (role == "Sentinel") {
            primary = QColor(16, 185, 129);
            accent = QColor(251, 191, 36);
            armorDark = QColor(6, 78, 59);
        } else if (role == "Sniper") {
            primary = QColor(168, 85, 247);
            accent = QColor(244, 63, 94);
            armorDark = QColor(59, 7, 100);
        }
        if (flash > 0.0) {
            primary = QColor(255, 255, 255);
            accent = QColor(239, 68, 68);
        }
        p.setPen(QPen(QColor(2, 6, 23), 2));
        p.setBrush(armorDark);
        p.drawRoundedRect(QRectF(-16, -16, 32, 34), 8, 8);
        p.setBrush(primary);
        p.drawRoundedRect(QRectF(-11, -12, 22, 16), 4, 4);
        p.setBrush(armorDark);
        p.drawEllipse(QPointF(0, -28), 13, 13);
        p.setBrush(accent);
        p.drawRoundedRect(QRectF(2, -32, 10, 6), 3, 3);
    }

    if (!alive) {
        p.setOpacity(1.0);
        p.setPen(QPen(QColor(239, 68, 68), 5));
        p.drawLine(QPointF(-28, -32), QPointF(28, 24));
        p.drawLine(QPointF(28, -32), QPointF(-28, 24));
    }

    p.restore();

    QString statusTags;
    if (shielded) {
        statusTags += " [AEGIS]";
    }
    if (regenRounds > 0) {
        statusTags += QString(" [REGEN %1r]").arg(regenRounds);
    }
    if (invisible) {
        statusTags += " [INVISIBLE]";
    }

    QString label = QString("%1 (%2)%3").arg(
        QString::fromStdString(fighter.getName()),
        QString::fromStdString(fighter.getRole()),
        statusTags
        );
    // HUD netjes boven het hoofd zonder overlap
    drawOverheadHud(p, pos + QPointF(0, -fh * 0.54 - 22.0), label,
                    fighter.getHp(), fighter.getMaxHp(),
                    fighter.getEnergy(), fighter.getMaxEnergy(),
                    fighter.isPlayerControlled(), alive);
}

void ArenaCanvas::drawCrateSprite(QPainter& p, const ArenaEntity& crate, const QPointF& pos) const {
    bool alive = crate.isAlive();
    double cs = getCrateSize();
    double flash = hitFlash[3];
    double pulse = alive ? 0.5 + 0.5 * std::sin(animTime * 4.0) : 0.0;

    p.save();
    // Subtiele groene glow achter de crate
    if (alive) {
        QRadialGradient glow(pos, cs * 0.85);
        glow.setColorAt(0.0, QColor(52, 211, 153, static_cast<int>(45 + 25 * pulse)));
        glow.setColorAt(1.0, QColor(0, 0, 0, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(pos, cs * 0.85, cs * 0.85);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, alive ? 130 : 40));
    p.drawEllipse(QPointF(pos.x(), pos.y() + cs * 0.42), cs * 0.42, cs * 0.14);

    p.translate(pos.x(), pos.y());
    if (!alive) {
        p.setOpacity(0.26);
    }

    auto it = spriteCache.find("Crate");
    if (it != spriteCache.end()) {
        int targetSize = static_cast<int>(cs);
        QPixmap pix = it->second.scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(-pix.width() / 2, -pix.height() / 2, pix);

        if (flash > 0.0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, static_cast<int>(135 * (flash / 0.35))));
            p.drawEllipse(QPointF(0, 0), cs * 0.42, cs * 0.42);
        }
    } else {
        double half = cs * 0.40;
        QColor borderCol = (flash > 0.0) ? QColor(255, 255, 255) : QColor(56, 189, 248);
        p.setPen(QPen(borderCol, 2.5));
        p.setBrush(QColor(30, 41, 59));
        p.drawRoundedRect(QRectF(-half, -half, half * 2.0, half * 2.0), 8, 8);
    }

    p.restore();

    drawOverheadHud(p, pos + QPointF(0, -cs * 0.54 - 22.0),
                    alive ? "ENERGY CRATE (+30 HP / +2 EN)" : "CRATE VERNIETIGD",
                    crate.getHp(), crate.getMaxHp(), 0, 0, false, alive);
}

void ArenaCanvas::drawOverheadHud(QPainter& p, const QPointF& topAnchor, const QString& label,
                                  int hp, int maxHp, int energy, int maxEnergy,
                                  bool isPlayer, bool alive) const {
    p.save();
    QFont nameFont("Segoe UI", 10, QFont::Bold);
    p.setFont(nameFont);

    // Tekstschaduw + naamlabel
    QRectF nameRect(topAnchor.x() - 165, topAnchor.y() - 28, 330, 20);
    p.setPen(QColor(2, 6, 23));
    p.drawText(nameRect.translated(1, 1), Qt::AlignCenter, label);
    p.setPen(isPlayer ? QColor(74, 222, 128) : QColor(248, 250, 252));
    p.drawText(nameRect, Qt::AlignCenter, label);

    // HP-balk (groter en beter leesbaar)
    const double barW = 136.0;
    const double barH = 14.0;
    QRectF hpBg(topAnchor.x() - barW / 2.0, topAnchor.y() - 4, barW, barH);

    p.setPen(QPen(QColor(71, 85, 105), 1.4));
    p.setBrush(QColor(15, 23, 42, 230));
    p.drawRoundedRect(hpBg, 5, 5);

    double hpRatio = (maxHp > 0) ? static_cast<double>(hp) / static_cast<double>(maxHp) : 0.0;
    if (hpRatio > 0.0) {
        QColor hpCol(34, 197, 94);
        if (hpRatio <= 0.25) {
            hpCol = QColor(239, 68, 68);
        } else if (hpRatio <= 0.55) {
            hpCol = QColor(245, 158, 11);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(hpCol);
        p.drawRoundedRect(QRectF(hpBg.left() + 1.5, hpBg.top() + 1.5, (barW - 3.0) * hpRatio, barH - 3.0), 3.5, 3.5);
    }

    QFont hpFont("Segoe UI", 8, QFont::Bold);
    p.setFont(hpFont);
    p.setPen(QColor(2, 6, 23));
    p.drawText(hpBg.translated(1, 1), Qt::AlignCenter, QString("%1 / %2").arg(hp).arg(maxHp));
    p.setPen(QColor(255, 255, 255));
    p.drawText(hpBg, Qt::AlignCenter, QString("%1 / %2").arg(hp).arg(maxHp));

    // Energie-segmenten onder HP-balk
    if (maxEnergy > 0 && alive) {
        double gap = 4.0;
        double segW = (barW - gap * (maxEnergy - 1)) / static_cast<double>(maxEnergy);
        for (int i = 0; i < maxEnergy; ++i) {
            QRectF seg(topAnchor.x() - barW / 2.0 + i * (segW + gap), topAnchor.y() + 13, segW, 6);
            p.setPen(QPen(QColor(30, 41, 59), 1.0));
            p.setBrush(i < energy ? QColor(56, 189, 248) : QColor(15, 23, 42));
            p.drawRoundedRect(seg, 2.5, 2.5);
        }
    }
    p.restore();
}

void ArenaCanvas::drawProjectiles(QPainter& p) const {
    for (const Projectile& proj : projectiles) {
        if (proj.delay > 0.0) {
            continue;
        }

        p.save();

        if (proj.style == AttackStyle::SniperBeam) {
            // Directe Chamber Tour de Force laserbeam die strak uitdooft
            double fade = std::clamp(1.0 - proj.progress, 0.0, 1.0);
            p.setOpacity(fade);

            QColor outer = proj.secondaryColor;
            outer.setAlpha(155);
            p.setPen(QPen(outer, 20.0 * fade + 4.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(proj.start, proj.end);

            p.setPen(QPen(proj.primaryColor, 9.0 * fade + 2.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(proj.start, proj.end);

            p.setPen(QPen(QColor(255, 255, 255), 3.5 * fade + 1.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(proj.start, proj.end);

            p.restore();
            continue;
        }

        QPointF mid = (proj.start + proj.end) * 0.5 + proj.controlOffset;
        QPointF head = bezierPoint(proj.start, mid, proj.end, proj.progress);
        double tailT = std::max(0.0, proj.progress - 0.22);
        QPointF tail = bezierPoint(proj.start, mid, proj.end, tailT);
        QPointF dir = head - tail;
        double angleDeg = std::atan2(dir.y(), dir.x()) * (180.0 / kPi);

        if (proj.style == AttackStyle::Kunai || proj.style == AttackStyle::KunaiStorm) {
            // Lichtspoor achter de kunai
            QLinearGradient trailGrad(tail, head);
            QColor cStart = proj.primaryColor;
            cStart.setAlpha(0);
            QColor cEnd = proj.primaryColor;
            cEnd.setAlpha(190);
            trailGrad.setColorAt(0.0, cStart);
            trailGrad.setColorAt(1.0, cEnd);
            p.setPen(QPen(QBrush(trailGrad), proj.style == AttackStyle::KunaiStorm ? 6.0 : 5.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, head);

            // Echte vliegende cyan Kunai-vorm
            p.translate(head);
            p.rotate(angleDeg);

            QPolygonF blade;
            blade << QPointF(22, 0) << QPointF(-4, -7) << QPointF(-10, 0) << QPointF(-4, 7);
            p.setPen(QPen(proj.primaryColor, 1.8));
            p.setBrush(proj.secondaryColor);
            p.drawPolygon(blade);

            // Handvat + ring van de kunai
            p.setPen(QPen(QColor(15, 23, 42), 2.5));
            p.drawLine(QPointF(-10, 0), QPointF(-19, 0));
            p.setPen(QPen(proj.primaryColor, 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(-22, 0), 3.2, 3.2);
        } else if (proj.style == AttackStyle::RadianiteOrb) {
            // Gloeiende smaragdgroene Radianite-energiebol van Sage
            QLinearGradient trailGrad(tail, head);
            QColor cStart = proj.primaryColor;
            cStart.setAlpha(0);
            QColor cEnd = proj.primaryColor;
            cEnd.setAlpha(185);
            trailGrad.setColorAt(0.0, cStart);
            trailGrad.setColorAt(1.0, cEnd);
            p.setPen(QPen(QBrush(trailGrad), 14.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, head);

            QRadialGradient orbGlow(head, 24.0);
            orbGlow.setColorAt(0.0, proj.secondaryColor);
            orbGlow.setColorAt(0.45, proj.primaryColor);
            orbGlow.setColorAt(1.0, QColor(16, 185, 129, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(orbGlow);
            p.drawEllipse(head, 24.0, 24.0);

            p.setBrush(QColor(255, 255, 255));
            p.drawEllipse(head, 6.5, 6.5);
        } else {
            // SniperBullet of RifleBurst: snelle scherpe wapen-tracer
            double widthOuter = (proj.style == AttackStyle::SniperBullet) ? 10.0 : 6.5;
            double widthCore = (proj.style == AttackStyle::SniperBullet) ? 3.8 : 2.4;

            QColor glow = proj.primaryColor;
            glow.setAlpha(155);
            p.setPen(QPen(glow, widthOuter, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, head);

            p.setPen(QPen(proj.secondaryColor, widthCore, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(tail, head);
        }

        p.restore();
    }
}

void ArenaCanvas::drawImpacts(QPainter& p) const {
    for (const ImpactEffect& imp : impacts) {
        double ratio = 1.0 - std::clamp(imp.life / imp.maxLife, 0.0, 1.0);
        double alpha = std::clamp(imp.life / imp.maxLife, 0.0, 1.0);
        double rad = imp.maxRadius * (0.25 + 0.75 * ratio);

        p.save();
        p.setOpacity(alpha);

        if (imp.isHealAura) {
            // Zachte uitdijende energie-/heal-ring
            p.setPen(QPen(imp.color, 3.0));
            p.setBrush(QColor(imp.color.red(), imp.color.green(), imp.color.blue(), 35));
            p.drawEllipse(imp.pos, rad, rad * 0.65);
        } else {
            // Schokgolf + vonken bij treffer
            p.setPen(QPen(imp.color, 3.2 * alpha + 1.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(imp.pos, rad, rad);

            p.setPen(QPen(QColor(255, 255, 255), 2.2));
            for (int i = 0; i < 6; ++i) {
                double a = (i * kPi / 3.0) + ratio * 0.4;
                QPointF p1 = imp.pos + QPointF(std::cos(a) * rad * 0.55, std::sin(a) * rad * 0.55);
                QPointF p2 = imp.pos + QPointF(std::cos(a) * rad * 1.15, std::sin(a) * rad * 1.15);
                p.drawLine(p1, p2);
            }
        }

        p.restore();
    }
}

void ArenaCanvas::drawFloatingTexts(QPainter& p) const {
    for (const FloatingText& ft : floatingTexts) {
        p.save();
        double alpha = std::clamp(ft.life / ft.maxLife, 0.0, 1.0);
        p.setOpacity(alpha);
        QFont font("Segoe UI", 14, QFont::Bold);
        p.setFont(font);

        QRectF rect(ft.pos.x() - 100, ft.pos.y() - 14, 200, 28);
        p.setPen(QColor(2, 6, 23));
        p.drawText(rect.translated(1.5, 1.5), Qt::AlignCenter, ft.text);

        p.setPen(ft.color);
        p.drawText(rect, Qt::AlignCenter, ft.text);
        p.restore();
    }
}