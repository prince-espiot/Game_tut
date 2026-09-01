#include "scrollingbackground.h"
#include "constants.h"
#include "game.h"

#include <QPainter>
#include <QPainterPath>
#include <QTimer>

ScrollingBackground::ScrollingBackground(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    pixmap = QPixmap(QStringLiteral(":/images/Resources/backgroundresized.png"))
                 .scaled(GameConst::SceneWidth, GameConst::SceneHeight,
                         Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    setZValue(-10);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ScrollingBackground::tick);
    timer->start(GameConst::TickMs);
}

QRectF ScrollingBackground::boundingRect() const
{
    return QRectF(0, 0, GameConst::SceneWidth, GameConst::SceneHeight);
}

QPainterPath ScrollingBackground::shape() const
{
    return QPainterPath();
}

void ScrollingBackground::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    painter->drawPixmap(0, qRound(offset), pixmap);
    painter->drawPixmap(0, qRound(offset) - qRound(GameConst::SceneHeight), pixmap);
}

void ScrollingBackground::setScrollSpeed(qreal value)
{
    speed = value;
}

void ScrollingBackground::tick()
{
    if (Game::instance() && Game::instance()->isPaused())
        return;
    offset += speed;
    if (offset >= GameConst::SceneHeight)
        offset -= GameConst::SceneHeight;
    update();
}
