#ifndef METEOR_H
#define METEOR_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class Meteor : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit Meteor(QGraphicsItem *parent = nullptr);

public slots:
    void move();

private:
    QTimer *timer = nullptr;
    qreal speedY = 2.4;
    qreal spin = 2.0;
};

class SupplyCrate : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    explicit SupplyCrate(QGraphicsItem *parent = nullptr);

public slots:
    void move();

private:
    QTimer *timer = nullptr;
    qreal speedY = 2.6;
    qreal spin = 3.0;
};

#endif
