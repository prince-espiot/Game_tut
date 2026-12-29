#include "enemy.h"
#include "enemybullet.h"
#include "player.h"
#include "game.h"
#include "constants.h"
#include "fx.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QGraphicsObject>
#include <QGraphicsColorizeEffect>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QList>
#include <QtMath>

namespace {
class EnemyHpBar : public QGraphicsObject
{
public:
    explicit EnemyHpBar(Enemy *owner)
        : QGraphicsObject(owner), owner(owner), barWidth(owner->boundingRect().width())
    {
        setZValue(6);
        setAcceptedMouseButtons(Qt::NoButton);
        setPos(0, owner->boundingRect().height() + 3);
    }

    // Width is captured once. Reading owner->boundingRect() here made this
    // item's geometry change silently whenever the enemy's pixmap changed -
    // with no prepareGeometryChange(), which is exactly what leaves a scene
    // index holding stale rectangles.
    QRectF boundingRect() const override
    {
        return QRectF(0, 0, barWidth, 7);
    }

    QPainterPath shape() const override { return QPainterPath(); }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override
    {
        const qreal w = boundingRect().width();
        const qreal t = owner->maxHitPoints() > 0
            ? qBound(0.0, qreal(owner->hitPoints()) / qreal(owner->maxHitPoints()), 1.0)
            : 0.0;
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, 170));
        painter->drawRoundedRect(QRectF(0, 0, w, 5), 2, 2);
        const QColor fill = t > 0.45 ? QColor(90, 220, 110)
                                     : (t > 0.22 ? QColor(255, 200, 70) : QColor(255, 70, 70));
        painter->setBrush(fill);
        painter->drawRoundedRect(QRectF(1, 1, qMax(0.0, (w - 2) * t), 3), 1, 1);
    }

private:
    Enemy *owner = nullptr;
    qreal barWidth = 0;
};
}

Enemy::Enemy(Type type, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), type(type)
{
    bindRetireObject(this, this);
    setupSprite();
    applyDifficulty();
    attachExtras();

    const int spriteW = qRound(boundingRect().width());
    const int maxX = qMax(1, qRound(GameConst::SceneWidth) - spriteW - 4);
    setPos(QRandomGenerator::global()->bounded(maxX), -boundingRect().height());
    setZValue(3);

    if (type == Type::Boss || type == Type::Ace) {
        setPos(0, 0);
        const QRectF b = sceneBoundingRect();
        setPos((GameConst::SceneWidth - b.width()) / 2 - b.left(), -b.height());
        hdir = 1;
        entered = false;
        if (type == Type::Ace)
            lifeMs = 18000;
    } else if (type == Type::Gold) {
        const bool fromLeft = QRandomGenerator::global()->bounded(2) == 0;
        const qreal midY = GameConst::SceneHeight * 0.42;
        speedX = fromLeft ? 4.4 : -4.4;
        setPos(fromLeft ? -boundingRect().width() : GameConst::SceneWidth + 8, midY);
        lifeMs = 7000;
    }
    applyLook();
    baseX = x();
    weavePhase = QRandomGenerator::global()->bounded(628) / 100.0;

    moveTimer = new QTimer(this);
    connect(moveTimer, &QTimer::timeout, this, &Enemy::move);
    moveTimer->start(GameConst::TickMs);

    int fireMs = 1400;
    int firstShotMs = 450;
    switch (type) {
    case Type::Normal:
        fireMs = 1400;
        firstShotMs = 400;
        break;
    case Type::Fast:
        fireMs = 1600;
        firstShotMs = 280;
        break;
    case Type::Tank:
        fireMs = 1100;
        firstShotMs = 500;
        break;
    case Type::Ufo:
        fireMs = 900;
        firstShotMs = 350;
        break;
    case Type::Boss:
        fireMs = 1200;
        firstShotMs = 700;
        break;
    case Type::Gold:
        fireMs = 900;
        firstShotMs = 200;
        break;
    case Type::Jammer:
        fireMs = 1600;
        firstShotMs = 500;
        break;
    case Type::Cloak:
        fireMs = 1100;
        firstShotMs = 260;
        break;
    case Type::Repairer:
        fireMs = 1800;
        firstShotMs = 700;
        break;
    case Type::Ace:
        fireMs = 900;
        firstShotMs = 400;
        break;
    }
    const int step = Game::instance() ? qMax(0, Game::instance()->level() - 1) : 0;
    fireMs = qMax(420, fireMs - step * 90);
    firstShotMs = qMax(180, firstShotMs - step * 40);
    firstShotMs += QRandomGenerator::global()->bounded(350);

    fireTimer = new QTimer(this);
    connect(fireTimer, &QTimer::timeout, this, &Enemy::fire);
    fireTimer->setInterval(fireMs);
    QTimer::singleShot(firstShotMs, this, [this]() {
        fire();
        if (fireTimer)
            fireTimer->start();
    });
}

void Enemy::setSpawnPos(qreal nx, qreal ny)
{
    setPos(nx, ny);
    baseX = x();
}

void Enemy::setupSprite()
{
    switch (type) {
    case Type::Normal:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_normal.png"), 70, 64));
        hp = maxHp = 1;
        points = 1;
        speedY = 4;
        break;
    case Type::Fast:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_fast.png"), 52, 48));
        hp = maxHp = 1;
        points = 2;
        speedY = 7;
        break;
    case Type::Tank:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_tank.png"), 92, 78));
        hp = maxHp = 3;
        points = 3;
        speedY = 2.4;
        break;
    case Type::Ufo:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_ufo.png"), 64, 64));
        hp = maxHp = 2;
        points = 3;
        speedY = 2.6;
        break;
    case Type::Boss:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_boss.png"), 140, 120));
        hp = maxHp = 12;
        points = 15;
        speedY = 3.2;
        speedX = 0;
        break;
    case Type::Gold:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_fast.png"), 56, 52));
        hp = maxHp = 2;
        points = 12;
        speedY = 0;
        tint = QColor(255, 200, 50);
        tintStrength = 0.85;
        break;
    case Type::Jammer:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_ufo.png"), 60, 60));
        hp = maxHp = 3;
        points = 5;
        speedY = 1.8;
        tint = QColor(180, 80, 255);
        tintStrength = 0.7;
        break;
    case Type::Cloak:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_fast.png"), 50, 46));
        hp = maxHp = 2;
        points = 4;
        speedY = 5.4;
        tint = QColor(80, 220, 255);
        tintStrength = 0.35;
        break;
    case Type::Repairer:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_ufo.png"), 68, 68));
        hp = maxHp = 3;
        points = 5;
        speedY = 2.0;
        tint = QColor(80, 255, 140);
        tintStrength = 0.7;
        break;
    case Type::Ace:
        setPixmap(scaledPixmap(QStringLiteral(":/studio/enemy_tank.png"), 104, 88));
        hp = maxHp = 8;
        points = 10;
        speedY = 2.6;
        tint = QColor(255, 90, 70);
        tintStrength = 0.45;
        break;
    }
}

void Enemy::applyDifficulty()
{
    const int level = Game::instance() ? qMax(1, Game::instance()->level()) : 1;
    const int step = level - 1;

    // HP used to grow +1 per level with no ceiling, so a basic enemy at level 20
    // took 20 hits and the endgame became slower rather than harder. Cap the
    // growth for regular ships and let the difficulty come from how fast they
    // arrive instead. Bosses keep their full scaling - they are meant to be walls.
    const int hpStep = qMin(step, GameConst::EnemyHpLevelCap);
    int extraHp = hpStep;
    if (type == Type::Tank || type == Type::Ace)
        extraHp = hpStep * 2;
    else if (type == Type::Boss)
        extraHp = step * 7;
    else if (type == Type::Gold)
        extraHp = 0;

    hp = maxHp = maxHp + extraHp;
    // Score still tracks the true level, so a deep run stays worth more even
    // though the ships themselves stopped getting tankier.
    points += step;

    // Boss and Ace have hand-built approach choreography; leave their pacing be.
    if (type != Type::Boss && type != Type::Ace && type != Type::Gold) {
        const qreal speedScale = qMin(GameConst::EnemySpeedMaxScale,
                                      1.0 + step * GameConst::EnemySpeedPerLevel);
        speedY *= speedScale;
    }
}

void Enemy::applyLook()
{
    if (!tint.isValid() || tintStrength <= 0.01)
        return;
    auto *fx = new QGraphicsColorizeEffect(this);
    fx->setColor(tint);
    fx->setStrength(tintStrength);
    setGraphicsEffect(fx);
    if (type == Type::Cloak)
        setOpacity(0.22);
}

void Enemy::attachExtras()
{
    if (maxHp > 1)
        hpBar = new EnemyHpBar(this);

    if (type == Type::Ufo || type == Type::Jammer || type == Type::Repairer
        || type == Type::Gold || type == Type::Cloak)
        return;

    const QPixmap flame = scaledPixmap(QStringLiteral(":/studio/fire08.png"), 14, 20);
    auto *engine = new DecorSprite(flame, this);
    engine->setRotation(180);
    engine->setTransformOriginPoint(flame.width() / 2.0, flame.height() / 2.0);
    engine->setPos((boundingRect().width() - flame.width()) / 2.0, -8);
    engine->setZValue(-1);
    engine->setOpacity(0.85);
}

bool Enemy::takeDamage(int amount)
{
    hp -= amount;
    flashHit();
    if (hpBar)
        hpBar->update();
    return hp <= 0;
}

void Enemy::heal(int amount)
{
    if (amount <= 0 || hp <= 0)
        return;
    hp = qMin(maxHp, hp + amount);
    if (hpBar)
        hpBar->update();
}

void Enemy::flashHit()
{
    auto *fx = new QGraphicsColorizeEffect(this);
    fx->setColor(Qt::white);
    fx->setStrength(0.9);
    setGraphicsEffect(fx);
    QTimer::singleShot(70, this, [this]() {
        if (tintStrength > 0.01)
            applyLook();
        else
            setGraphicsEffect(nullptr);
    });
}

void Enemy::move()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;
    if (!scene())
        return;
    if (slipOffBottom())
        return;

    // Only enemy fire damages the player, so physical contact is not a gameplay
    // event at all: no hull damage, no escort lost, and deliberately no kill and
    // no score either. Awarding the kill without the damage would have made
    // ramming the cheapest way to farm points.
    //
    // Dropping the collidingItems() scan here also removes a linear pass over
    // the whole scene for every enemy on every frame.
    //
    // To restore contact damage, reinstate a collect-then-act pass: gather the
    // Player and PlayerClone hits behind QPointer first and only then call into
    // game logic. damagePlayer() can end the run, and beginDeathSequence() ->
    // clearClones() frees every escort, so touching a collidingItems() snapshot
    // afterwards reads freed memory - that was the SIGSEGV in the BSP crash.
    const qreal scale = game ? game->timeScale() : 1.0;
    tickSpecial();
    const QRectF vis = sceneBoundingRect();
    if (vis.bottom() > 16 && vis.top() < GameConst::SceneHeight - 8)
        onScreenMs += GameConst::TickMs;
    else if (onScreenMs < GameConst::EnemyFireDelayMs)
        onScreenMs = 0;

    if (type == Type::Gold) {
        setPos(x() + speedX * scale, y() + qSin(weavePhase) * 0.6);
        weavePhase += 0.16 * scale;
        if (lifeMs > 0) {
            lifeMs -= GameConst::TickMs;
            if (lifeMs <= 0 || x() < -90 || x() > GameConst::SceneWidth + 90)
                retireItem(this);
        }
        return;
    }

    if (type == Type::Boss || type == Type::Ace) {
        const QRectF bounds = sceneBoundingRect();
        const qreal topLimit = 36;
        const qreal bottomLimit = GameConst::SceneHeight * (type == Type::Ace ? 0.48 : 0.58);

        if (!entered) {
            setPos(x(), y() + speedY * scale);
            if (sceneBoundingRect().top() >= topLimit)
                entered = true;
            return;
        }

        qreal step = hdir * speedY * scale;
        const qreal nextTop = bounds.top() + step;
        const qreal nextBottom = bounds.bottom() + step;
        if (nextTop < topLimit) {
            hdir = 1;
            step = hdir * speedY * scale;
        } else if (nextBottom > bottomLimit) {
            hdir = -1;
            step = hdir * speedY * scale;
        }

        qreal nx = x();
        if (game && game->enemiesSeekPlayer() && game->player() && game->player()->isVisible()) {
            const qreal playerX = game->player()->sceneBoundingRect().center().x();
            const qreal myX = sceneBoundingRect().center().x();
            nx += qBound(-4.0, (playerX - myX) * 0.14, 4.0) * scale;
        }
        setPos(nx, y() + step);
        clampToScene(false);
        if (type == Type::Ace && lifeMs > 0) {
            lifeMs -= GameConst::TickMs;
            if (lifeMs <= 0) {
                if (game)
                    game->onAceFled();
                retireItem(this);
            }
        }
        return;
    }

    if (type == Type::Ufo || type == Type::Jammer || type == Type::Repairer
        || (game && game->enemiesWeave())) {
        weaveAdvance();
        return;
    }

    if (game && game->enemiesSeekPlayer()) {
        seekPlayer();
        return;
    }

    setPos(x(), y() + speedY * scale);
    slipOffBottom();
}

void Enemy::seekPlayer()
{
    Game *game = Game::instance();
    const qreal scale = game ? game->timeScale() : 1.0;
    Player *player = game ? game->player() : nullptr;
    if (!player || !player->isVisible()) {
        setPos(x(), y() + speedY * scale);
        return;
    }

    const QPointF target = player->sceneBoundingRect().center();
    const QPointF me = sceneBoundingRect().center();
    QPointF delta = target - me;
    const qreal len = qHypot(delta.x(), delta.y());
    if (len < 2.0)
        return;

    delta /= len;
    qreal seek = speedY + 1.6;
    if (type == Type::Fast)
        seek = speedY + 0.8;
    else if (type == Type::Tank)
        seek = speedY + 1.2;

    setPos(x() + delta.x() * seek * scale, y() + (delta.y() * seek + speedY * 0.15) * scale);
    clampToScene(true, true);
    slipOffBottom();
}

void Enemy::weaveAdvance()
{
    Game *game = Game::instance();
    const qreal scale = game ? game->timeScale() : 1.0;
    weavePhase += 0.13 * scale;

    qreal seekX = 0;
    if (game && game->enemiesSeekPlayer() && game->player() && game->player()->isVisible()) {
        const qreal playerX = game->player()->sceneBoundingRect().center().x();
        seekX = qBound(-2.8, (playerX - (baseX + boundingRect().width() / 2)) * 0.08, 2.8);
    }
    baseX += seekX * scale;
    const qreal amp = (type == Type::Ufo) ? 52.0 : 38.0;
    setPos(baseX + qSin(weavePhase) * amp, y() + speedY * scale);
    clampToScene(true, true);
    baseX = x() - qSin(weavePhase) * amp;
    slipOffBottom();
}

void Enemy::tickSpecial()
{
    ++specialTicks;
    Game *game = Game::instance();
    if (type == Type::Cloak)
        setOpacity(0.16 + 0.5 * (0.5 + 0.5 * qSin(specialTicks * 0.12)));

    if (type == Type::Repairer && game && game->world() && (specialTicks % 70) == 0) {
        const QPointF me = sceneBoundingRect().center();
        for (QGraphicsItem *item : game->world()->childItems()) {
            auto *other = dynamic_cast<Enemy *>(item);
            if (!other || other == this || other->hitPoints() >= other->maxHitPoints())
                continue;
            const QPointF them = other->sceneBoundingRect().center();
            if (qHypot(them.x() - me.x(), them.y() - me.y()) < 120)
                other->heal(1);
        }
    }
}

bool Enemy::slipOffBottom()
{
    if (type == Type::Boss || type == Type::Ace)
        return false;
    if (sceneBoundingRect().top() < GameConst::SceneHeight - 10)
        return false;
    retireItem(this);
    return true;
}

void Enemy::clampToScene(bool allowOffTop, bool allowOffBottom)
{
    QRectF r = sceneBoundingRect();
    qreal corrX = 0;
    qreal corrY = 0;
    if (r.left() < 0)
        corrX = -r.left();
    if (r.right() > GameConst::SceneWidth)
        corrX = GameConst::SceneWidth - r.right();
    const qreal minTop = allowOffTop ? -r.height() : 0;
    if (r.top() < minTop)
        corrY = minTop - r.top();
    if (!allowOffBottom && r.bottom() > GameConst::SceneHeight)
        corrY = GameConst::SceneHeight - r.bottom();
    if (corrX != 0 || corrY != 0)
        setPos(x() + corrX, y() + corrY);
}

bool Enemy::canOpenFire() const
{
    if (type == Type::Boss || type == Type::Ace)
        return true;
    if (onScreenMs < GameConst::EnemyFireDelayMs)
        return false;
    if (onScreenMs > GameConst::EnemyFireDelayMs + GameConst::EnemyFireWindowMs)
        return false;
    return sceneBoundingRect().center().y() < GameConst::SceneHeight * 0.55;
}

void Enemy::fire()
{
    Game *game = Game::instance();
    if (game && (game->isPaused() || !game->isRunning()))
        return;
    if (!scene() || !canOpenFire())
        return;

    const QRectF bounds = sceneBoundingRect();
    if (bounds.bottom() < 8 || bounds.top() > GameConst::SceneHeight)
        return;

    const QPointF origin(bounds.center().x(), bounds.bottom() - 2);

    auto spawn = [&](qreal vx, qreal vy) {
        QGraphicsItem *parent = (game && game->world()) ? game->world() : nullptr;
        auto *b = new EnemyBullet(vx, vy, parent);
        if (!parent)
            scene()->addItem(b);
        const QPointF local = parent ? parent->mapFromScene(origin) : origin;
        b->setPos(local.x() - b->boundingRect().width() / 2, local.y());
    };

    if (type == Type::Cloak)
        setOpacity(0.18 + 0.55 * (0.5 + 0.5 * qSin(weavePhase * 0.4)));

    if (type == Type::Boss || type == Type::Ace) {
        const int level = game ? game->level() : 1;
        spawn(-3.2, 8);
        spawn(0, 9);
        spawn(3.2, 8);
        if (level >= 3) {
            spawn(-5.4, 7.2);
            spawn(5.4, 7.2);
        }
        if (game && game->enemiesSeekPlayer() && game->player() && game->player()->isVisible()) {
            const QPointF toPlayer = game->player()->sceneBoundingRect().center() - origin;
            const qreal len = qHypot(toPlayer.x(), toPlayer.y());
            if (len > 1.0) {
                spawn(toPlayer.x() / len * 10, toPlayer.y() / len * 10);
                if (level >= 4) {
                    spawn(toPlayer.x() / len * 10 - 3.0, toPlayer.y() / len * 10);
                    spawn(toPlayer.x() / len * 10 + 3.0, toPlayer.y() / len * 10);
                }
            }
        }
        return;
    }

    if (game && game->enemiesSeekPlayer() && game->player() && game->player()->isVisible()) {
        const QPointF toPlayer = game->player()->sceneBoundingRect().center() - origin;
        const qreal len = qHypot(toPlayer.x(), toPlayer.y());
        if (len > 1.0) {
            const qreal speed = (type == Type::Fast) ? 11.0 : 9.5;
            spawn(toPlayer.x() / len * speed, toPlayer.y() / len * speed);
            if (type == Type::Tank || type == Type::Ufo || type == Type::Ace || type == Type::Repairer) {
                spawn(toPlayer.x() / len * speed - 2.4, toPlayer.y() / len * speed);
                spawn(toPlayer.x() / len * speed + 2.4, toPlayer.y() / len * speed);
            }
            return;
        }
    }

    if (type == Type::Tank) {
        spawn(-2.2, 8);
        spawn(2.2, 8);
    } else {
        spawn(0, 9);
    }
}
