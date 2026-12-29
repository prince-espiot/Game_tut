#include "player.h"
#include "playerbullet.h"
#include "missile.h"
#include "constants.h"
#include "audiomanager.h"
#include "game.h"
#include "fx.h"

#include <QKeyEvent>
#include <QGraphicsScene>
#include <QGraphicsColorizeEffect>
#include <QTimer>
#include <QtMath>

namespace {
void pinUnderShip(QGraphicsPixmapItem *host, QGraphicsPixmapItem *fx, qreal yInset)
{
    if (!host || !fx)
        return;
    const QRectF ship = host->boundingRect();
    const QRectF r = fx->boundingRect();
    fx->setPos(ship.center().x() - r.center().x(), ship.bottom() - yInset);
    fx->setTransformOriginPoint(r.center().x(), 0);
}
}

Player::Player(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/player.png"), 72, 72));
    setZValue(5);
    setFlag(ItemIsFocusable);
    setFocus();
    setTransformOriginPoint(boundingRect().center());

    flameA = scaledPixmap(QStringLiteral(":/studio/fire08.png"), 18, 28);
    flameB = scaledPixmap(QStringLiteral(":/studio/fire09.png"), 18, 28);
    thruster = new AdditiveSprite(flameA, this);
    pinUnderShip(this, thruster, 4);
    thruster->setZValue(-1);

    boostFlame = new AdditiveSprite(scaledPixmap(QStringLiteral(":/studio/fire00.png"), 22, 36), this);
    pinUnderShip(this, boostFlame, 2);
    boostFlame->setZValue(-2);
    boostFlame->setVisible(false);

    boostSprite = new AdditiveSprite(scaledPixmap(QStringLiteral(":/studio/speed.png"), 36, 42), this);
    pinUnderShip(this, boostSprite, 1);
    boostSprite->setZValue(-3);
    boostSprite->setOpacity(0.7);
    boostSprite->setVisible(false);

    const QPixmap shieldPix = scaledPixmap(QStringLiteral(":/studio/shield.png"), 130, 110);
    shieldSprite = new DecorSprite(shieldPix, this);
    const QRectF ship = boundingRect();
    const QRectF bubble = shieldSprite->boundingRect();
    shieldSprite->setPos(ship.center() - bubble.center());
    shieldSprite->setZValue(2);
    shieldSprite->setVisible(false);
    shieldSprite->setTransformOriginPoint(bubble.center());

    gunGlow = new AdditiveSprite(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 10, 22, QColor(255, 130, 40)), this);
    gunGlow->setPos((boundingRect().width() - gunGlow->boundingRect().width()) / 2.0, -8);
    gunGlow->setZValue(3);
    gunGlow->setVisible(false);

    shotClock.start();
}

void Player::handleKeyPress(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    pressedKeys.insert(event->key());
    if (event->key() == Qt::Key_Space)
        firing = true;
    if (event->key() == Qt::Key_X || event->key() == Qt::Key_M
        || event->key() == Qt::Key_Control || event->key() == Qt::Key_E)
        missileWanted = true;
}

void Player::handleKeyRelease(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    pressedKeys.remove(event->key());
    if (event->key() == Qt::Key_Space)
        firing = false;
    if (event->key() == Qt::Key_X || event->key() == Qt::Key_M
        || event->key() == Qt::Key_Control || event->key() == Qt::Key_E)
        missileWanted = false;
}

void Player::setMovingLeft(bool on) { moveLeft = on; }
void Player::setMovingRight(bool on) { moveRight = on; }
void Player::setMovingUp(bool on) { moveUp = on; }
void Player::setMovingDown(bool on) { moveDown = on; }
void Player::setFiring(bool on) { firing = on; }
void Player::setMissileWanted(bool on) { missileWanted = on; }

void Player::addMissileAmmo(int count)
{
    missiles = qMin(GameConst::MissileMaxAmmo, missiles + qMax(0, count));
    if (Game *game = Game::instance())
        game->refreshStatus();
}

void Player::setTargetPos(const QPointF &scenePos)
{
    followTarget = true;
    targetPos = scenePos;
}

void Player::clearTarget()
{
    followTarget = false;
}

void Player::setAnalogMove(qreal nx, qreal ny)
{
    analogX = qBound(-1.0, nx, 1.0);
    analogY = qBound(-1.0, ny, 1.0);
}

void Player::setAutoFire(bool on)
{
    autoFire = on;
}

void Player::tick()
{
    if (!scene() || (Game::instance() && Game::instance()->isPaused()))
        return;

    qreal dx = 0;
    qreal dy = 0;
    const qreal frames = Game::frameScale();   // real frame time vs the 16 ms the speeds are tuned for
    const qreal moveSpeed = (speedBoost ? speed * 1.45 : speed) * frames;
    if (pressedKeys.contains(Qt::Key_Left) || pressedKeys.contains(Qt::Key_A) || moveLeft)
        dx -= moveSpeed;
    if (pressedKeys.contains(Qt::Key_Right) || pressedKeys.contains(Qt::Key_D) || moveRight)
        dx += moveSpeed;
    if (pressedKeys.contains(Qt::Key_Up) || pressedKeys.contains(Qt::Key_W) || moveUp)
        dy -= moveSpeed;
    if (pressedKeys.contains(Qt::Key_Down) || pressedKeys.contains(Qt::Key_S) || moveDown)
        dy += moveSpeed;

    dx += analogX * moveSpeed;
    dy += analogY * moveSpeed;

    if (followTarget) {
        const QPointF c = sceneBoundingRect().center();
        const QPointF delta = targetPos - c;
        const qreal catchUp = 1.0 - qPow(1.0 - (isPhoneBuild() ? 0.92 : 0.55), frames);
        const qreal cap = moveSpeed * (isPhoneBuild() ? 3.4 : 1.9);
        dx += qBound(-cap, delta.x() * catchUp, cap);
        dy += qBound(-cap, delta.y() * catchUp, cap);
    }

    if (recoilTicks > 0) {
        dy += 3 * frames;
        --recoilTicks;
    }

    if (dx != 0 || dy != 0)
        setPos(x() + dx, y() + dy);

    qreal targetTilt = 0;
    if (dx > 0.8)
        targetTilt = 14;
    else if (dx < -0.8)
        targetTilt = -14;
    const qreal tiltKeep = qPow(0.72, frames);
    tilt = tilt * tiltKeep + targetTilt * (1.0 - tiltKeep);
    setRotation(tilt);

    clampToScene();
    updateThruster();

    if (speedBoost && Game::instance() && (flameTicks % (isPhoneBuild() ? 10 : 4)) == 0)
        Game::instance()->spawnAfterimage(this);

    if (missileGapMs > 0)
        missileGapMs -= Game::frameMs();

    if (firing || autoFire)
        fire();
    if (missileWanted)
        fireMissile();
}

void Player::fire()
{
    if (!scene())
        return;
    if (shotClock.elapsed() < fireCooldownMs())
        return;

    shotClock.restart();
    const QRectF nose = sceneBoundingRect();
    const bool wide = spreadShot || rapidFire || nova || overdrive;
    auto spawn = [&](qreal vx) {
        auto *bullet = new PlayerBullet(vx, wide, shotDamage(), gunPower());
        bullet->setPos(nose.center().x() - bullet->boundingRect().width() / 2 + vx * 2,
                       nose.top() - bullet->boundingRect().height() + 10);
        if (Game::instance() && Game::instance()->world())
            bullet->setParentItem(Game::instance()->world());
        else
            scene()->addItem(bullet);
    };
    spawn(0);
    if (overdrive) {
        // Narrower fan on phones: five streams at this cadence is ~80 bullets a
        // second, and every one is a scene item with its own collision pass.
        if (!isPhoneBuild()) {
            spawn(-6.5);
            spawn(6.5);
        }
        spawn(-3.0);
        spawn(3.0);
    } else if (spreadShot) {
        spawn(-4.2);
        spawn(4.2);
    }

    spawnMuzzleFlash();
    nudgeRecoil();
    AudioManager::instance().playShoot(gunPower());
}

void Player::fireMissile()
{
    if (!scene())
        return;
    if (missileGapMs > 0)
        return;
    if (missiles <= 0)
        return;

    --missiles;
    missileGapMs = GameConst::MissileShotGapMs;

    auto *rocket = new Missile;
    const QPointF nose(sceneBoundingRect().center().x(), sceneBoundingRect().top() - 8);
    if (Game::instance() && Game::instance()->world()) {
        rocket->setParentItem(Game::instance()->world());
        rocket->setPos(Game::instance()->world()->mapFromScene(nose));
    } else {
        scene()->addItem(rocket);
        rocket->setPos(nose);
    }

    spawnMuzzleFlash();
    nudgeRecoil();
    AudioManager::instance().playShoot(2);
    if (Game::instance())
        Game::instance()->refreshStatus();
}

void Player::setRapidFire(bool enabled)
{
    rapidFire = enabled;
}

void Player::setShielded(bool enabled)
{
    shielded = enabled;
    shieldSprite->setVisible(enabled);
    if (enabled) {
        shieldPulse = 0;
        AudioManager::instance().playShield();
    } else {
        shieldSprite->setScale(1.0);
        shieldSprite->setOpacity(1.0);
    }
}

bool Player::hasShield() const
{
    return shielded;
}

void Player::setSpreadShot(bool enabled)
{
    spreadShot = enabled;
}

void Player::setOverdrive(bool enabled)
{
    if (overdrive == enabled)
        return;
    overdrive = enabled;
    refreshGunLook();
    updateThruster();
}

void Player::setPlasma(bool enabled)
{
    plasma = enabled;
    refreshGunLook();
}

void Player::setNova(bool enabled)
{
    nova = enabled;
    refreshGunLook();
}

void Player::refreshGunLook()
{
    if (!gunGlow)
        return;
    const int power = gunPower();
    gunGlow->setVisible(power > 0);
    if (power >= 2)
        gunGlow->setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 14, 26, QColor(255, 230, 70)));
    else if (power >= 1)
        gunGlow->setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 10, 22, QColor(255, 130, 40)));
}

void Player::setSpeedBoost(bool enabled)
{
    speedBoost = enabled;
    if (boostSprite)
        boostSprite->setVisible(enabled);
    if (boostFlame)
        boostFlame->setVisible(enabled);
    if (thruster)
        thruster->setScale(enabled ? 1.45 : 1.0);
}

bool Player::hasSpreadShot() const
{
    return spreadShot;
}

void Player::resetState()
{
    pressedKeys.clear();
    moveLeft = moveRight = moveUp = moveDown = false;
    firing = false;
    missileWanted = false;
    followTarget = false;
    analogX = analogY = 0;
    tilt = 0;
    missiles = GameConst::MissileStartAmmo;
    missileGapMs = 0;
    setRotation(0);
    setOpacity(1.0);
    setRapidFire(false);
    setShielded(false);
    setSpreadShot(false);
    setSpeedBoost(false);
    setPlasma(false);
    setNova(false);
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
    const QString path = (rapidFire || spreadShot || plasma || nova)
        ? QStringLiteral(":/studio/fire00.png")
        : QStringLiteral(":/studio/fire16.png");
    QPixmap flashPix = scaledPixmap(path, nova ? 26 : 20, nova ? 30 : 24);
    if (nova)
        flashPix = tintedPixmap(path, 26, 30, QColor(255, 230, 70));
    else if (plasma)
        flashPix = tintedPixmap(path, 22, 26, QColor(255, 130, 40));
    auto *flash = new AdditiveSprite(flashPix, this);
    flash->setZValue(6);
    flash->setPos((boundingRect().width() - flash->boundingRect().width()) / 2.0, -12);
    QTimer::singleShot(70, this, [flash]() {
        if (flash)
            delete flash;
    });
}

void Player::updateThruster()
{
    ++flameTicks;
    thruster->setPixmap((flameTicks / 3) % 2 == 0 ? flameA : flameB);
    pinUnderShip(this, thruster, 4);
    if (shielded) {
        ++shieldPulse;
        const qreal s = 1.0 + 0.08 * qSin(shieldPulse * 0.28);
        shieldSprite->setScale(s);
        shieldSprite->setOpacity(0.55 + 0.35 * qSin(shieldPulse * 0.22));
    }
    if (speedBoost && boostSprite)
        boostSprite->setOpacity(0.45 + 0.3 * qSin(flameTicks * 0.3));
    if (gunGlow && gunGlow->isVisible())
        gunGlow->setOpacity(0.55 + 0.4 * qSin(flameTicks * 0.35));
}

int Player::fireCooldownMs() const
{
    if (overdrive)
        return 62;
    return rapidFire ? 90 : 220;
}

PlayerClone::PlayerClone(qreal side, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), side(side)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/player.png"), 48, 48));
    setZValue(4);
    setOpacity(0.78);
    setAcceptedMouseButtons(Qt::NoButton);
    setTransformOriginPoint(boundingRect().center());
    bodyTint = new QGraphicsColorizeEffect(this);
    bodyTint->setColor(QColor(70, 210, 255));
    bodyTint->setStrength(0.62);
    setGraphicsEffect(bodyTint);
    gunGlow = new AdditiveSprite(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 8, 18, QColor(255, 130, 40)), this);
    gunGlow->setPos((boundingRect().width() - gunGlow->boundingRect().width()) / 2.0, -6);
    gunGlow->setZValue(3);
    gunGlow->setVisible(false);
    shotClock.start();
    spawnClock.start();
    refreshAssist();
}

void PlayerClone::refreshAssist()
{
    remain = GameConst::CloneAssistMs;
}

bool PlayerClone::canTakeHit() const
{
    return spawnClock.elapsed() >= 700;
}

bool PlayerClone::tick(Player *host, bool pinned)
{
    if (pinned) {
        if (remain < 2000)
            remain = GameConst::CloneAssistMs;
    } else {
        remain -= Game::frameMs();
    }
    if (remain <= 0)
        return false;
    if (!host || !host->isVisible())
        return true;
    const qreal frames = Game::frameScale();
    phase += 0.18 * frames;
    // side encodes both direction and rank (-1, +1, -2, +2, ...) so a wing of
    // any size fans out and staggers back instead of stacking on one spot.
    const qreal rank = qMax(1.0, qAbs(side));
    const qreal dir = side < 0 ? -1.0 : 1.0;
    qreal wantX = host->pos().x() + dir * (44 + (rank - 1) * 30);
    // Keep the outer ranks on screen; the host is clamped but its escorts are not.
    wantX = qBound(-10.0, wantX, GameConst::SceneWidth - boundingRect().width() + 10);
    const qreal wantY = host->pos().y() + 12 + (rank - 1) * 15 + 4 * qSin(phase);
    const qreal follow = qPow(0.28, frames);   // fraction of the old position kept this frame
    setPos(x() * follow + wantX * (1.0 - follow), y() * follow + wantY * (1.0 - follow));
    setRotation(host->rotation() * 0.85);
    syncLaser(host);
    qreal pulse = 0.55 + 0.22 * (0.5 + 0.5 * qSin(phase * 1.6));
    if (remain < 2000)
        pulse *= 0.35 + 0.65 * (0.5 + 0.5 * qSin(phase * 8.0));
    setOpacity(pulse);
    if (host->isShooting())
        tryFire(host);
    return true;
}

void PlayerClone::syncLaser(Player *host)
{
    if (!host)
        return;
    const int power = host->gunPower();
    if (power == shownPower)
        return;
    shownPower = power;
    if (bodyTint) {
        if (power >= 2) {
            bodyTint->setColor(QColor(255, 220, 70));
            bodyTint->setStrength(0.7);
        } else if (power >= 1) {
            bodyTint->setColor(QColor(255, 130, 40));
            bodyTint->setStrength(0.68);
        } else {
            bodyTint->setColor(QColor(70, 210, 255));
            bodyTint->setStrength(0.62);
        }
    }
    if (!gunGlow)
        return;
    gunGlow->setVisible(power > 0);
    if (power >= 2)
        gunGlow->setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player_wide.png"), 12, 22, QColor(255, 230, 70)));
    else if (power >= 1)
        gunGlow->setPixmap(tintedPixmap(QStringLiteral(":/studio/laser_player.png"), 8, 18, QColor(255, 130, 40)));
}

void PlayerClone::tryFire(Player *host)
{
    if (!scene() || !host)
        return;
    // Mirror the host's cooldown so Overdrive (and anything added later) reaches
    // the escorts, but never faster than the wing-size floor.
    const int wing = Game::instance() ? qMax(1, Game::instance()->cloneCount()) : 1;
    const int floorMs = GameConst::CloneFireFloorMs
                        + (wing - 1) * GameConst::CloneFirePerEscortMs;
    if (shotClock.elapsed() < qMax(host->fireCooldownMs(), floorMs))
        return;
    shotClock.restart();

    const QRectF nose = sceneBoundingRect();
    const int power = host->gunPower();
    const bool wide = host->hasSpreadShot() || host->hasRapidFire() || power >= 2;
    auto spawn = [&](qreal vx) {
        auto *bullet = new PlayerBullet(vx, wide, host->shotDamage(), power);
        bullet->setPos(nose.center().x() - bullet->boundingRect().width() / 2 + vx * 2,
                       nose.top() - bullet->boundingRect().height() + 8);
        if (Game::instance() && Game::instance()->world())
            bullet->setParentItem(Game::instance()->world());
        else
            scene()->addItem(bullet);
    };
    spawn(0);
    if (host->hasOverdrive()) {
        // Three streams, not the host's five: the wing multiplies whatever it
        // fires by up to CloneMax.
        spawn(-2.8);
        spawn(2.8);
    } else if (host->hasSpreadShot()) {
        spawn(-3.6);
        spawn(3.6);
    }
}
