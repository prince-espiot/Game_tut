#include "explosion.h"
#include "constants.h"
#include "game.h"

#include <QTimer>
#include <QGraphicsScene>
#include <QPainter>

namespace {
constexpr int FrameStepMs = 50;

// scaledPixmap() caches, so repeat sizes cost nothing and - unlike the private
// QHash this used to keep - the total is bounded and evictable. That matters a
// lot on phones: six frames of a large blast at a 3x pixel ratio is megabytes,
// and holding one entry per distinct scale forever was enough to get the app
// killed for memory. Sizes are also snapped to 8px so near-identical blasts
// share an entry instead of each minting their own.
QVector<QPixmap> explosionFrames(int size)
{
    const QStringList names = {
        QStringLiteral(":/studio/fire14.png"),
        QStringLiteral(":/studio/fire15.png"),
        QStringLiteral(":/studio/fire16.png"),
        QStringLiteral(":/studio/fire17.png"),
        QStringLiteral(":/studio/fire18.png"),
        QStringLiteral(":/studio/fire19.png"),
    };
    QVector<QPixmap> built;
    built.reserve(names.size());
    for (const QString &path : names)
        built.push_back(scaledPixmap(path, size, size));
    return built;
}
}

Explosion::Explosion(qreal scale, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), baseScale(scale)
{
    bindRetireObject(this, this);
    const int wanted = qRound(72 * scale);
    frames = explosionFrames(qMax(8, ((wanted + 4) / 8) * 8));

    setPixmap(frames.first());
    setOffset(-boundingRect().width() / 2, -boundingRect().height() / 2);
    setZValue(8);
    FxClock::instance().add(this, this);
}

void Explosion::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    AdditiveBlend blend(painter);
    QGraphicsPixmapItem::paint(painter, option, widget);
}

void Explosion::advanceFx(int dtMs)
{
    accMs += dtMs;
    while (accMs >= FrameStepMs) {
        accMs -= FrameStepMs;
        ++frame;
        if (frame >= frames.size()) {
            retireItem(this);
            return;
        }
        setPixmap(frames[frame]);
        setOffset(-boundingRect().width() / 2, -boundingRect().height() / 2);
        // Hold full brightness through the flash, then fall away quickly. Fading
        // from frame 0 made the blast dimmest exactly when it should read hottest.
        setOpacity(frame <= 1 ? 1.0 : qMax(0.0, 1.0 - (frame - 1) * 0.22));
    }
}
