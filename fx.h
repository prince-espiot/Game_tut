#ifndef FX_H
#define FX_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QGraphicsObject>
#include <QPainterPath>
#include <QPixmap>
#include <QColor>
#include <QPointF>
#include <QPainter>
#include <QPointer>
#include <QList>

#include "constants.h"

class QTimer;

// One clock for every visual effect.
//
// Each effect used to own a QTimer on its own period (16, 30, 40, 50ms), so
// effects beat against the 16ms world clock instead of advancing with it, and
// - because nothing in this file consulted Game::timeScale() - explosions,
// debris and sparks kept running at full speed while SlowMo slowed the world
// around them. Routing everything through one scaled clock fixes both.
class FxItem
{
public:
    virtual ~FxItem() = default;
    virtual void advanceFx(int dtMs) = 0;
};

class FxClock : public QObject
{
    Q_OBJECT
public:
    static FxClock &instance();
    void add(QObject *owner, FxItem *fx);

private slots:
    void tick();

private:
    explicit FxClock(QObject *parent = nullptr);

    struct Entry {
        QPointer<QObject> guard;   // nulls itself when the effect is destroyed
        FxItem *fx = nullptr;
    };

    QList<Entry> entries;
    QTimer *timer = nullptr;
};

class FloatingText : public QGraphicsTextItem, public FxItem
{
    Q_OBJECT
public:
    FloatingText(const QString &text, const QColor &color, QGraphicsItem *parent = nullptr);
    QPainterPath shape() const override;
    void advanceFx(int dtMs) override;

private:
    int accMs = 0;
};

class HitSpark : public QObject, public QGraphicsPixmapItem, public FxItem
{
    Q_OBJECT
public:
    explicit HitSpark(QGraphicsItem *parent = nullptr);
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void advanceFx(int dtMs) override;

private:
    int accMs = 0;
    int frame = 0;
};

class Shockwave : public QGraphicsObject, public FxItem
{
    Q_OBJECT
public:
    explicit Shockwave(QGraphicsItem *parent = nullptr);
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void advanceFx(int dtMs) override;

private:
    int accMs = 0;
    qreal radius = 12;
    qreal opacity = 0.85;
};

class DebrisBit : public QObject, public QGraphicsPixmapItem, public FxItem
{
    Q_OBJECT
public:
    DebrisBit(const QPointF &velocity, QGraphicsItem *parent = nullptr);
    QPainterPath shape() const override;
    void advanceFx(int dtMs) override;

private:
    int accMs = 0;
    QPointF vel;
    qreal spin = 0;
    qreal life = 1.0;
};

class Afterimage : public QObject, public QGraphicsPixmapItem, public FxItem
{
    Q_OBJECT
public:
    Afterimage(const QPixmap &pix, qreal rotation, const QPointF &origin, QGraphicsItem *parent = nullptr);
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void advanceFx(int dtMs) override;

private:
    int accMs = 0;
};

// Light spilling past a blast. A real screen-space bloom would need an FBO pass
// over the whole viewport; this gets the same read for one additive gradient per
// explosion, and owns its own geometry so it cannot disturb the sprite it sits
// under.
class GlowFlash : public QGraphicsObject, public FxItem
{
    Q_OBJECT
public:
    explicit GlowFlash(qreal radius, const QColor &tint, QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    void advanceFx(int dtMs) override;

private:
    qreal radius = 40;
    qreal life = 1.0;
    QColor tint;
    int accMs = 0;
};

class AtmosphereOverlay : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit AtmosphereOverlay(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void setSlowMo(bool on);
    void setDoubleScore(bool on);
    void setWarning(bool on);
    void pulsePickup(const QColor &color);
    void pulseWipe(const QColor &color);
    void relayout();
    void tick();

private:
    qreal viewW = 0;
    qreal viewH = 0;
    bool slowMo = false;
    bool doubleScore = false;
    bool warning = false;
    qreal warningPhase = 0;
    QColor pickupColor = Qt::transparent;
    int pickupMs = 0;
    QColor wipeColor = Qt::transparent;
    int wipeMs = 0;
};

// A decoration that emits light: thruster flames, gun glow, muzzle flash.
class AdditiveSprite : public QGraphicsPixmapItem
{
public:
    explicit AdditiveSprite(const QPixmap &pix, QGraphicsItem *parent = nullptr)
        : QGraphicsPixmapItem(pix, parent)
    {
        setAcceptedMouseButtons(Qt::NoButton);
    }
    QPainterPath shape() const override { return QPainterPath(); }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override
    {
        AdditiveBlend blend(painter);
        QGraphicsPixmapItem::paint(painter, option, widget);
    }
};

class DecorSprite : public QGraphicsPixmapItem
{
public:
    explicit DecorSprite(const QPixmap &pix, QGraphicsItem *parent = nullptr)
        : QGraphicsPixmapItem(pix, parent)
    {
        setAcceptedMouseButtons(Qt::NoButton);
    }
    QPainterPath shape() const override { return QPainterPath(); }
};

#endif
