#ifndef PLAYERBULLET_H
#define PLAYERBULLET_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class PlayerBullet : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit PlayerBullet(qreal vx = 0, bool wide = false, int damage = 1,
                          int power = 0, QGraphicsItem *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

public slots:
    void move();

private:
    QTimer *timer = nullptr;
    qreal vx = 0;
    int damage = 1;
    int pierce = 0;
};

#endif
