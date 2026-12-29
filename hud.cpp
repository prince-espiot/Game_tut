#include "hud.h"
#include "constants.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>
#include <QTimer>

Hud::Hud(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    setZValue(100);
    viewW = GameConst::SceneWidth;
    maxMissiles = GameConst::MissileMaxAmmo;
    const QFont hudFont = uiFont(18, QFont::Bold);

    scoreText = new QGraphicsTextItem(this);
    scoreText->setDefaultTextColor(Qt::white);
    scoreText->setFont(hudFont);
    scoreText->setPos(12, 4);
    addReadableShadow(scoreText, 10);

    bestText = new QGraphicsTextItem(this);
    bestText->setDefaultTextColor(QColor(170, 200, 230));
    bestText->setFont(uiFont(11, QFont::DemiBold));
    bestText->setPos(140, 10);
    addReadableShadow(bestText, 6);

    comboText = new QGraphicsTextItem(this);
    comboText->setDefaultTextColor(QColor(255, 214, 80));
    comboText->setFont(uiFont(20, QFont::Bold));
    comboText->setPos(GameConst::SceneWidth / 2 - 40, 8);
    comboText->setVisible(false);
    addReadableShadow(comboText, 10);

    waveText = new QGraphicsTextItem(this);
    waveText->setDefaultTextColor(Qt::white);
    waveText->setFont(hudFont);
    waveText->setPos(GameConst::SceneWidth - 210, 4);
    addReadableShadow(waveText, 10);

    statusText = new QGraphicsTextItem(this);
    statusText->setDefaultTextColor(QColor(230, 245, 255));
    statusText->setFont(uiFont(14, QFont::DemiBold));
    statusText->setPos(12, 88);
    addReadableShadow(statusText, 8);

    missileCountText = new QGraphicsTextItem(this);
    missileCountText->setDefaultTextColor(QColor(255, 180, 90));
    missileCountText->setFont(uiFont(14, QFont::Bold));
    missileCountText->setPos(16, 58);
    addReadableShadow(missileCountText, 8);

    odText = new QGraphicsTextItem(this);
    odText->setDefaultTextColor(QColor(150, 240, 255));
    odText->setFont(uiFont(11, QFont::Bold));
    odText->setVisible(false);
    addReadableShadow(odText, 8);

    rebuildHearts();
    rebuildMissiles();
    reset();

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Hud::tickVisuals);
    timer->start(GameConst::TickMs);
}

QRectF Hud::boundingRect() const
{
    // Starts above y=0 so the scrim can paint over the safe-area band the HUD is pushed out of.
    return QRectF(0, -safeTop, viewW, 118 + safeTop);   // cached; see relayout()
}

QPainterPath Hud::shape() const
{
    return QPainterPath();
}

void Hud::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    const bool prevAA = painter->renderHints().testFlag(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::Antialiasing);

    // A scrim that fades into the playfield, rather than a near-opaque 108px
    // slab across the top. The readout keeps its contrast (text shadows are
    // skipped on phone builds, so some backing has to stay) while giving the
    // scene back the vertical space it was covering.
    const QRectF plate(0, -safeTop, GameConst::SceneWidth, 118 + safeTop);
    QLinearGradient scrim(plate.topLeft(), QPointF(plate.left(), plate.bottom()));
    scrim.setColorAt(0.0, QColor(4, 8, 18, 205));
    scrim.setColorAt(0.55, QColor(4, 8, 18, 88));
    scrim.setColorAt(1.0, QColor(4, 8, 18, 0));
    painter->setPen(Qt::NoPen);
    painter->fillRect(plate, scrim);

    const QRectF bar(GameConst::SceneWidth - 198, 42, 180, 12);
    painter->setBrush(QColor(8, 16, 32, 200));
    painter->setPen(QPen(QColor(80, 170, 255, 140), 1));
    painter->drawRoundedRect(bar, 4, 4);
    if (barFill > 0.01) {
        QRectF fill = bar.adjusted(1, 1, -1, -1);
        fill.setWidth(fill.width() * qBound(0.0, barFill, 1.0));
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(255, 210, 80, 220));
        painter->drawRoundedRect(fill, 3, 3);
    }

    // Overdrive meter. Sits directly under the level bar so the two read as one
    // block of status rather than scattered chrome.
    const QRectF odBar(GameConst::SceneWidth - 198, 60, 180, 9);
    painter->setBrush(QColor(8, 16, 32, 200));
    painter->setPen(QPen(QColor(90, 190, 255, 130), 1));
    painter->drawRoundedRect(odBar, 3, 3);
    if (odFill > 0.01) {
        QRectF fill = odBar.adjusted(1, 1, -1, -1);
        fill.setWidth(fill.width() * qBound(0.0, odFill, 1.0));
        const bool ready = odCharge >= odMax;
        const qreal glow = 0.5 + 0.5 * qSin(odPulse);
        QColor c = odActive ? QColor(255, 255, 255)
                            : (ready ? QColor(140 + int(90 * glow), 240, 255)
                                     : QColor(70, 170, 245));
        painter->setPen(Qt::NoPen);
        painter->setBrush(c);
        painter->drawRoundedRect(fill, 3, 3);
    }

    painter->setRenderHint(QPainter::Antialiasing, prevAA);
}

void Hud::setScore(int score)
{
    targetScore = score;
}

void Hud::setLevel(int level, int points, int needed)
{
    this->level = level;
    levelPoints = points;
    levelNeeded = needed;
    waveText->setPlainText(QStringLiteral("LVL %1  %2/%3").arg(level).arg(points).arg(needed));
    update();
}

void Hud::setHealth(int health)
{
    currentHealth = qBound(0, health, maxHealth);
    for (int i = 0; i < heartTarget.size(); ++i)
        heartTarget[i] = (i < currentHealth) ? 1.0 : 0.0;
}

void Hud::addHealth()
{
    setHealth(currentHealth + 1);
}

void Hud::setMissiles(int count)
{
    currentMissiles = qBound(0, count, maxMissiles);
    for (int i = 0; i < missileTarget.size(); ++i)
        missileTarget[i] = (i < currentMissiles) ? 1.0 : 0.0;
    if (missileCountText) {
        missileCountText->setPlainText(QStringLiteral("x%1").arg(currentMissiles));
        const qreal iconsEnd = 16 + qMin(currentMissiles, missileIcons.size()) * 18;
        missileCountText->setPos(qMax(16.0, iconsEnd + 2.0), 58);
    }
}

void Hud::setStatus(const QString &text)
{
    statusText->setPlainText(text);
}

void Hud::setCombo(int combo)
{
    comboCount = qMax(0, combo);
    if (comboCount >= 2) {
        comboText->setPlainText(QStringLiteral("x%1").arg(comboCount));
        comboText->setVisible(true);
        comboText->setPos(GameConst::SceneWidth / 2 - comboText->boundingRect().width() / 2, 6);
    } else {
        comboText->setPlainText(QString());
        comboText->setVisible(false);
    }
}

void Hud::setOverdrive(int charge, int max, bool active)
{
    odMax = qMax(1, max);
    odCharge = qBound(0, charge, odMax);
    odActive = active;
    if (odText) {
        const bool ready = !active && odCharge >= odMax;
        // Touch fires Overdrive automatically, so there is no control to name;
        // only the keyboard build gets a prompt.
        odText->setPlainText(active ? QStringLiteral("OVERDRIVE")
                                    : ((ready && !usesTouchUi())
                                           ? QStringLiteral("OVERDRIVE  \u2022  SHIFT")
                                           : QString()));
        odText->setDefaultTextColor(active ? QColor(255, 255, 255) : QColor(150, 240, 255));
        odText->setVisible(active || ready);
        odText->setPos(GameConst::SceneWidth - 18 - odText->boundingRect().width(), 68);
    }
    update();
}

void Hud::setBest(int score)
{
    bestScore = qMax(0, score);
    bestText->setPlainText(bestScore > 0 ? QStringLiteral("BEST  %1").arg(bestScore) : QString());
}

void Hud::setSafeTop(qreal sceneUnits)
{
    sceneUnits = qMax<qreal>(0, sceneUnits);
    if (qAbs(sceneUnits - safeTop) < 0.5)
        return;
    prepareGeometryChange();
    safeTop = sceneUnits;
    setPos(0, safeTop);
    update();
}

void Hud::relayout()
{
    prepareGeometryChange();
    viewW = GameConst::SceneWidth;
    waveText->setPos(GameConst::SceneWidth - 210, 4);
    comboText->setPos(GameConst::SceneWidth / 2 - comboText->boundingRect().width() / 2, 6);
    if (odText)
        odText->setPos(GameConst::SceneWidth - 18 - odText->boundingRect().width(), 68);
    update();
}

void Hud::reset()
{
    currentHealth = maxHealth;
    currentMissiles = GameConst::MissileStartAmmo;
    targetScore = 0;
    shownScore = 0;
    barFill = 0;
    comboCount = 0;
    odFill = 0;
    odPulse = 0;
    setScore(0);
    setCombo(0);
    setOverdrive(0, GameConst::OverdriveMax, false);
    setLevel(1, 0, GameConst::Level1Score);
    setStatus(QString());
    setMissiles(currentMissiles);
    for (int i = 0; i < heartScale.size(); ++i) {
        heartScale[i] = 1.0;
        heartTarget[i] = 1.0;
        if (i < hearts.size()) {
            hearts[i]->setVisible(true);
            hearts[i]->setScale(1.0);
            hearts[i]->setOpacity(1.0);
        }
    }
    for (int i = 0; i < missileScale.size(); ++i) {
        const bool on = i < currentMissiles;
        missileScale[i] = on ? 1.0 : 0.0;
        missileTarget[i] = on ? 1.0 : 0.0;
        if (i < missileIcons.size()) {
            missileIcons[i]->setVisible(on);
            missileIcons[i]->setScale(on ? 1.0 : 0.05);
            missileIcons[i]->setOpacity(on ? 1.0 : 0.0);
        }
    }
    scoreText->setPlainText(QStringLiteral("SCORE  0"));
}

void Hud::rebuildHearts()
{
    qDeleteAll(hearts);
    hearts.clear();
    heartScale.fill(1.0, maxHealth);
    heartTarget.fill(1.0, maxHealth);
    const QPixmap image = scaledPixmap(QStringLiteral(":/studio/life.png"), 28, 22);
    for (int i = 0; i < maxHealth; ++i) {
        auto *heart = new QGraphicsPixmapItem(image, this);
        heart->setTransformOriginPoint(heart->boundingRect().center());
        heart->setPos(16 + i * 32, 36);
        hearts.push_back(heart);
    }
}

void Hud::rebuildMissiles()
{
    qDeleteAll(missileIcons);
    missileIcons.clear();
    // Icon row mirrors hearts; exact ammo also shown as "xN".
    const int displaySlots = qMin(9, maxMissiles);
    missileScale.fill(1.0, displaySlots);
    missileTarget.fill(1.0, displaySlots);
    const QPixmap image = scaledPixmap(QStringLiteral(":/studio/missile_ui.png"), 14, 26);
    for (int i = 0; i < displaySlots; ++i) {
        auto *icon = new QGraphicsPixmapItem(image, this);
        icon->setTransformOriginPoint(icon->boundingRect().center());
        icon->setPos(16 + i * 18, 56);
        icon->setVisible(false);
        missileIcons.push_back(icon);
    }
    if (missileCountText)
        missileCountText->setPos(16 + displaySlots * 18 + 4, 58);
}

void Hud::tickVisuals()
{
    if (shownScore != targetScore) {
        const int delta = targetScore - shownScore;
        shownScore += (qAbs(delta) < 4) ? delta : delta / 6;
        scoreText->setPlainText(QStringLiteral("SCORE  %1").arg(shownScore));
        bestText->setPos(16 + scoreText->boundingRect().width(), 10);
    }

    const qreal want = (levelNeeded > 0) ? qBound(0.0, qreal(levelPoints) / qreal(levelNeeded), 1.0) : 1.0;
    barFill += (want - barFill) * 0.12;

    // Overdrive drains visually while it burns, and eases while charging.
    const qreal odWant = odActive ? 0.0 : qBound(0.0, qreal(odCharge) / qreal(qMax(1, odMax)), 1.0);
    odFill += (odWant - odFill) * (odActive ? 0.06 : 0.14);
    if (odActive || odCharge >= odMax)
        odPulse += 0.22;
    update();

    for (int i = 0; i < hearts.size() && i < heartScale.size(); ++i) {
        qreal &s = heartScale[i];
        const qreal t = heartTarget[i];
        if (qAbs(s - t) < 0.04) {
            s = t;
        } else if (s < t) {
            s += 0.12;
        } else {
            s -= 0.10;
        }
        hearts[i]->setScale(qMax(0.05, s));
        hearts[i]->setOpacity(s);
        hearts[i]->setVisible(s > 0.05);
    }

    for (int i = 0; i < missileIcons.size() && i < missileScale.size(); ++i) {
        qreal &s = missileScale[i];
        const qreal t = missileTarget[i];
        if (qAbs(s - t) < 0.04) {
            s = t;
        } else if (s < t) {
            s += 0.14;
        } else {
            s -= 0.12;
        }
        missileIcons[i]->setScale(qMax(0.05, s));
        missileIcons[i]->setOpacity(s);
        missileIcons[i]->setVisible(s > 0.05);
    }
}
