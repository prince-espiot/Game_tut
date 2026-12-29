#ifndef HUD_H
#define HUD_H

#include <QGraphicsObject>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QPainterPath>
#include <QList>
#include <QVector>

class Hud : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit Hud(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void setScore(int score);
    void setLevel(int level, int points = 0, int needed = 0);
    void setHealth(int health);
    void addHealth();
    int health() const { return currentHealth; }
    void setMissiles(int count);
    int missiles() const { return currentMissiles; }
    void setStatus(const QString &text);
    void setCombo(int combo);
    void setOverdrive(int charge, int max, bool active);
    void setBest(int score);
    void reset();
    void relayout();
    // Distance (scene units) the HUD is pushed down to clear a notch / Dynamic Island.
    void setSafeTop(qreal sceneUnits);

private slots:
    void tickVisuals();

private:
    void rebuildHearts();
    void rebuildMissiles();

    QGraphicsTextItem *scoreText = nullptr;
    QGraphicsTextItem *bestText = nullptr;
    QGraphicsTextItem *comboText = nullptr;
    QGraphicsTextItem *waveText = nullptr;
    QGraphicsTextItem *statusText = nullptr;
    QGraphicsTextItem *missileCountText = nullptr;
    QGraphicsTextItem *odText = nullptr;
    QList<QGraphicsPixmapItem *> hearts;
    QList<QGraphicsPixmapItem *> missileIcons;
    QVector<qreal> heartScale;
    QVector<qreal> heartTarget;
    QVector<qreal> missileScale;
    QVector<qreal> missileTarget;
    int currentHealth = 5;
    int maxHealth = 5;
    int currentMissiles = 0;
    int maxMissiles = 18;
    int targetScore = 0;
    int shownScore = 0;
    int level = 1;
    int levelPoints = 0;
    int levelNeeded = 10;
    int comboCount = 0;
    int bestScore = 0;
    qreal viewW = 0;
    qreal safeTop = 0;
    qreal barFill = 0;
    int odCharge = 0;
    int odMax = 100;
    bool odActive = false;
    qreal odFill = 0;
    qreal odPulse = 0;
};

#endif
