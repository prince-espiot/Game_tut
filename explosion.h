#ifndef EXPLOSION_H
#define EXPLOSION_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QVector>
#include <QPixmap>

#include "fx.h"

class QTimer;

class Explosion : public QObject, public QGraphicsPixmapItem, public FxItem
{
    Q_OBJECT
public:
    explicit Explosion(qreal scale = 1.0, QGraphicsItem *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void advanceFx(int dtMs) override;

private:
    QVector<QPixmap> frames;
    int accMs = 0;
    int frame = 0;
    qreal baseScale = 1.0;
};

#endif
