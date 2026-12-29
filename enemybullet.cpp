#include "enemybullet.h"
#include "player.h"
#include "playerbullet.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>
#include <QPainter>
#include <QtMath>

EnemyBullet::EnemyBullet(qreal vx, qreal vy, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), vx(vx), vy(vy)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/laser_enemy.png"), 10, 32));
    setZValue(4);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &EnemyBullet::move);
    timer->start(GameConst::TickMs);
}

void EnemyBullet::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    AdditiveBlend blend(painter);
    QGraphicsPixmapItem::paint(painter, option, widget);
}

void EnemyBullet::move()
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
        if (auto *bolt = dynamic_cast<PlayerBullet *>(item)) {
            const QPointF pos = (sceneBoundingRect().center() + bolt->sceneBoundingRect().center()) * 0.5;
            if (game)
                game->spawnSpark(pos);
            retireItem(bolt);
            retireItem(this);
            return;
        }
        if (dynamic_cast<Player *>(item)) {
            if (game)
                game->damagePlayer(1);
            retireItem(this);
            return;
        }
        if (auto *clone = dynamic_cast<PlayerClone *>(item)) {
            if (!clone->canTakeHit())
                continue;
            if (game)
                game->destroyClone(clone);
            retireItem(this);
            return;
        }
    }

    if (game && game->player() && game->player()->isVisible() && !grazed) {
        const QPointF me = sceneBoundingRect().center();
        const QPointF ship = game->player()->sceneBoundingRect().center();
        const qreal dist = qHypot(me.x() - ship.x(), me.y() - ship.y());
        if (dist > 20 && dist < 40) {
            grazed = true;
            game->noteGraze(me);
        }
    }

    const qreal scale = game ? game->timeScale() : 1.0;
    setPos(x() + vx * scale, y() + vy * scale);
    if (y() > GameConst::SceneHeight || x() < -40 || x() > GameConst::SceneWidth + 40)
        retireItem(this);
}
