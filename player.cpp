#include "player.h"
#include "playerbullet.h"
#include "constants.h"
#include "audiomanager.h"
#include "game.h"

#include <QKeyEvent>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QPen>
#include <QTimer>

Player::Player(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/playerresize.png"), 70, 70));
    setTransformOriginPoint(boundingRect().center());
    setRotation(270);
    setZValue(5);
    setFlag(ItemIsFocusable);
    setFocus();

    shieldRing = new QGraphicsEllipseItem(boundingRect().adjusted(-14, -14, 14, 14), this);
    shieldRing->setPen(QPen(QColor(80, 220, 255), 3));
    shieldRing->setBrush(QColor(80, 220, 255, 55));
    shieldRing->setVisible(false);

    shotClock.start();
}

void Player::handleKeyPress(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    pressedKeys.insert(event->key());
    if (event->key() == Qt::Key_Space)
        firing = true;
}

void Player::handleKeyRelease(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    pressedKeys.remove(event->key());
    if (event->key() == Qt::Key_Space)
        firing = false;
}

void Player::setMovingLeft(bool on) { moveLeft = on; }
void Player::setMovingRight(bool on) { moveRight = on; }
void Player::setMovingUp(bool on) { moveUp = on; }
void Player::setMovingDown(bool on) { moveDown = on; }
void Player::setFiring(bool on) { firing = on; }

void Player::setTargetPos(const QPointF &scenePos)
{
    followTarget = true;
    targetPos = scenePos;
}

void Player::clearTarget()
{
    followTarget = false;
}

void Player::tick()
{
    if (!scene() || (Game::instance() && Game::instance()->isPaused()))
        return;

    qreal dx = 0;
    qreal dy = 0;
    if (pressedKeys.contains(Qt::Key_Left) || pressedKeys.contains(Qt::Key_A) || moveLeft)
        dx -= speed;
    if (pressedKeys.contains(Qt::Key_Right) || pressedKeys.contains(Qt::Key_D) || moveRight)
        dx += speed;
    if (pressedKeys.contains(Qt::Key_Up) || pressedKeys.contains(Qt::Key_W) || moveUp)
        dy -= speed;
    if (pressedKeys.contains(Qt::Key_Down) || pressedKeys.contains(Qt::Key_S) || moveDown)
        dy += speed;

    if (followTarget) {
        const QPointF c = sceneBoundingRect().center();
        const QPointF delta = targetPos - c;
        dx += qBound(-speed * 1.4, delta.x() * 0.25, speed * 1.4);
        dy += qBound(-speed * 1.4, delta.y() * 0.25, speed * 1.4);
    }

    if (recoilTicks > 0) {
        dy += 3;
        --recoilTicks;
    }

    if (dx != 0 || dy != 0)
        setPos(x() + dx, y() + dy);

    clampToScene();

    if (firing)
        fire();
}

void Player::fire()
{
    if (!scene())
        return;
    if (shotClock.elapsed() < fireCooldownMs())
        return;

    shotClock.restart();
    auto *bullet = new PlayerBullet();
    const QRectF nose = sceneBoundingRect();
    bullet->setPos(nose.center().x() - bullet->boundingRect().width() / 2,
                   nose.top() - bullet->boundingRect().height() + 8);
    if (Game::instance() && Game::instance()->world())
        bullet->setParentItem(Game::instance()->world());
    else
        scene()->addItem(bullet);

    spawnMuzzleFlash();
    nudgeRecoil();
    AudioManager::instance().playShoot();
}

void Player::setRapidFire(bool enabled)
{
    rapidFire = enabled;
}

void Player::setShielded(bool enabled)
{
    shielded = enabled;
    shieldRing->setVisible(enabled);
}

bool Player::hasShield() const
{
    return shielded;
}

void Player::resetState()
{
    pressedKeys.clear();
    moveLeft = moveRight = moveUp = moveDown = false;
    firing = false;
    followTarget = false;
    setRapidFire(false);
    setShielded(false);
    recoilTicks = 0;
}

void Player::nudgeRecoil()
{
    recoilTicks = 3;
}

void Player::clampToScene()
{
    const qreal w = GameConst::SceneWidth;
    const qreal h = GameConst::SceneHeight;
    QRectF r = sceneBoundingRect();
    qreal corrX = 0;
    qreal corrY = 0;
    if (r.left() < 0)
        corrX = -r.left();
    if (r.right() > w)
        corrX = w - r.right();
    if (r.top() < 0)
        corrY = -r.top();
    if (r.bottom() > h)
        corrY = h - r.bottom();
    if (corrX != 0 || corrY != 0)
        setPos(x() + corrX, y() + corrY);
}

void Player::spawnMuzzleFlash()
{
    const QRectF r = sceneBoundingRect();
    auto *flash = new QGraphicsEllipseItem(-8, -8, 16, 16);
    flash->setBrush(QColor(255, 220, 80, 220));
    flash->setPen(Qt::NoPen);
    flash->setZValue(6);
    flash->setPos(r.center().x(), r.top() + 6);
    if (Game::instance() && Game::instance()->world())
        flash->setParentItem(Game::instance()->world());
    else if (scene())
        scene()->addItem(flash);
    QTimer::singleShot(70, this, [flash]() { delete flash; });
}

int Player::fireCooldownMs() const
{
    return rapidFire ? 90 : 220;
}
