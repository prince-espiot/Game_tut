#include "powerup.h"
#include "player.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>

PowerUp::PowerUp(Kind kind, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), m_kind(kind)
{
    switch (kind) {
    case Kind::Health:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/red_hearts.png"), 32, 32));
        break;
    case Kind::RapidFire:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/resizefirebullet.png"), 22, 36));
        break;
    case Kind::Shield:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/hearts.png"), 32, 32));
        break;
    }
    setZValue(4);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PowerUp::move);
    timer->start(GameConst::TickMs);
}

void PowerUp::move()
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
                game->applyPowerUp(m_kind);
            scene()->removeItem(this);
            delete this;
            return;
        }
    }

    setPos(x(), y() + 3);
    if (y() > GameConst::SceneHeight) {
        scene()->removeItem(this);
        delete this;
    }
}
