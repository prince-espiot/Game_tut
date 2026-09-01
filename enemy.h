#ifndef ENEMY_H
#define ENEMY_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class Enemy : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    enum class Type { Normal, Fast, Tank, Boss };

    explicit Enemy(Type type, QGraphicsItem *parent = nullptr);
    Type enemyType() const { return type; }
    bool isBoss() const { return type == Type::Boss; }
    int scoreValue() const { return points; }
    bool takeDamage(int amount = 1);

public slots:
    void move();
    void fire();

private:
    void setupSprite();
    void flashHit();

    Type type;
    QTimer *moveTimer = nullptr;
    QTimer *fireTimer = nullptr;
    int hp = 1;
    int maxHp = 1;
    int points = 1;
    qreal speedY = 4;
    qreal speedX = 0;
    qreal hdir = 1;
    bool entered = false;
};

#endif
