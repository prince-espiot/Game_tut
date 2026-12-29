#include "playerbullet.h"
#include "missile.h"
#include "enemy.h"
#include "enemybullet.h"
#include "meteor.h"
#include "game.h"
#include "audiomanager.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>
#include <QPainter>

PlayerBullet::PlayerBullet(qreal vx, bool wide, int damage, int power, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), vx(vx), damage(qMax(1, damage))
{
    bindRetireObject(this, this);
    if (power >= 2) {
        setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 20, 46, QColor(255, 230, 70, 235)));
        setOpacity(0.98);
        pierce = 1;
    } else if (power >= 1) {
        if (wide)
            setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 16, 42, QColor(255, 130, 35, 225)));
        else
            setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 12, 38, QColor(255, 120, 30, 225)));
        setOpacity(0.98);
    } else if (wide) {
        setPixmap(scaledPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 16, 40));
        setOpacity(0.95);
    } else {
        setPixmap(scaledPixmap(QStringLiteral(":/studio/laser_player.png"), 10, 36));
        setOpacity(1.0);
    }

    setZValue(4);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PlayerBullet::move);
    timer->start(GameConst::TickMs);
}

void PlayerBullet::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    AdditiveBlend blend(painter);
    QGraphicsPixmapItem::paint(painter, option, widget);
}

void PlayerBullet::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene())
        return;

    while (scene()) {
        bool rescan = false;
        const QList<QGraphicsItem *> hits = collidingItems();
        for (QGraphicsItem *item : hits) {
            if (!item || item == this || !item->scene())
                continue;
            if (dynamic_cast<Missile *>(item))
                continue;

            if (auto *shot = dynamic_cast<EnemyBullet *>(item)) {
                const QPointF pos = (sceneBoundingRect().center() + shot->sceneBoundingRect().center()) * 0.5;
                if (game)
                    game->spawnSpark(pos);
                retireItem(shot);
                if (pierce > 0) {
                    --pierce;
                    rescan = true;
                    break;
                }
                retireItem(this);
                return;
            }
            if (auto *crate = dynamic_cast<SupplyCrate *>(item)) {
                if (game)
                    game->openCrate(crate);
                if (!scene())
                    return;
                if (pierce > 0) {
                    --pierce;
                    rescan = true;
                    break;
                }
                retireItem(this);
                return;
            }
            if (auto *meteor = dynamic_cast<Meteor *>(item)) {
                const QPointF pos = meteor->sceneBoundingRect().center();
                if (game) {
                    game->addScoreAt(2, pos);
                    game->spawnExplosion(pos, 0.7);
                }
                AudioManager::instance().playExplosion(false);
                retireItem(meteor);
                if (!scene())
                    return;
                if (pierce > 0) {
                    --pierce;
                    rescan = true;
                    break;
                }
                retireItem(this);
                return;
            }
            auto *enemy = dynamic_cast<Enemy *>(item);
            if (!enemy)
                continue;
            const QPointF pos = enemy->sceneBoundingRect().center();
            const bool dead = enemy->takeDamage(damage);
            if (dead) {
                if (game)
                    game->onEnemyKilled(enemy, pos);
                retireItem(enemy);
            } else if (game) {
                game->onEnemyHit(pos);
            }
            if (!scene())
                return;
            if (dead && pierce > 0) {
                --pierce;
                rescan = true;
                break;
            }
            retireItem(this);
            return;
        }
        if (!rescan)
            break;
    }

    if (!scene())
        return;

    if (game && game->isJammed(sceneBoundingRect().center())) {
        game->spawnSpark(sceneBoundingRect().center());
        retireItem(this);
        return;
    }

    const qreal frames = Game::frameScale();
    setPos(x() + vx * frames, y() - 18 * frames);
    if (y() + boundingRect().height() < 0)
        retireItem(this);
}
