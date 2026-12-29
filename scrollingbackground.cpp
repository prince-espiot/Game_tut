#include "scrollingbackground.h"
#include "constants.h"
#include "game.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QRandomGenerator>
#include <QtMath>

ScrollingBackground::ScrollingBackground(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    nebula = QPixmap(QStringLiteral(":/studio/bg_tile.png"));
    starField = QPixmap(QStringLiteral(":/studio/bg_stars.png"));
    starSprites = {
        QPixmap(QStringLiteral(":/studio/star1.png")),
        QPixmap(QStringLiteral(":/studio/star2.png")),
        QPixmap(QStringLiteral(":/studio/star3.png")),
    };

    const int starCount = isPhoneBuild() ? 28 : 42;
    for (int i = 0; i < starCount; ++i) {
        Star s;
        s.pos = QPointF(QRandomGenerator::global()->bounded(int(GameConst::SceneWidth)),
                        QRandomGenerator::global()->bounded(int(GameConst::SceneHeight)));
        s.speed = 0.6 + QRandomGenerator::global()->bounded(20) / 10.0;
        s.kind = QRandomGenerator::global()->bounded(int(starSprites.size()));
        s.phase = QRandomGenerator::global()->bounded(628) / 100.0;
        stars.push_back(s);
    }

    viewW = GameConst::SceneWidth;
    viewH = GameConst::SceneHeight;

    setZValue(-10);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ScrollingBackground::tick);
    timer->start(GameConst::TickMs);
}

QRectF ScrollingBackground::boundingRect() const
{
    // Cached rather than read from GameConst, whose values change before any
    // item has had a chance to call prepareGeometryChange().
    return QRectF(0, 0, viewW, viewH);
}

QPainterPath ScrollingBackground::shape() const
{
    return QPainterPath();
}

void ScrollingBackground::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    // The view runs with DontSavePainterState, so Qt will not restore painter
    // state between items: whatever we set here leaks onto every sprite drawn
    // after the background. Capture it and put it back before returning.
    const bool prevSmooth = painter->renderHints().testFlag(QPainter::SmoothPixmapTransform);
    // Tiles are blitted 1:1 at integer offsets; nearest sampling avoids seams.
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    const int tw = nebula.width();
    const int th = nebula.height();
    if (tw > 0 && th > 0) {
        const int y0 = -((qRound(offset)) % th);
        for (int y = y0; y < GameConst::SceneHeight; y += th) {
            for (int x = 0; x < GameConst::SceneWidth; x += tw)
                painter->drawPixmap(x, y, nebula);
        }
    }

    if (!isPhoneBuild()) {
        painter->setOpacity(0.55);
        const int sw = starField.width();
        const int sh = starField.height();
        if (sw > 0 && sh > 0) {
            const int y0 = -((qRound(starOffset)) % sh);
            for (int y = y0; y < GameConst::SceneHeight; y += sh) {
                for (int x = 0; x < GameConst::SceneWidth; x += sw)
                    painter->drawPixmap(x, y, starField);
            }
        }
        painter->setOpacity(1.0);
    }
    if (wash.alpha() > 0)
        painter->fillRect(boundingRect(), wash);
    if (alert)
        painter->fillRect(boundingRect(), QColor(120, 10, 20, 70));

    // Each star is drawn at its own twinkle scale, so unlike the tiles above it
    // genuinely needs filtering. Textured stars now run on phone too: the
    // per-star cost is a scaled blit, far cheaper than the extra full-screen
    // starField pass that phones still skip.
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    for (const Star &s : stars) {
        if (s.kind < 0 || s.kind >= starSprites.size())
            continue;
        painter->setOpacity(0.45 + 0.55 * (0.5 + 0.5 * qSin(s.phase)));
        const qreal scale = 0.75 + 0.35 * (0.5 + 0.5 * qSin(s.phase * 1.4));
        const QPixmap &pix = starSprites[s.kind];
        painter->drawPixmap(QRectF(s.pos.x(), s.pos.y(), pix.width() * scale, pix.height() * scale),
                            pix, pix.rect());
    }
    painter->setOpacity(1.0);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, prevSmooth);
}

void ScrollingBackground::setScrollSpeed(qreal value)
{
    speed = value;
}

void ScrollingBackground::setTheme(int level)
{
    switch (level) {
    case 2:
        nebula = QPixmap(QStringLiteral(":/studio/bg_level2.png"));
        wash = QColor(20, 80, 160, 40);
        break;
    case 3:
        nebula = QPixmap(QStringLiteral(":/studio/bg_level3.png"));
        wash = QColor(140, 20, 40, 70);
        break;
    default:
        nebula = QPixmap(QStringLiteral(":/studio/bg_tile.png"));
        wash = QColor(30, 10, 70, 35);
        break;
    }
    update();
}

void ScrollingBackground::setAlert(bool on)
{
    alert = on;
    update();
}

void ScrollingBackground::relayout()
{
    prepareGeometryChange();
    viewW = GameConst::SceneWidth;
    viewH = GameConst::SceneHeight;
    const int want = isPhoneBuild()
        ? 28
        : qBound(42, qRound(GameConst::SceneWidth * GameConst::SceneHeight / 11000.0), 96);
    while (stars.size() < want) {
        Star s;
        s.pos = QPointF(QRandomGenerator::global()->bounded(int(GameConst::SceneWidth)),
                        QRandomGenerator::global()->bounded(int(GameConst::SceneHeight)));
        s.speed = 0.6 + QRandomGenerator::global()->bounded(20) / 10.0;
        s.kind = QRandomGenerator::global()->bounded(int(starSprites.size()));
        s.phase = QRandomGenerator::global()->bounded(628) / 100.0;
        stars.push_back(s);
    }
    update();
}

void ScrollingBackground::tick()
{
    if (Game::instance() && Game::instance()->isPaused())
        return;
    const qreal scale = Game::instance() ? Game::instance()->timeScale() : 1.0;
    offset += speed * scale;
    starOffset += speed * 1.7 * scale;
    if (nebula.height() > 0 && offset >= nebula.height())
        offset -= nebula.height();
    if (starField.height() > 0 && starOffset >= starField.height())
        starOffset -= starField.height();

    for (Star &s : stars) {
        s.phase += 0.11 * scale;
        s.pos.ry() += (s.speed + speed * 0.35) * scale;
        if (s.pos.y() > GameConst::SceneHeight) {
            s.pos.setY(-12);
            s.pos.setX(QRandomGenerator::global()->bounded(int(GameConst::SceneWidth)));
        }
    }
    update();
}
