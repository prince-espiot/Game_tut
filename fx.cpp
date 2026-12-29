#include "fx.h"
#include "game.h"
#include "constants.h"

#include <QTimer>
#include <QPainter>
#include <QFont>
#include <QRandomGenerator>
#include <QGraphicsScene>
#include <QRadialGradient>
#include <QtMath>

namespace {
bool paused()
{
    return Game::instance() && Game::instance()->isPaused();
}

void selfDestruct(QGraphicsItem *item)
{
    retireItem(item);
}

// Each effect keeps the cadence it was tuned at; the clock now feeds it scaled
// time instead of each effect owning a QTimer on this period.
constexpr int SparkStepMs = 40;
constexpr int AfterimageStepMs = 30;
}

FxClock &FxClock::instance()
{
    static FxClock clock;
    return clock;
}

FxClock::FxClock(QObject *parent)
    : QObject(parent)
{
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &FxClock::tick);
    timer->start(GameConst::TickMs);
}

void FxClock::add(QObject *owner, FxItem *fx)
{
    if (owner && fx)
        entries.push_back(Entry{QPointer<QObject>(owner), fx});
}

void FxClock::tick()
{
    Game *game = Game::instance();
    if (game && game->isPaused())
        return;

    const qreal scale = game ? game->timeScale() : 1.0;
    const int dtMs = qMax(1, qRound(GameConst::TickMs * scale));

    // Walk backwards by index: an effect may retire itself or spawn new effects
    // inside advanceFx. Appends land past the cursor and wait for the next tick,
    // and re-indexing every iteration keeps a reallocation harmless.
    for (qsizetype i = entries.size() - 1; i >= 0; --i) {
        if (!entries[i].guard) {
            entries.removeAt(i);
            continue;
        }
        entries[i].fx->advanceFx(dtMs);
    }
}

FloatingText::FloatingText(const QString &text, const QColor &color, QGraphicsItem *parent)
    : QGraphicsTextItem(parent)
{
    setPlainText(text);
    setDefaultTextColor(color);
    setFont(uiFont(16, QFont::Bold));
    addReadableShadow(this, 8);
    setZValue(20);
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QPainterPath FloatingText::shape() const
{
    return QPainterPath();
}

void FloatingText::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= GameConst::TickMs) {
        accMs -= GameConst::TickMs;
        setPos(x(), y() - 1.7);
        setOpacity(opacity() - 0.028);
        if (opacity() <= 0.05) {
            selfDestruct(this);
            return;
        }
    }
}

HitSpark::HitSpark(QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/fire00.png"), 22, 22));
    setOffset(-11, -11);
    setZValue(9);
    setRotation(QRandomGenerator::global()->bounded(360));
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QPainterPath HitSpark::shape() const
{
    return QPainterPath();
}

void HitSpark::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    AdditiveBlend blend(painter);
    QGraphicsPixmapItem::paint(painter, option, widget);
}

void HitSpark::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= SparkStepMs) {
        accMs -= SparkStepMs;
        ++frame;
        if (frame == 2)
            setPixmap(scaledPixmap(QStringLiteral(":/studio/fire16.png"), 18, 18));
        setOffset(-boundingRect().width() / 2, -boundingRect().height() / 2);
        setOpacity(1.0 - frame * 0.22);
        setScale(1.0 + frame * 0.12);
        if (frame >= 5) {
            selfDestruct(this);
            return;
        }
    }
}

Shockwave::Shockwave(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    setZValue(12);
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QRectF Shockwave::boundingRect() const
{
    // Track the ring instead of always claiming 840x840, so viewport updates
    // stay proportional to what the wave actually covers.
    const qreal r = radius + 4;
    return QRectF(-r, -r, 2 * r, 2 * r);
}

QPainterPath Shockwave::shape() const
{
    return QPainterPath();
}

void Shockwave::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    AdditiveBlend blend(painter);
    painter->setRenderHint(QPainter::Antialiasing);
    QColor ring(255, 255, 255, qRound(opacity * 220));
    painter->setPen(QPen(ring, 5));
    painter->setBrush(QColor(255, 255, 255, qRound(opacity * 28)));
    painter->drawEllipse(QPointF(0, 0), radius, radius);
}

void Shockwave::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= GameConst::TickMs) {
        accMs -= GameConst::TickMs;
        prepareGeometryChange();
        radius += 26;
        opacity -= 0.055;
        if (opacity <= 0.04 || radius > 460) {
            selfDestruct(this);
            return;
        }
    }
    update();
}

DebrisBit::DebrisBit(const QPointF &velocity, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), vel(velocity)
{
    bindRetireObject(this, this);
    const int size = 10 + QRandomGenerator::global()->bounded(10);
    setPixmap(scaledPixmap(QStringLiteral(":/studio/meteor_tiny.png"), size, size));
    setOffset(-size / 2.0, -size / 2.0);
    setZValue(7);
    setTransformOriginPoint(0, 0);
    spin = (QRandomGenerator::global()->bounded(16) - 8) * 0.6;
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QPainterPath DebrisBit::shape() const
{
    return QPainterPath();
}

void DebrisBit::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= GameConst::TickMs) {
        accMs -= GameConst::TickMs;
        vel.ry() += 0.18;
        setPos(pos() + vel);
        setRotation(rotation() + spin);
        life -= 0.02;
        setOpacity(qMax(0.0, life));
        if (life <= 0 || y() > GameConst::SceneHeight + 40) {
            selfDestruct(this);
            return;
        }
    }
}

Afterimage::Afterimage(const QPixmap &pix, qreal rotation, const QPointF &origin, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    bindRetireObject(this, this);
    setPixmap(pix);
    setTransformOriginPoint(origin);
    setRotation(rotation);
    setZValue(4);
    setOpacity(0.42);
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QPainterPath Afterimage::shape() const
{
    return QPainterPath();
}

void Afterimage::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    AdditiveBlend blend(painter);
    QGraphicsPixmapItem::paint(painter, option, widget);
}

void Afterimage::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= AfterimageStepMs) {
        accMs -= AfterimageStepMs;
        setOpacity(opacity() - 0.07);
        if (opacity() <= 0.05) {
            selfDestruct(this);
            return;
        }
    }
}

GlowFlash::GlowFlash(qreal radius, const QColor &tint, QGraphicsItem *parent)
    : QGraphicsObject(parent), radius(radius), tint(tint)
{
    setZValue(10);
    setAcceptedMouseButtons(Qt::NoButton);
    FxClock::instance().add(this, this);
}

QRectF GlowFlash::boundingRect() const
{
    // Covers the widest the halo ever grows to, so the rect never has to change.
    const qreal r = radius * 1.3;
    return QRectF(-r, -r, 2 * r, 2 * r);
}

QPainterPath GlowFlash::shape() const
{
    return QPainterPath();
}

void GlowFlash::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    AdditiveBlend blend(painter);
    // No antialiasing hint on purpose: the gradient already fades to zero alpha
    // at the rim, so there is no visible edge to smooth, and setting the hint
    // here would leak to later items under DontSavePainterState.
    const qreal r = radius * (0.85 + 0.4 * (1.0 - life));
    const int a = qRound(150 * life * life);
    QRadialGradient g(QPointF(0, 0), r);
    g.setColorAt(0.0, QColor(tint.red(), tint.green(), tint.blue(), a));
    g.setColorAt(0.45, QColor(tint.red(), tint.green(), tint.blue(), a / 3));
    g.setColorAt(1.0, QColor(tint.red(), tint.green(), tint.blue(), 0));
    painter->setPen(Qt::NoPen);
    painter->setBrush(g);
    painter->drawEllipse(QPointF(0, 0), r, r);
}

void GlowFlash::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= GameConst::TickMs) {
        accMs -= GameConst::TickMs;
        life -= 0.075;
        if (life <= 0.02) {
            selfDestruct(this);
            return;
        }
    }
    update();
}

AtmosphereOverlay::AtmosphereOverlay(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    viewW = GameConst::SceneWidth;
    viewH = GameConst::SceneHeight;
    setZValue(28);
    setAcceptedMouseButtons(Qt::NoButton);
}

QRectF AtmosphereOverlay::boundingRect() const
{
    return QRectF(0, 0, viewW, viewH);   // cached; see relayout()
}

QPainterPath AtmosphereOverlay::shape() const
{
    return QPainterPath();
}

void AtmosphereOverlay::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    const QRectF r = boundingRect();
    if (slowMo) {
        QRadialGradient g(r.center(), r.height() * 0.74);
        g.setColorAt(0.0, QColor(50, 120, 200, 28));
        g.setColorAt(0.62, QColor(20, 40, 90, 70));
        g.setColorAt(1.0, QColor(0, 4, 18, 170));
        painter->fillRect(r, g);
    }
    if (doubleScore)
        painter->fillRect(r, QColor(255, 200, 60, 28));
    if (warning) {
        const int a = 36 + qRound(42 * (0.5 + 0.5 * qSin(warningPhase)));
        painter->fillRect(r, QColor(180, 20, 20, a));
    }
    if (pickupMs > 0)
        painter->fillRect(r, QColor(pickupColor.red(), pickupColor.green(), pickupColor.blue(),
                                    qMin(90, pickupMs / 4)));
    if (wipeMs > 0) {
        const int a = qBound(0, wipeMs / 3, 140);
        painter->fillRect(r, QColor(wipeColor.red(), wipeColor.green(), wipeColor.blue(), a));
    }
}

void AtmosphereOverlay::setSlowMo(bool on)
{
    if (slowMo == on)
        return;
    slowMo = on;
    update();
}

void AtmosphereOverlay::setDoubleScore(bool on)
{
    if (doubleScore == on)
        return;
    doubleScore = on;
    update();
}

void AtmosphereOverlay::setWarning(bool on)
{
    warning = on;
    if (!on)
        warningPhase = 0;
    update();
}

void AtmosphereOverlay::pulsePickup(const QColor &color)
{
    pickupColor = color;
    pickupMs = 420;
    update();
}

void AtmosphereOverlay::pulseWipe(const QColor &color)
{
    wipeColor = color;
    wipeMs = 520;
    update();
}

void AtmosphereOverlay::relayout()
{
    prepareGeometryChange();
    viewW = GameConst::SceneWidth;
    viewH = GameConst::SceneHeight;
    update();
}

void AtmosphereOverlay::tick()
{
    if (paused())
        return;
    bool dirty = false;
    if (warning) {
        warningPhase += 0.22;
        dirty = true;
    }
    if (pickupMs > 0) {
        pickupMs -= GameConst::TickMs;
        dirty = true;
    }
    if (wipeMs > 0) {
        wipeMs -= GameConst::TickMs;
        dirty = true;
    }
    if (dirty)
        update();
}
