#include "missile.h"
#include "enemy.h"
#include "enemybullet.h"
#include "meteor.h"
#include "game.h"
#include "fx.h"
#include "audiomanager.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QList>
#include <QtMath>

Missile::Missile(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/missile.png"), 22, 48));
    setOffset(-boundingRect().width() / 2, -boundingRect().height() / 2);
    setZValue(6);
    setTransformOriginPoint(0, 0);
    setOpacity(0.98);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Missile::move);
    timer->start(GameConst::TickMs);
}

QPainterPath Missile::shape() const
{
    QPainterPath path;
    path.addEllipse(QRectF(-16, -20, 32, 40));
    return path;
}

void Missile::acquireTarget()
{
    Game *game = Game::instance();
    if (!game || !game->world())
        return;

    const QPointF me = sceneBoundingRect().center();
    const qreal radius = GameConst::MissileBlastRadius;
    const int blastDmg = GameConst::MissileDamage;

    QList<Enemy *> enemies;
    QList<Meteor *> rocks;
    for (QGraphicsItem *item : game->world()->childItems()) {
        if (auto *enemy = dynamic_cast<Enemy *>(item))
            enemies.append(enemy);
        else if (auto *meteor = dynamic_cast<Meteor *>(item))
            rocks.append(meteor);
    }
    if (enemies.isEmpty()) {
        target = nullptr;
        return;
    }

    Enemy *best = nullptr;
    qreal bestScore = -1e18;
    for (Enemy *aim : enemies) {
        const QPointF blast = aim->sceneBoundingRect().center();
        // Prefer aim points we can still reach (ahead / nearby).
        const qreal dist = qHypot(blast.x() - me.x(), blast.y() - me.y());
        const qreal behindPenalty = (blast.y() > me.y() + 40.0) ? 120.0 : 0.0;

        qreal damageValue = 0.0;
        int kills = 0;
        int hits = 0;
        for (Enemy *other : enemies) {
            const QPointF c = other->sceneBoundingRect().center();
            if (qHypot(c.x() - blast.x(), c.y() - blast.y()) > radius)
                continue;
            const int hp = other->hitPoints();
            const int dealt = qMin(blastDmg, hp);
            damageValue += dealt;
            // Extra weight for finishing blows and high-value targets.
            if (dealt >= hp) {
                ++kills;
                damageValue += 2.5 + other->scoreValue() * 0.35;
            } else {
                damageValue += 0.35;
            }
            if (other->isBoss() || other->isAce())
                damageValue += 3.0;
            else if (other->isJammer() || other->isRepairer())
                damageValue += 1.5;
            ++hits;
        }
        for (Meteor *rock : rocks) {
            const QPointF c = rock->sceneBoundingRect().center();
            if (qHypot(c.x() - blast.x(), c.y() - blast.y()) <= radius)
                damageValue += 0.8;
        }

        // Maximize blast damage; break ties toward nearer / ahead targets.
        const qreal score = damageValue * 1000.0 - dist - behindPenalty + hits * 8.0 + kills * 40.0;
        if (score > bestScore) {
            bestScore = score;
            best = aim;
        }
    }
    target = best;
}

void Missile::spawnTrail()
{
    if (!scene())
        return;
    QGraphicsItem *parent = nullptr;
    if (Game::instance() && Game::instance()->world())
        parent = Game::instance()->world();
    auto *puff = new HitSpark(parent);
    puff->setPos(sceneBoundingRect().center());
    puff->setOpacity(0.65);
}

void Missile::detonate()
{
    if (detonating)
        return;
    detonating = true;
    const QPointF pos = sceneBoundingRect().center();
    if (Game *game = Game::instance())
        game->detonateMissile(pos);
    retireItem(this);
}

void Missile::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene() || detonating)
        return;

    const QList<QGraphicsItem *> hits = collidingItems();
    for (QGraphicsItem *item : hits) {
        if (dynamic_cast<Enemy *>(item) || dynamic_cast<Meteor *>(item)
            || dynamic_cast<SupplyCrate *>(item)) {
            detonate();
            return;
        }
        if (auto *shot = dynamic_cast<EnemyBullet *>(item)) {
            retireItem(shot);
            detonate();
            return;
        }
    }

    lifeMs -= GameConst::TickMs;
    if (lifeMs <= 0) {
        detonate();
        return;
    }

    const qreal scale = game ? game->timeScale() : 1.0;
    const bool jammed = game && game->isJammed(sceneBoundingRect().center());
    if (!jammed) {
        // Retarget often so the missile can switch to denser / higher-damage clusters.
        retargetMs -= GameConst::TickMs;
        if (!target || retargetMs <= 0) {
            acquireTarget();
            retargetMs = 140;
        }
        if (target) {
            const QPointF me = sceneBoundingRect().center();
            const QPointF aim = target->sceneBoundingRect().center();
            QPointF delta = aim - me;
            const qreal len = qHypot(delta.x(), delta.y());
            if (len > 1.0) {
                const qreal wantX = delta.x() / len * GameConst::MissileSpeed;
                const qreal wantY = delta.y() / len * GameConst::MissileSpeed;
                vx = vx * 0.72 + wantX * 0.28;
                vy = vy * 0.72 + wantY * 0.28;
            }
        }
    }

    setPos(x() + vx * scale, y() + vy * scale);
    setRotation(qRadiansToDegrees(qAtan2(vx, -vy)));

    if (++trailTick >= 3) {
        trailTick = 0;
        spawnTrail();
    }

    const QRectF r = sceneBoundingRect();
    if (r.bottom() < -40 || r.top() > GameConst::SceneHeight + 40
        || r.right() < -40 || r.left() > GameConst::SceneWidth + 40) {
        detonate();
    }
}
