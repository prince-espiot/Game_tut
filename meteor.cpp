#include "meteor.h"
#include "player.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QRandomGenerator>
#include <QList>
#include <QtMath>

Meteor::Meteor(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    const bool tiny = QRandomGenerator::global()->bounded(100) < 45;
    if (tiny)
        setPixmap(scaledPixmap(QStringLiteral(":/studio/meteor_tiny.png"), 22, 22));
    else
        setPixmap(scaledPixmap(QStringLiteral(":/studio/meteor.png"), 42, 42));

    const int maxX = qMax(1, qRound(GameConst::SceneWidth) - qRound(boundingRect().width()));
    setPos(QRandomGenerator::global()->bounded(maxX), -boundingRect().height());
    setZValue(1);
    setTransformOriginPoint(boundingRect().center());
    speedY = tiny ? 3.2 : 2.1;
    spin = tiny ? 4.0 : 1.8;
    if (QRandomGenerator::global()->bounded(2) == 0)
        spin = -spin;

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Meteor::move);
    timer->start(GameConst::TickMs);
}

void Meteor::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene())
        return;

    // Meteors are obstacles to shoot, not hazards to touch: only enemy fire
    // damages the player. Contact does nothing, and the rock is not consumed -
    // otherwise flying through them would clear them for free. Shooting a meteor
    // still scores (see PlayerBullet::move).
    const qreal scale = game ? game->timeScale() : 1.0;
    setRotation(rotation() + spin * scale);
    setPos(x(), y() + speedY * scale);
    if (y() > GameConst::SceneHeight + 30)
        retireItem(this);
}

SupplyCrate::SupplyCrate(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/power_score.png"), 38, 38));
    const qreal mid = GameConst::SceneWidth * 0.5;
    const qreal spread = GameConst::SceneWidth * 0.18;
    setPos(mid - spread + QRandomGenerator::global()->bounded(qMax(1, qRound(spread * 2))),
           -boundingRect().height());
    setZValue(3);
    setTransformOriginPoint(boundingRect().center());
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &SupplyCrate::move);
    timer->start(GameConst::TickMs);
}

void SupplyCrate::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene())
        return;

    const QList<QGraphicsItem *> hits = collidingItems();
    for (QGraphicsItem *item : hits) {
        if (!item || !item->scene())
            continue;
        if (dynamic_cast<Player *>(item) || dynamic_cast<PlayerClone *>(item)) {
            if (game)
                game->openCrate(this);
            return;
        }
    }

    const qreal scale = game ? game->timeScale() : 1.0;
    setRotation(rotation() + spin * scale);
    setOpacity(0.75 + 0.25 * qSin(rotation() * 0.08));
    setPos(x(), y() + speedY * scale);
    if (y() > GameConst::SceneHeight + 30)
        retireItem(this);
}
