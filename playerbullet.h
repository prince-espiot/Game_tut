#ifndef PLAYERBULLET_H
#define PLAYERBULLET_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class PlayerBullet : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit PlayerBullet(QGraphicsItem *parent = nullptr);

public slots:
    void move();

private:
    QTimer *timer = nullptr;
};

#endif
