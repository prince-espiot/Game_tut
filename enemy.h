#ifndef ENEMY_H
#define ENEMY_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QColor>

class QTimer;
class QGraphicsObject;

class Enemy : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    enum class Type { Normal, Fast, Tank, Ufo, Boss, Gold, Jammer, Cloak, Repairer, Ace };

    explicit Enemy(Type type, QGraphicsItem *parent = nullptr);
    Type enemyType() const { return type; }
    bool isBoss() const { return type == Type::Boss; }
    bool isAce() const { return type == Type::Ace; }
    bool isGold() const { return type == Type::Gold; }
    bool isJammer() const { return type == Type::Jammer; }
    bool isRepairer() const { return type == Type::Repairer; }
    int scoreValue() const { return points; }
    bool takeDamage(int amount = 1);
    void heal(int amount);
    void setSpawnPos(qreal nx, qreal ny);
    int hitPoints() const { return hp; }
    int maxHitPoints() const { return maxHp; }
    qreal jamRadius() const { return type == Type::Jammer ? 54.0 : 0.0; }

public slots:
    void move();
    void fire();

private:
    void setupSprite();
    void applyDifficulty();
    void applyLook();
    void flashHit();
    void seekPlayer();
    void weaveAdvance();
    void clampToScene(bool allowOffTop, bool allowOffBottom = false);
    void attachExtras();
    void tickSpecial();
    bool canOpenFire() const;
    bool slipOffBottom();

    Type type;
    QTimer *moveTimer = nullptr;
    QTimer *fireTimer = nullptr;
    int hp = 1;
    int maxHp = 1;
    int points = 1;
    int lifeMs = 0;
    int onScreenMs = 0;
    int specialTicks = 0;
    qreal speedY = 4;
    qreal speedX = 0;
    qreal hdir = 1;
    qreal baseX = 0;
    qreal weavePhase = 0;
    bool entered = false;
    QColor tint = Qt::transparent;
    qreal tintStrength = 0;
    QGraphicsObject *hpBar = nullptr;
};

#endif
