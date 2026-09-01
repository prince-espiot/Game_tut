#include "hud.h"
#include "constants.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>

Hud::Hud(QGraphicsItem *parent)
    : QGraphicsObject(parent)
{
    setZValue(100);
    scoreText = new QGraphicsTextItem(this);
    scoreText->setDefaultTextColor(Qt::green);
    scoreText->setFont(QFont(QStringLiteral("Arial"), 16, QFont::Bold));
    scoreText->setPos(6, 2);

    waveText = new QGraphicsTextItem(this);
    waveText->setDefaultTextColor(QColor(255, 220, 90));
    waveText->setFont(QFont(QStringLiteral("Arial"), 14, QFont::Bold));
    waveText->setPos(GameConst::SceneWidth - 130, 2);

    statusText = new QGraphicsTextItem(this);
    statusText->setDefaultTextColor(QColor(140, 220, 255));
    statusText->setFont(QFont(QStringLiteral("Arial"), 12, QFont::Bold));
    statusText->setPos(6, 56);

    rebuildHearts();
    reset();
}

QRectF Hud::boundingRect() const
{
    return QRectF(0, 0, GameConst::SceneWidth, 80);
}

QPainterPath Hud::shape() const
{
    return QPainterPath();
}

void Hud::setScore(int score)
{
    scoreText->setPlainText(QStringLiteral("Score: %1").arg(score));
}

void Hud::setWave(int wave)
{
    waveText->setPlainText(QStringLiteral("Wave %1").arg(wave));
}

void Hud::setHealth(int health)
{
    currentHealth = qBound(0, health, maxHealth);
    for (int i = 0; i < hearts.size(); ++i)
        hearts[i]->setVisible(i < currentHealth);
}

void Hud::addHealth()
{
    setHealth(currentHealth + 1);
}

void Hud::setStatus(const QString &text)
{
    statusText->setPlainText(text);
}

void Hud::reset()
{
    currentHealth = maxHealth;
    setScore(0);
    setWave(1);
    setStatus(QString());
    setHealth(maxHealth);
}

void Hud::rebuildHearts()
{
    qDeleteAll(hearts);
    hearts.clear();
    const QPixmap image = scaledPixmap(QStringLiteral(":/images/Resources/red_hearts.png"), 28, 28);
    for (int i = 0; i < maxHealth; ++i) {
        auto *heart = new QGraphicsPixmapItem(image, this);
        heart->setPos(6 + i * 32, 28);
        hearts.push_back(heart);
    }
}
