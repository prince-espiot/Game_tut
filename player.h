#ifndef PLAYER_H
#define PLAYER_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QElapsedTimer>
#include <QSet>

class QKeyEvent;
class QGraphicsEllipseItem;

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
    void setTargetPos(const QPointF &scenePos);
    void clearTarget();

    void tick();
    void fire();
    void setRapidFire(bool enabled);
    void setShielded(bool enabled);
    bool hasShield() const;
    void resetState();
    void nudgeRecoil();

private:
    void clampToScene();
    void spawnMuzzleFlash();
    int fireCooldownMs() const;

    QSet<int> pressedKeys;
    bool moveLeft = false;
    bool moveRight = false;
    bool moveUp = false;
    bool moveDown = false;
    bool firing = false;
    bool rapidFire = false;
    bool shielded = false;
    bool followTarget = false;
    QPointF targetPos;
    QElapsedTimer shotClock;
    QGraphicsEllipseItem *shieldRing = nullptr;
    int recoilTicks = 0;
    qreal speed = 8.0;
};

#endif
