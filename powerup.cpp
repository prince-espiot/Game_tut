#include "powerup.h"
#include "player.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>
#include <QtMath>
#include <QRandomGenerator>

PowerUp::PowerUp(Kind kind, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), m_kind(kind)
{
    bindRetireObject(this, this);
    switch (kind) {
    case Kind::Health:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_health.png"), 34, 34));
        break;
    case Kind::RapidFire:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_rapid.png"), 36, 36));
        break;
    case Kind::Shield:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_shield.png"), 36, 36));
        break;
    case Kind::SpreadShot:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_spread.png"), 36, 36));
        break;
    case Kind::SpeedBoost:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/speed.png"), 34, 40));
        break;
    case Kind::SlowMo:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_slow.png"), 36, 36));
        break;
    case Kind::DoubleScore:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_score.png"), 34, 34));
        break;
    case Kind::Bomb:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/power_bomb.png"), 36, 36));
        break;
    case Kind::Clone:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/player.png"), 32, 32));
        break;
    case Kind::Plasma:
        setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 16, 36, QColor(255, 120, 30)));
        break;
    case Kind::Nova:
        setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 18, 38, QColor(255, 220, 60)));
        break;
    case Kind::Missile:
        setPixmap(tintedPixmap(QStringLiteral(":/studio/power_bomb.png"), 34, 38, QColor(255, 150, 40)));
        break;
    }
    setZValue(4);
    setTransformOriginPoint(boundingRect().center());
    phase = QRandomGenerator::global()->bounded(628) / 100.0;
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PowerUp::move);
    timer->start(GameConst::TickMs);
}

void PowerUp::move()
{
    Game *game = Game::instance();
    if (collected || (game && game->isPaused()))
        return;
    if (!scene())
        return;

    const QList<QGraphicsItem *> hits = collidingItems();
    for (QGraphicsItem *item : hits) {
        if (!item || !item->scene())
            continue;
        if (dynamic_cast<Player *>(item)) {
            collected = true;
            if (timer)
                timer->stop();
            const Kind kind = m_kind;
            retireItem(this);
            if (game)
                game->applyPowerUp(kind);
            return;
        }
    }

    const qreal scale = game ? game->timeScale() : 1.0;
    phase += 0.16 * scale;
    setScale(1.0 + 0.09 * qSin(phase * 2.0));
    setOpacity(0.78 + 0.22 * qSin(phase * 3.0));

    qreal nx = x();
    qreal ny = y() + 2.5 * scale;
    if (game && game->player() && game->player()->isVisible()) {
        const QPointF me = sceneBoundingRect().center();
        const QPointF target = game->player()->sceneBoundingRect().center();
        const QPointF delta = target - me;
        const qreal dist = qHypot(delta.x(), delta.y());
        if (dist < 110 && dist > 1.0) {
            nx += delta.x() / dist * 5.2 * scale;
            ny += delta.y() / dist * 5.2 * scale;
        } else {
            nx += qSin(phase) * 0.6;
        }
    }

    setPos(nx, ny);
    if (y() > GameConst::SceneHeight)
        retireItem(this);
}
