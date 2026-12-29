#ifndef MISSILE_H
#define MISSILE_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QPainterPath>
#include <QPointer>
#include "constants.h"

class QTimer;
class Enemy;

class Missile : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit Missile(QGraphicsItem *parent = nullptr);
    QPainterPath shape() const override;

public slots:
    void move();

private:
    void acquireTarget();
    void detonate();
    void spawnTrail();

    QTimer *timer = nullptr;
    QPointer<Enemy> target;
    qreal vx = 0;
    qreal vy = -GameConst::MissileSpeed;
    int lifeMs = 3200;
    int trailTick = 0;
    int retargetMs = 0;
    bool detonating = false;
};

#endif
