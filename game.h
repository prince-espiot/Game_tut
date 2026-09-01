#ifndef GAME_H
#define GAME_H

#include <QObject>
#include <QPointF>
#include <QElapsedTimer>
#include "powerup.h"

#include "enemy.h"

class QGraphicsScene;
class QGraphicsRectItem;
class QGraphicsItem;
class QGraphicsTextItem;
class QTimer;
class Player;
class Hud;
class ScrollingBackground;

class Game : public QObject
{
    Q_OBJECT
public:
    explicit Game(QObject *parent = nullptr);
    ~Game() override;

    static Game *instance();

    QGraphicsScene *scene() const { return m_scene; }
    Player *player() const { return m_player; }
    Hud *hud() const { return m_hud; }
    QGraphicsItem *world() const;

    bool isPaused() const { return paused; }
    bool isRunning() const { return running; }
    int score() const { return m_score; }
    int wave() const { return m_wave; }
    QPointF shakeOffset() const { return currentShake; }

    void start();
    void togglePause();
    void pause();
    void resume();
    void restart();
    void stop();

    void addScore(int points);
    void damagePlayer(int amount = 1);
    void onEnemyKilled(Enemy *enemy, const QPointF &pos);
    void applyPowerUp(PowerUp::Kind kind);
    void spawnExplosion(const QPointF &pos, qreal scale = 1.0);
    void shake(int intensity = 10);

signals:
    void pausedChanged(bool paused);
    void gameOver(int score);
    void shakeUpdated();

private slots:
    void tick();
    void spawnEnemy();

private:
    void createWorld();
    void clearWorldItems();
    void updateDifficulty();
    void spawnBoss();
    void spawnPowerUpAt(const QPointF &pos);
    Enemy::Type pickEnemyType() const;
    void showWaveBanner();
    void updateStatusText();
    void setPaused(bool on);

    static Game *s_instance;

    QGraphicsScene *m_scene = nullptr;
    QGraphicsItem *m_world = nullptr;
    QGraphicsRectItem *hitFlash = nullptr;
    Player *m_player = nullptr;
    Hud *m_hud = nullptr;
    ScrollingBackground *background = nullptr;
    QGraphicsTextItem *waveBanner = nullptr;
    QTimer *tickTimer = nullptr;
    QTimer *spawnTimer = nullptr;

    int m_score = 0;
    int m_wave = 1;
    int kills = 0;
    int spawnIntervalMs = 2000;
    bool paused = false;
    bool running = false;
    bool bossActive = false;
    bool pendingBoss = false;
    int shakeMs = 0;
    int shakeIntensity = 0;
    int hitFlashMs = 0;
    int rapidFireMs = 0;
    int shieldMs = 0;
    int bannerMs = 0;
    QPointF currentShake;
    QElapsedTimer invuln;
};

#endif
