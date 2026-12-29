#ifndef PLAYER_H
#define PLAYER_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QElapsedTimer>
#include <QSet>

class QKeyEvent;
class QGraphicsColorizeEffect;

class Player : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit Player(QGraphicsItem *parent = nullptr);

    void handleKeyPress(QKeyEvent *event);
    void handleKeyRelease(QKeyEvent *event);
    void setMovingLeft(bool on);
    void setMovingRight(bool on);
    void setMovingUp(bool on);
    void setMovingDown(bool on);
    void setFiring(bool on);
    void setMissileWanted(bool on);
    void addMissileAmmo(int count);
    void setTargetPos(const QPointF &scenePos);
    void clearTarget();
    void setAnalogMove(qreal nx, qreal ny);
    void setAutoFire(bool on);

    void tick();
    void fire();
    void fireMissile();
    void setRapidFire(bool enabled);
    void setShielded(bool enabled);
    void setSpreadShot(bool enabled);
    void setSpeedBoost(bool enabled);
    void setPlasma(bool enabled);
    void setNova(bool enabled);
    void setOverdrive(bool enabled);
    bool hasShield() const;
    bool hasSpreadShot() const;
    bool hasRapidFire() const { return rapidFire; }
    int gunPower() const { return (nova || overdrive) ? 2 : (plasma ? 1 : 0); }
    int shotDamage() const { return overdrive ? 4 : (nova ? 3 : (plasma ? 2 : 1)); }
    bool isShooting() const { return firing || autoFire; }
    bool hasOverdrive() const { return overdrive; }
    // Public so escorts can mirror the host exactly instead of keeping their own
    // copy of the numbers, which had already drifted out of step.
    int fireCooldownMs() const;
    int missileAmmo() const { return missiles; }
    bool missileReady() const { return missiles > 0; }
    void resetState();
    void nudgeRecoil();
    void clampToScene();

private:
    void spawnMuzzleFlash();
    void updateThruster();
    void refreshGunLook();

    QSet<int> pressedKeys;
    bool moveLeft = false;
    bool moveRight = false;
    bool moveUp = false;
    bool moveDown = false;
    bool firing = false;
    bool missileWanted = false;
    bool rapidFire = false;
    bool shielded = false;
    bool spreadShot = false;
    bool speedBoost = false;
    bool plasma = false;
    bool nova = false;
    bool overdrive = false;
    bool followTarget = false;
    bool autoFire = false;
    QPointF targetPos;
    qreal analogX = 0;
    qreal analogY = 0;
    QElapsedTimer shotClock;
    int missiles = 6;
    int missileGapMs = 0;
    QGraphicsPixmapItem *shieldSprite = nullptr;
    QGraphicsPixmapItem *thruster = nullptr;
    QGraphicsPixmapItem *boostSprite = nullptr;
    QGraphicsPixmapItem *boostFlame = nullptr;
    QGraphicsPixmapItem *gunGlow = nullptr;
    QPixmap flameA;
    QPixmap flameB;
    int recoilTicks = 0;
    int flameTicks = 0;
    int shieldPulse = 0;
    qreal tilt = 0;
    qreal speed = 8.0;
};

class PlayerClone : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit PlayerClone(qreal side, QGraphicsItem *parent = nullptr);
    bool tick(Player *host, bool pinned);
    qreal flank() const { return side; }
    bool canTakeHit() const;
    int remainMs() const { return remain; }
    void refreshAssist();

private:
    void tryFire(Player *host);
    void syncLaser(Player *host);

    qreal side = 1;
    qreal phase = 0;
    int remain = 0;
    int shownPower = -1;
    QElapsedTimer shotClock;
    QElapsedTimer spawnClock;
    QGraphicsPixmapItem *gunGlow = nullptr;
    QGraphicsColorizeEffect *bodyTint = nullptr;
};

#endif
