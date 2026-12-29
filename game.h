#ifndef GAME_H
#define GAME_H

#include <QObject>
#include <QPointF>
#include <QSize>
#include <QElapsedTimer>
#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>
#include "constants.h"
#include "powerup.h"

#include "enemy.h"

class QGraphicsScene;
class QGraphicsRectItem;
class QGraphicsItem;
class QGraphicsTextItem;
class QTimer;
class Player;
class PlayerClone;
class Hud;
class ScrollingBackground;
class AtmosphereOverlay;
class SupplyCrate;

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
    int level() const { return m_level; }
    bool enemiesSeekPlayer() const { return m_level >= 2; }
    bool enemiesWeave() const { return m_level >= 3; }
    // Hit-stop wins over slow-mo: it is a hard freeze, not a slowdown.
    // Gameplay time scale: hit-stop / slow-mo, multiplied by how long the last frame really took
    // relative to the 16 ms the per-tick speeds are tuned for. A late timer therefore moves things
    // further instead of slowing the whole game down.
    qreal timeScale() const { return (hitStopMs > 0 ? 0.0 : (slowMoMs > 0 ? 0.42 : 1.0)) * s_frameScale; }
    // Real time since the previous frame, as a multiple of GameConst::TickMs (smoothed, clamped).
    static qreal frameScale() { return s_frameScale; }
    // The same, in whole milliseconds, for countdowns that used to subtract a fixed TickMs.
    static int frameMs() { return s_frameMs; }
    int scoreMultiplier() const { return doubleScoreMs > 0 ? 2 : 1; }
    bool playerInvulnerable() const;
    bool isJammed(const QPointF &scenePos) const;
    QString runMedalsText() const;
    QPointF shakeOffset() const { return currentShake; }

    void adaptToViewport(const QSize &viewport);
    void setSafeAreaTop(qreal sceneUnits);
    void start();
    void togglePause();
    void pause();
    void resume();
    void restart();
    void stop();

    void addScore(int points);
    void addScoreAt(int points, const QPointF &pos);
    void damagePlayer(int amount = 1);
    void hitStop(int ms);
    void triggerOverdrive();
    bool overdriveReady() const;
    bool overdriveActive() const { return odMs > 0; }
    int overdriveCharge() const { return odCharge; }
    void destroyClone(PlayerClone *clone);
    int cloneCount() const { return int(clones.size()); }
    void onEnemyKilled(Enemy *enemy, const QPointF &pos);
    void onEnemyHit(const QPointF &pos);
    void onAceFled();
    void applyPowerUp(PowerUp::Kind kind);
    void openCrate(SupplyCrate *crate);
    void noteGraze(const QPointF &pos);
    void spawnExplosion(const QPointF &pos, qreal scale = 1.0);
    void spawnSpark(const QPointF &pos);
    void spawnAfterimage(Player *from);
    void detonateMissile(const QPointF &pos);
    void refreshStatus();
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
    void applyLevelSettings();
    void completeLevel();
    void beginNextLevel();
    void spawnBoss();
    void spawnMeteor();
    void spawnCrate();
    void spawnGoldShip();
    void spawnAce();
    void spawnElite(Enemy::Type type);
    void spawnPowerUpAt(const QPointF &pos);
    void spawnPowerUpKindAt(PowerUp::Kind kind, const QPointF &pos);
    void checkLevelProgress();
    void checkSetPieces();
    void beginMeteorStorm();
    void beginCorridor();
    void beginQuietElite();
    void tickSetPieces();
    void detonateBomb();
    void spawnClones();
    PlayerClone *sacrificeClone() const;
    int nextCloneRank(qreal dir) const;
    void clearClones();
    void tickClones();
    void beginBossWarning();
    bool leftoverEnemies() const;
    void beginDeathSequence();
    void spawnShockwave(const QPointF &pos);
    void spawnDebris(const QPointF &pos, int count);
    void spawnFloatingText(const QPointF &pos, const QString &text, const QColor &color);
    Enemy::Type pickEnemyType() const;
    void showBanner(const QString &text, const QColor &color = Qt::white, int ms = 1600);
    void updateStatusText();
    void updateAtmosphere();
    void setPaused(bool on);
    void noteKillCombo(const QPointF &pos);
    void addOverdrive(int amount);
    void breakCombo();
    void spawnWing(Enemy::Type type, qreal x, qreal y);
    void pinLoadout(PowerUp::Kind kind);
    void dropLoadout(PowerUp::Kind kind);
    bool loadoutHas(PowerUp::Kind kind) const;
    QString loadoutName(PowerUp::Kind kind) const;
    void tryUnlockMedal(const QString &id, const QString &label);
    void resetRunFlags();

    static Game *s_instance;

    QGraphicsScene *m_scene = nullptr;
    QGraphicsItem *m_world = nullptr;
    QGraphicsRectItem *hitFlash = nullptr;
    Player *m_player = nullptr;
    Hud *m_hud = nullptr;
    ScrollingBackground *background = nullptr;
    AtmosphereOverlay *atmosphere = nullptr;
    QGraphicsRectItem *bannerPlate = nullptr;
    QGraphicsTextItem *waveBanner = nullptr;
    QTimer *tickTimer = nullptr;
    QTimer *spawnTimer = nullptr;

    int m_score = 0;
    int m_level = 1;
    int kills = 0;
    int levelScore = 0;
    int scoreTarget = 10;
    int spawnIntervalMs = 2000;
    bool paused = false;
    static inline qreal s_frameScale = 1.0;
    static inline int s_frameMs = GameConst::TickMs;
    qreal frameMsSmoothed = GameConst::TickMs;
    qreal safeAreaTop = 0;
    bool running = false;
    bool bossActive = false;
    bool pendingBoss = false;
    bool pendingClear = false;
    bool levelingUp = false;
    bool dying = false;
    bool midBossActive = false;
    bool aceSpawned = false;
    bool stormDone = false;
    bool corridorDone = false;
    bool quietDone = false;
    bool tookHullDamage = false;
    bool dailyMedalGiven = false;
    bool applyingPowerUp = false;
    int deathMs = 0;
    int warningMs = 0;
    int bannerDuration = 1600;
    int shakeMs = 0;
    int shakeIntensity = 0;
    int hitFlashMs = 0;
    int rapidFireMs = 0;
    int shieldMs = 0;
    int spreadShotMs = 0;
    int speedBoostMs = 0;
    int slowMoMs = 0;
    int doubleScoreMs = 0;
    int plasmaMs = 0;
    int novaMs = 0;
    int stormMs = 0;
    int stormTick = 0;
    int quietMs = 0;
    int grazeCoolMs = 0;
    int hitStopMs = 0;
    int odCharge = 0;
    int odMs = 0;
    int goldDelayMs = 0;
    QList<PlayerClone *> clones;
    QList<PowerUp::Kind> loadout;
    QStringList runMedals;
    int combo = 0;
    int comboMs = 0;
    int bannerMs = 0;
    QPointF currentShake;
    QElapsedTimer invuln;
    QElapsedTimer frameClock;
    QElapsedTimer heartbeatClock;
    int framesThisSecond = 0;
};

#endif
