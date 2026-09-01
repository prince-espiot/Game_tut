#include "playerbullet.h"
#include "enemy.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>

PlayerBullet::PlayerBullet(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/resizefirebullet.png"), 18, 32));
    setZValue(4);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PlayerBullet::move);
    timer->start(GameConst::TickMs);
}

void PlayerBullet::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene())
        return;

    const QList<QGraphicsItem *> hits = collidingItems();
    for (QGraphicsItem *item : hits) {
        auto *enemy = dynamic_cast<Enemy *>(item);
        if (!enemy)
            continue;
        const QPointF pos = enemy->sceneBoundingRect().center();
        const bool dead = enemy->takeDamage(1);
        if (dead) {
            if (game)
                game->onEnemyKilled(enemy, pos);
            scene()->removeItem(enemy);
            delete enemy;
        }
        scene()->removeItem(this);
        delete this;
        return;
    }

    setPos(x(), y() - 18);
    if (y() + boundingRect().height() < 0) {
        scene()->removeItem(this);
        delete this;
    }
}
