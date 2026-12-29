#ifndef SCROLLINGBACKGROUND_H
#define SCROLLINGBACKGROUND_H

#include <QGraphicsObject>
#include <QPixmap>
#include <QPainterPath>
#include <QColor>
#include <QVector>
#include <QPointF>

class QTimer;

class ScrollingBackground : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit ScrollingBackground(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;

private:
    qreal viewW = 0;
    qreal viewH = 0;

public:
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void setScrollSpeed(qreal speed);
    void setTheme(int level);
    void setAlert(bool on);
    void relayout();

public slots:
    void tick();

private:
    struct Star {
        QPointF pos;
        qreal speed = 1.0;
        qreal phase = 0;
        int kind = 0;
    };

    QPixmap nebula;
    QPixmap starField;
    QColor wash = Qt::transparent;
    QVector<QPixmap> starSprites;
    QVector<Star> stars;
    qreal offset = 0;
    qreal starOffset = 0;
    qreal speed = 2.0;
    bool alert = false;
    QTimer *timer = nullptr;
};

#endif
