#ifndef HUD_H
#define HUD_H

#include <QGraphicsObject>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QPainterPath>
#include <QList>

class Hud : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit Hud(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override {}

    void setScore(int score);
    void setWave(int wave);
    void setHealth(int health);
    void addHealth();
    int health() const { return currentHealth; }
    void setStatus(const QString &text);
    void reset();

private:
    void rebuildHearts();

    QGraphicsTextItem *scoreText = nullptr;
    QGraphicsTextItem *waveText = nullptr;
    QGraphicsTextItem *statusText = nullptr;
    QList<QGraphicsPixmapItem *> hearts;
    int currentHealth = 5;
    int maxHealth = 5;
};

#endif
