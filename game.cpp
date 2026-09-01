#include "game.h"
#include "player.h"
#include "hud.h"
#include "scrollingbackground.h"
#include "explosion.h"
#include "powerup.h"
#include "meteor.h"
#include "enemybullet.h"
#include "constants.h"
#include "audiomanager.h"
#include "fx.h"

#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QFont>
#include <QRandomGenerator>
#include <QPainterPath>
#include <QColor>
#include <QPen>
#include <QtMath>

namespace {
class WorldRoot : public QGraphicsItem
{
public:
    QRectF boundingRect() const override { return QRectF(); }
    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override {}
    QPainterPath shape() const override { return QPainterPath(); }
};
}

Game *Game::s_instance = nullptr;

Game::Game(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, GameConst::SceneWidth, GameConst::SceneHeight);
    m_scene->setBackgroundBrush(Qt::black);

    tickTimer = new QTimer(this);
    connect(tickTimer, &QTimer::timeout, this, &Game::tick);

    spawnTimer = new QTimer(this);
    connect(spawnTimer, &QTimer::timeout, this, &Game::spawnEnemy);

    createWorld();
}

Game::~Game()
{
    if (s_instance == this)
        s_instance = nullptr;
}

Game *Game::instance()
{
    return s_instance;
}

QGraphicsItem *Game::world() const
{
    return m_world;
}

void Game::createWorld()
{
    m_world = new WorldRoot();
    m_scene->addItem(m_world);

    background = new ScrollingBackground(m_world);

    m_player = new Player(m_world);
    m_player->setPos(GameConst::SceneWidth / 2 - 36, GameConst::SceneHeight - 110);

    m_hud = new Hud();
    m_scene->addItem(m_hud);

    hitFlash = new QGraphicsRectItem(0, 0, GameConst::SceneWidth, GameConst::SceneHeight);
    hitFlash->setBrush(QColor(255, 40, 40, 70));
    hitFlash->setPen(Qt::NoPen);
    hitFlash->setZValue(40);
    hitFlash->setVisible(false);
    hitFlash->setAcceptedMouseButtons(Qt::NoButton);
    m_scene->addItem(hitFlash);

    atmosphere = new AtmosphereOverlay();
    m_scene->addItem(atmosphere);

    bannerPlate = new QGraphicsRectItem();
    bannerPlate->setBrush(QColor(4, 8, 20, 210));
    bannerPlate->setPen(QPen(QColor(126, 203, 255, 200), 2));
    bannerPlate->setZValue(29);
    bannerPlate->setVisible(false);
    bannerPlate->setAcceptedMouseButtons(Qt::NoButton);
    m_scene->addItem(bannerPlate);

    waveBanner = new QGraphicsTextItem();
    waveBanner->setDefaultTextColor(Qt::white);
    waveBanner->setFont(uiFont(26, QFont::Bold));
    waveBanner->setZValue(30);
    waveBanner->setVisible(false);
    addReadableShadow(waveBanner, 16);
    m_scene->addItem(waveBanner);
}

void Game::start()
{
    running = true;
    paused = false;
    m_score = 0;
    m_level = 1;
    kills = 0;
    levelScore = 0;
    bossActive = false;
    pendingBoss = false;
    levelingUp = false;
    rapidFireMs = 0;
    shieldMs = 0;
    spreadShotMs = 0;
    speedBoostMs = 0;
    slowMoMs = 0;
    doubleScoreMs = 0;
    shakeMs = 0;
    dying = false;
    deathMs = 0;
    warningMs = 0;
    currentShake = QPointF();
    if (atmosphere) {
        atmosphere->setSlowMo(false);
        atmosphere->setDoubleScore(false);
        atmosphere->setWarning(false);
    }
    if (background)
        background->setAlert(false);
    m_hud->reset();
    m_player->resetState();
    m_player->setVisible(true);
    m_player->setOpacity(1.0);
    m_player->setPos(GameConst::SceneWidth / 2 - 36, GameConst::SceneHeight - 110);
    m_player->setFocus();
    applyLevelSettings();
    tickTimer->start(GameConst::TickMs);
    spawnTimer->start(spawnIntervalMs);
    AudioManager::instance().playMusic();
    showBanner(QStringLiteral("LEVEL 1\nOPEN SPACE"));
    emit pausedChanged(false);
}

void Game::togglePause()
{
    if (!running || dying)
        return;
    if (paused)
        resume();
    else
        pause();
}

void Game::setPaused(bool on)
{
    paused = on;
    emit pausedChanged(paused);
    emit shakeUpdated();
}

void Game::pause()
{
    if (!running || paused)
        return;
    setPaused(true);
    spawnTimer->stop();
}

void Game::resume()
{
    if (!running || !paused)
        return;
    setPaused(false);
    spawnTimer->start(spawnIntervalMs);
    if (m_player)
        m_player->setFocus();
}

void Game::restart()
{
    stop();
    clearWorldItems();
    m_player->resetState();
    start();
}

void Game::stop()
{
    running = false;
    paused = false;
    spawnTimer->stop();
    tickTimer->stop();
    currentShake = QPointF();
    emit shakeUpdated();
}

void Game::clearWorldItems()
{
    const QList<QGraphicsItem *> items = m_world->childItems();
    for (QGraphicsItem *item : items) {
        if (item == m_player || item == background)
            continue;
        delete item;
    }
}

void Game::addScore(int points)
{
    const int gained = points * scoreMultiplier();
    m_score += gained;
    m_hud->setScore(m_score);
    if (!running || levelingUp || dying)
        return;
    levelScore += gained;
    m_hud->setLevel(m_level, levelScore, scoreTarget);
    checkLevelProgress();
}

void Game::addScoreAt(int points, const QPointF &pos)
{
    const int gained = points * scoreMultiplier();
    addScore(points);
    const QColor color = scoreMultiplier() > 1 ? QColor(255, 220, 80) : QColor(220, 255, 230);
    spawnFloatingText(pos, QStringLiteral("+%1").arg(gained), color);
}

void Game::damagePlayer(int amount)
{
    if (!running || paused || dying)
        return;
    if (invuln.isValid() && invuln.elapsed() < 800)
        return;

    if (m_player->hasShield()) {
        m_player->setShielded(false);
        shieldMs = 0;
        invuln.restart();
        AudioManager::instance().playHit();
        updateStatusText();
        return;
    }

    invuln.restart();
    m_hud->setHealth(m_hud->health() - amount);
    AudioManager::instance().playHit();
    shake(12);
    hitFlashMs = 120;
    hitFlash->setVisible(true);

    if (m_hud->health() <= 0)
        beginDeathSequence();
}

void Game::onEnemyKilled(Enemy *enemy, const QPointF &pos)
{
    if (!enemy)
        return;
    const int value = enemy->scoreValue();
    const bool boss = enemy->isBoss();
    addScoreAt(value, pos);
    ++kills;
    spawnExplosion(pos, boss ? 2.2 : 1.0);
    if (boss)
        spawnShockwave(pos);
    AudioManager::instance().playExplosion(boss);

    if (boss) {
        bossActive = false;
        spawnPowerUpAt(pos);
        spawnPowerUpAt(pos + QPointF(36, 10));
        if (!levelingUp)
            completeLevel();
        return;
    }

    if (QRandomGenerator::global()->bounded(100) < 22)
        spawnPowerUpAt(pos);
}

void Game::applyPowerUp(PowerUp::Kind kind)
{
    QString label;
    QColor color(180, 220, 255);
    switch (kind) {
    case PowerUp::Kind::Health:
        AudioManager::instance().playPowerUp();
        m_hud->addHealth();
        label = QStringLiteral("+LIFE");
        color = QColor(120, 255, 140);
        break;
    case PowerUp::Kind::RapidFire:
        AudioManager::instance().playPowerUp();
        rapidFireMs = 8000;
        m_player->setRapidFire(true);
        label = QStringLiteral("RAPID");
        color = QColor(255, 170, 70);
        break;
    case PowerUp::Kind::Shield:
        shieldMs = 6000;
        m_player->setShielded(true);
        label = QStringLiteral("SHIELD");
        color = QColor(90, 210, 255);
        break;
    case PowerUp::Kind::SpreadShot:
        AudioManager::instance().playPowerUp();
        spreadShotMs = 9000;
        m_player->setSpreadShot(true);
        label = QStringLiteral("SPREAD");
        color = QColor(210, 140, 255);
        break;
    case PowerUp::Kind::SpeedBoost:
        AudioManager::instance().playPowerUp();
        speedBoostMs = 8000;
        m_player->setSpeedBoost(true);
        label = QStringLiteral("BOOST");
        color = QColor(255, 240, 90);
        break;
    case PowerUp::Kind::SlowMo:
        AudioManager::instance().playPowerUp();
        slowMoMs = 6000;
        label = QStringLiteral("SLOW-MO");
        color = QColor(110, 180, 255);
        break;
    case PowerUp::Kind::DoubleScore:
        AudioManager::instance().playPowerUp();
        doubleScoreMs = 8000;
        label = QStringLiteral("x2");
        color = QColor(255, 210, 70);
        break;
    case PowerUp::Kind::Bomb:
        AudioManager::instance().playExplosion(true);
        detonateBomb();
        label = QStringLiteral("BOMB");
        color = QColor(255, 255, 255);
        break;
    }
    if (m_player) {
        spawnFloatingText(m_player->sceneBoundingRect().center() + QPointF(0, -28), label, color);
        spawnSpark(m_player->sceneBoundingRect().center());
    }
    if (atmosphere)
        atmosphere->pulsePickup(color);
    updateAtmosphere();
    updateStatusText();
}

void Game::spawnExplosion(const QPointF &pos, qreal scale)
{
    auto *boom = new Explosion(scale, m_world);
    boom->setPos(m_world->mapFromScene(pos));
    spawnDebris(pos, scale >= 2.0 ? 7 : (scale >= 0.9 ? 3 : 1));
}

void Game::onEnemyHit(const QPointF &pos)
{
    spawnSpark(pos);
    shake(3);
}

void Game::spawnSpark(const QPointF &pos)
{
    auto *spark = new HitSpark(m_world);
    spark->setPos(m_world->mapFromScene(pos));
}

void Game::spawnAfterimage(Player *from)
{
    if (!from || !m_world)
        return;
    auto *ghost = new Afterimage(from->pixmap(), from->rotation(), from->transformOriginPoint(), m_world);
    ghost->setPos(from->pos());
}

void Game::spawnShockwave(const QPointF &pos)
{
    auto *wave = new Shockwave(m_world);
    wave->setPos(m_world->mapFromScene(pos));
}

void Game::spawnDebris(const QPointF &pos, int count)
{
    for (int i = 0; i < count; ++i) {
        const qreal ang = QRandomGenerator::global()->bounded(628) / 100.0;
        const qreal spd = 1.4 + QRandomGenerator::global()->bounded(40) / 10.0;
        auto *bit = new DebrisBit(QPointF(qCos(ang) * spd, qSin(ang) * spd - 2.2), m_world);
        bit->setPos(m_world->mapFromScene(pos));
    }
}

void Game::spawnFloatingText(const QPointF &pos, const QString &text, const QColor &color)
{
    auto *label = new FloatingText(text, color, m_world);
    const QPointF local = m_world->mapFromScene(pos);
    label->setPos(local.x() - label->boundingRect().width() / 2, local.y() - 10);
}

void Game::shake(int intensity)
{
    shakeIntensity = intensity;
    shakeMs = 220;
}

void Game::tick()
{
    if (!running)
        return;

    if (paused) {
        currentShake = QPointF();
        return;
    }

    if (dying) {
        deathMs -= GameConst::TickMs;
    } else if (m_player && m_player->isVisible()) {
        m_player->tick();
    }

    if (!dying) {
        if (rapidFireMs > 0) {
            rapidFireMs -= GameConst::TickMs;
            if (rapidFireMs <= 0) {
                rapidFireMs = 0;
                m_player->setRapidFire(false);
                updateStatusText();
            }
        }
        if (shieldMs > 0) {
            shieldMs -= GameConst::TickMs;
            if (shieldMs <= 0) {
                shieldMs = 0;
                m_player->setShielded(false);
                updateStatusText();
            }
        }
        if (spreadShotMs > 0) {
            spreadShotMs -= GameConst::TickMs;
            if (spreadShotMs <= 0) {
                spreadShotMs = 0;
                m_player->setSpreadShot(false);
                updateStatusText();
            }
        }
        if (speedBoostMs > 0) {
            speedBoostMs -= GameConst::TickMs;
            if (speedBoostMs <= 0) {
                speedBoostMs = 0;
                m_player->setSpeedBoost(false);
                updateStatusText();
            }
        }
        if (slowMoMs > 0) {
            slowMoMs -= GameConst::TickMs;
            if (slowMoMs <= 0) {
                slowMoMs = 0;
                updateStatusText();
            }
        }
        if (doubleScoreMs > 0) {
            doubleScoreMs -= GameConst::TickMs;
            if (doubleScoreMs <= 0) {
                doubleScoreMs = 0;
                updateStatusText();
            }
        }
    }

    if (warningMs > 0) {
        warningMs -= GameConst::TickMs;
        if (warningMs <= 0) {
            warningMs = 0;
            pendingBoss = false;
            if (atmosphere)
                atmosphere->setWarning(false);
            if (background)
                background->setAlert(false);
            spawnBoss();
        }
    }

    if (shakeMs > 0) {
        shakeMs -= GameConst::TickMs;
        currentShake = QPointF(QRandomGenerator::global()->bounded(-shakeIntensity, shakeIntensity + 1),
                               QRandomGenerator::global()->bounded(-shakeIntensity, shakeIntensity + 1));
        if (shakeMs <= 0)
            currentShake = QPointF();
        emit shakeUpdated();
    }

    if (hitFlashMs > 0) {
        hitFlashMs -= GameConst::TickMs;
        if (hitFlashMs <= 0)
            hitFlash->setVisible(false);
    }

    if (bannerMs > 0) {
        bannerMs -= GameConst::TickMs;
        const int elapsed = bannerDuration - bannerMs;
        const qreal s = elapsed < 200 ? 1.16 - elapsed / 200.0 * 0.16 : 1.0;
        waveBanner->setScale(s);
        bannerPlate->setScale(s);
        const qreal fade = (bannerMs < 280) ? qMax(0.0, bannerMs / 280.0) : 1.0;
        waveBanner->setOpacity(fade);
        bannerPlate->setOpacity(fade);
        if (bannerMs <= 0) {
            waveBanner->setVisible(false);
            bannerPlate->setVisible(false);
            waveBanner->setScale(1.0);
            bannerPlate->setScale(1.0);
            waveBanner->setOpacity(1.0);
            bannerPlate->setOpacity(1.0);
        }
    }

    updateAtmosphere();
    m_world->setPos(currentShake);

    if (dying && deathMs <= 0) {
        dying = false;
        stop();
        emit gameOver(m_score);
    }
}

void Game::spawnEnemy()
{
    if (!running || paused || levelingUp || dying || warningMs > 0)
        return;
    if (bossActive || pendingBoss)
        return;

    const int meteorChance = (m_level == 1) ? 12 : (m_level == 2) ? 22 : 36;
    if (QRandomGenerator::global()->bounded(100) < meteorChance) {
        spawnMeteor();
        return;
    }

    auto *enemy = new Enemy(pickEnemyType(), m_world);
    Q_UNUSED(enemy);
}

void Game::spawnMeteor()
{
    new Meteor(m_world);
}

void Game::spawnBoss()
{
    bossActive = true;
    pendingBoss = false;
    new Enemy(Enemy::Type::Boss, m_world);
    showBanner(QStringLiteral("BOSS"), QColor(255, 90, 70), 1400);
}

void Game::spawnPowerUpAt(const QPointF &pos)
{
    const int roll = QRandomGenerator::global()->bounded(100);
    PowerUp::Kind kind = PowerUp::Kind::Health;
    if (roll < 14)
        kind = PowerUp::Kind::Health;
    else if (roll < 28)
        kind = PowerUp::Kind::RapidFire;
    else if (roll < 40)
        kind = PowerUp::Kind::Shield;
    else if (roll < 54)
        kind = PowerUp::Kind::SpreadShot;
    else if (roll < 66)
        kind = PowerUp::Kind::SpeedBoost;
    else if (roll < 78)
        kind = PowerUp::Kind::SlowMo;
    else if (roll < 90)
        kind = PowerUp::Kind::DoubleScore;
    else
        kind = PowerUp::Kind::Bomb;

    auto *item = new PowerUp(kind, m_world);
    item->setPos(m_world->mapFromScene(pos));
}

Enemy::Type Game::pickEnemyType() const
{
    const int roll = QRandomGenerator::global()->bounded(100);
    if (m_level <= 1)
        return Enemy::Type::Normal;
    if (m_level == 2)
        return roll < 65 ? Enemy::Type::Normal : Enemy::Type::Fast;
    if (m_level == 3) {
        if (roll < 25) return Enemy::Type::Normal;
        if (roll < 48) return Enemy::Type::Fast;
        if (roll < 72) return Enemy::Type::Ufo;
        return Enemy::Type::Tank;
    }
    if (roll < 35) return Enemy::Type::Normal;
    if (roll < 70) return Enemy::Type::Fast;
    return Enemy::Type::Tank;
}

void Game::applyLevelSettings()
{
    switch (m_level) {
    case 1:
        spawnIntervalMs = 2000;
        scoreTarget = GameConst::Level1Score;
        background->setScrollSpeed(2.0);
        break;
    case 2:
        spawnIntervalMs = 1500;
        scoreTarget = GameConst::Level2Score;
        background->setScrollSpeed(2.8);
        break;
    case 3:
        spawnIntervalMs = 1050;
        scoreTarget = GameConst::Level3Score;
        background->setScrollSpeed(3.4);
        break;
    default:
        spawnIntervalMs = qMax(700, 1050 - (m_level - 3) * 80);
        scoreTarget = 15 + (m_level - 3) * 5;
        background->setScrollSpeed(3.4 + (m_level - 3) * 0.25);
        break;
    }
    background->setTheme(m_level);
    m_hud->setLevel(m_level, levelScore, scoreTarget);
}

void Game::checkLevelProgress()
{
    if (levelingUp || bossActive || warningMs > 0 || dying)
        return;
    if (m_level >= 3 && levelScore >= scoreTarget) {
        beginBossWarning();
        return;
    }
    if (levelScore >= scoreTarget)
        completeLevel();
}

void Game::beginBossWarning()
{
    if (warningMs > 0 || bossActive)
        return;
    pendingBoss = true;
    warningMs = 2200;
    spawnTimer->stop();
    showBanner(QStringLiteral("WARNING\nBOSS INBOUND"), QColor(255, 70, 70), 2000);
    if (atmosphere)
        atmosphere->setWarning(true);
    if (background)
        background->setAlert(true);
    shake(8);
}

void Game::beginDeathSequence()
{
    if (dying)
        return;
    dying = true;
    deathMs = 1400;
    spawnTimer->stop();
    const QPointF pos = m_player->sceneBoundingRect().center();
    spawnExplosion(pos, 1.9);
    spawnShockwave(pos);
    spawnDebris(pos, 8);
    AudioManager::instance().playExplosion(true);
    AudioManager::instance().playLose();
    m_player->setVisible(false);
    m_player->resetState();
    shake(16);
}

void Game::updateAtmosphere()
{
    if (!atmosphere)
        return;
    atmosphere->setSlowMo(slowMoMs > 0);
    atmosphere->setDoubleScore(doubleScoreMs > 0);
    atmosphere->tick();
}

void Game::completeLevel()
{
    if (levelingUp || !running || dying)
        return;
    levelingUp = true;
    pendingBoss = false;
    spawnTimer->stop();
    AudioManager::instance().playLevelUp();
    showBanner(QStringLiteral("LEVEL %1 CLEAR").arg(m_level), QColor(124, 255, 158), 1600);
    if (atmosphere)
        atmosphere->pulseWipe(QColor(124, 255, 158));
    QTimer::singleShot(1800, this, [this]() {
        if (!running || dying)
            return;
        beginNextLevel();
    });
}

void Game::beginNextLevel()
{
    ++m_level;
    levelScore = 0;
    levelingUp = false;
    bossActive = false;
    applyLevelSettings();
    if (m_hud->health() < GameConst::MaxHealth)
        m_hud->addHealth();

    QString text = QStringLiteral("LEVEL %1").arg(m_level);
    QColor color = Qt::white;
    if (m_level == 2) {
        text = QStringLiteral("LEVEL 2\nTHEY HUNT YOU");
        color = QColor(255, 180, 70);
    } else if (m_level == 3) {
        text = QStringLiteral("LEVEL 3\nRED SECTOR");
        color = QColor(255, 90, 90);
    }
    showBanner(text, color, 2000);
    if (atmosphere)
        atmosphere->pulseWipe(color);

    if (!paused)
        spawnTimer->start(spawnIntervalMs);
}

void Game::showBanner(const QString &text, const QColor &color, int ms)
{
    waveBanner->setDefaultTextColor(color);
    waveBanner->setPlainText(text);
    waveBanner->setScale(1.16);
    waveBanner->setOpacity(1.0);
    const QRectF r = waveBanner->boundingRect();
    waveBanner->setTransformOriginPoint(r.center());
    waveBanner->setPos((GameConst::SceneWidth - r.width()) / 2, 280);
    waveBanner->setVisible(true);

    const QRectF plate = r.adjusted(-22, -10, 22, 10);
    bannerPlate->setRect(plate);
    bannerPlate->setTransformOriginPoint(plate.center());
    bannerPlate->setPos(waveBanner->pos());
    bannerPlate->setScale(1.16);
    bannerPlate->setOpacity(1.0);
    bannerPlate->setVisible(true);
    bannerDuration = ms;
    bannerMs = ms;
}

void Game::updateStatusText()
{
    QStringList parts;
    if (m_player->hasShield())
        parts << QStringLiteral("SHIELD");
    if (rapidFireMs > 0)
        parts << QStringLiteral("RAPID");
    if (spreadShotMs > 0)
        parts << QStringLiteral("SPREAD");
    if (speedBoostMs > 0)
        parts << QStringLiteral("BOOST");
    if (slowMoMs > 0)
        parts << QStringLiteral("SLOW-MO");
    if (doubleScoreMs > 0)
        parts << QStringLiteral("x2 SCORE");
    m_hud->setStatus(parts.join(QStringLiteral("  •  ")));
}

void Game::detonateBomb()
{
    shake(18);
    spawnShockwave(QPointF(GameConst::SceneWidth / 2, GameConst::SceneHeight / 2));
    if (atmosphere)
        atmosphere->pulseWipe(QColor(255, 255, 255));
    QList<Enemy *> ships;
    QList<QGraphicsItem *> junk;
    for (QGraphicsItem *item : m_world->childItems()) {
        if (auto *enemy = dynamic_cast<Enemy *>(item)) {
            if (!enemy->isBoss())
                ships.push_back(enemy);
        } else if (dynamic_cast<Meteor *>(item) || dynamic_cast<EnemyBullet *>(item)) {
            junk.push_back(item);
        }
    }
    for (Enemy *enemy : ships) {
        const QPointF pos = enemy->sceneBoundingRect().center();
        onEnemyKilled(enemy, pos);
        if (enemy->scene())
            enemy->scene()->removeItem(enemy);
        delete enemy;
    }
    for (QGraphicsItem *item : junk) {
        spawnExplosion(item->sceneBoundingRect().center(), 0.55);
        delete item;
    }
}
