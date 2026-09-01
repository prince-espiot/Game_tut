#include "enemy.h"
#include "enemybullet.h"
#include "player.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QRandomGenerator>
#include <QList>

Enemy::Enemy(Type type, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), type(type)
{
    setupSprite();

    const int spriteW = qRound(boundingRect().width());
    const int maxX = qMax(1, qRound(GameConst::SceneWidth) - spriteW - 4);
    setPos(QRandomGenerator::global()->bounded(maxX), -boundingRect().height());
    setZValue(3);

    if (type == Type::Boss)
        setPos((GameConst::SceneWidth - boundingRect().width()) / 2, -boundingRect().height());

    moveTimer = new QTimer(this);
    connect(moveTimer, &QTimer::timeout, this, &Enemy::move);
    moveTimer->start(GameConst::TickMs);

    int fireMs = 0;
    switch (type) {
    case Type::Normal: fireMs = 4000; break;
    case Type::Fast:   fireMs = 0; break;
    case Type::Tank:   fireMs = 2500; break;
    case Type::Boss:   fireMs = 1600; break;
    }
    if (fireMs > 0) {
        fireTimer = new QTimer(this);
        connect(fireTimer, &QTimer::timeout, this, &Enemy::fire);
        fireTimer->start(fireMs);
    }
}

void Enemy::setupSprite()
{
    switch (type) {
    case Type::Normal:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/jetenemy.png"), 64, 64));
        hp = maxHp = 1;
        points = 1;
        speedY = 4;
        break;
    case Type::Fast:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/enemynigeria.png"), 48, 48));
        hp = maxHp = 1;
        points = 2;
        speedY = 7;
        break;
    case Type::Tank:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/pngfind.com-fighter-jet-png-220137.png"), 86, 70));
        hp = maxHp = 3;
        points = 3;
        speedY = 2.4;
        break;
    case Type::Boss:
        setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/pngfind.com-fighter-jet-png-220137.png"), 150, 120));
        setTransformOriginPoint(boundingRect().center());
        setRotation(90);
        hp = maxHp = 12;
        points = 15;
        speedY = 3.2;
        speedX = 0;
        break;
    }
}

bool Enemy::takeDamage(int amount)
{
    hp -= amount;
    flashHit();
    if (hp <= 0)
        return true;
    setOpacity(0.45 + 0.55 * (qreal(hp) / qreal(maxHp)));
    return false;
}

void Enemy::flashHit()
{
    setOpacity(0.35);
    QTimer::singleShot(80, this, [this]() {
        if (hp > 0)
            setOpacity(0.45 + 0.55 * (qreal(hp) / qreal(maxHp)));
    });
}

void Enemy::move()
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
                game->damagePlayer(type == Type::Boss ? 2 : 1);
            if (type != Type::Boss) {
                const QPointF pos = sceneBoundingRect().center();
                if (game)
                    game->onEnemyKilled(this, pos);
                scene()->removeItem(this);
                delete this;
                return;
            }
        }
    }

    if (type == Type::Boss) {
        const QRectF bounds = sceneBoundingRect();
        qreal ny = y() + hdir * speedY;
        const qreal topLimit = 30;
        const qreal bottomLimit = GameConst::SceneHeight * 0.58;
        const qreal nextTop = bounds.top() + hdir * speedY;
        const qreal nextBottom = bounds.bottom() + hdir * speedY;

        if (nextTop < topLimit) {
            ny += topLimit - nextTop;
            hdir = 1;
        } else if (nextBottom > bottomLimit) {
            ny -= nextBottom - bottomLimit;
            hdir = -1;
        }

        const qreal nx = (GameConst::SceneWidth - bounds.width()) / 2
                         - (bounds.left() - x());
        setPos(nx, ny);
        return;
    }

    setPos(x(), y() + speedY);
    if (y() > GameConst::SceneHeight + 20) {
        scene()->removeItem(this);
        delete this;
    }
}

void Enemy::fire()
{
    Game *game = Game::instance();
    if (game && (game->isPaused() || !game->isRunning()))
        return;
    if (!scene())
        return;

    const QRectF bounds = sceneBoundingRect();
    const QPointF origin(bounds.center().x(), bounds.bottom() - 4);

    auto spawn = [&](qreal vx, qreal vy) {
        auto *b = new EnemyBullet(vx, vy);
        b->setPos(origin.x() - b->boundingRect().width() / 2, origin.y());
        if (game && game->world())
            b->setParentItem(game->world());
        else
            scene()->addItem(b);
    };

    if (type == Type::Boss) {
        spawn(-3.2, 7);
        spawn(0, 8);
        spawn(3.2, 7);
    } else {
        spawn(0, 8);
    }
}
