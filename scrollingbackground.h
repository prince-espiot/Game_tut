#ifndef SCROLLINGBACKGROUND_H
#define SCROLLINGBACKGROUND_H

#include <QGraphicsObject>
#include <QPixmap>
#include <QPainterPath>

class QTimer;

class ScrollingBackground : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit ScrollingBackground(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void setScrollSpeed(qreal speed);

public slots:
    void tick();

private:
    QPixmap pixmap;
    qreal offset = 0;
    qreal speed = 2.0;
    QTimer *timer = nullptr;
};

#endif
