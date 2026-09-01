#include "explosion.h"
#include "constants.h"
#include "game.h"

#include <QTimer>
#include <QGraphicsScene>

Explosion::Explosion(qreal scale, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent)
{
    setPixmap(scaledPixmap(QStringLiteral(":/images/Resources/pngfind.com-gun-fire-png-34703.png"),
                           qRound(70 * scale), qRound(70 * scale)));
    setOffset(-boundingRect().width() / 2, -boundingRect().height() / 2);
    setZValue(8);
    setOpacity(0.95);
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Explosion::animate);
    timer->start(GameConst::TickMs);
}

void Explosion::animate()
{
    if (Game::instance() && Game::instance()->isPaused())
        return;
    ++ticks;
    setScale(1.0 + ticks * 0.06);
    setOpacity(qMax(0.0, 0.95 - ticks * 0.07));
    if (ticks > 14) {
        if (scene())
            scene()->removeItem(this);
        delete this;
    }
}
