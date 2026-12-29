#ifndef POWERUP_H
#define POWERUP_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QTimer;

class PowerUp : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    enum class Kind { Health, RapidFire, Shield, SpreadShot, SpeedBoost, SlowMo, DoubleScore, Bomb, Clone, Plasma, Nova, Missile };

    explicit PowerUp(Kind kind, QGraphicsItem *parent = nullptr);
    Kind kind() const { return m_kind; }

public slots:
    void move();

private:
    Kind m_kind;
    QTimer *timer = nullptr;
    qreal phase = 0;
    bool collected = false;
};

#endif
