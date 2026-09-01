#ifndef EXPLOSION_H
#define EXPLOSION_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class Explosion : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit Explosion(qreal scale = 1.0, QGraphicsItem *parent = nullptr);

private slots:
    void animate();

private:
    QTimer *timer = nullptr;
    int ticks = 0;
};

#endif
