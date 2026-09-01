#include "enemybullet.h"
#include "player.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>

EnemyBullet::EnemyBullet(qreal vx, qreal vy, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), vx(vx), vy(vy)
{
    setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/pngfind.com-missle-png-3099111.png"), 18, 36));
    setZValue(4);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &EnemyBullet::move);
    timer->start(GameConst::TickMs);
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
        if (dynamic_cast<Player *>(item)) {
            if (game)
                game->damagePlayer(1);
            scene()->removeItem(this);
            delete this;
            return;
        }
    }

    setPos(x() + vx, y() + vy);
    if (y() > GameConst::SceneHeight || x() < -40 || x() > GameConst::SceneWidth + 40) {
        scene()->removeItem(this);
        delete this;
    }
}
