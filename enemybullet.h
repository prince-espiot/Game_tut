#ifndef ENEMYBULLET_H
#define ENEMYBULLET_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class EnemyBullet : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit EnemyBullet(qreal vx = 0, qreal vy = 8, QGraphicsItem *parent = nullptr);

public slots:
    void move();

private:
    QTimer *timer = nullptr;
    qreal vx;
    qreal vy;
};

#endif
