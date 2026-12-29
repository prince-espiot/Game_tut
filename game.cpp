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
#include "highscorestore.h"
#include "diagnostics.h"
#include "haptics.h"
#include "accessibility.h"

#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QTimer>
#include <QFont>
#include <QRandomGenerator>
#include <QSet>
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
    // Every item in this scene moves every frame - bullets, enemies, meteors,
    // debris, stars - and items are created and retired constantly. A BSP tree
    // is built for scenes of mostly *static* items; here it is invalidated and
    // rebuilt continuously, which is both slow and, per the crash backtrace
    // (QGraphicsSceneBspTree::climbTree inside paintEvent), where the process
    // died. Linear iteration over ~50-130 items is cheap and cannot go stale.
    m_scene->setItemIndexMethod(QGraphicsScene::NoIndex);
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

void Game::adaptToViewport(const QSize &viewport)
{
    if (viewport.width() < 2 || viewport.height() < 2)
        return;

    const qreal aspect = qreal(viewport.width()) / qreal(viewport.height());
    qreal w = GameConst::DesignWidth;
    qreal h = GameConst::DesignHeight;
    if (aspect >= GameConst::DesignWidth / GameConst::DesignHeight) {
        h = GameConst::DesignHeight;
        w = GameConst::DesignHeight * aspect;
    } else {
        w = GameConst::DesignWidth;
        h = GameConst::DesignWidth / aspect;
    }

    if (qAbs(w - GameConst::SceneWidth) < 0.5 && qAbs(h - GameConst::SceneHeight) < 0.5)
        return;

    const qreal oldW = GameConst::SceneWidth;
    const qreal oldH = GameConst::SceneHeight;
    GameConst::SceneWidth = w;
    GameConst::SceneHeight = h;
    m_scene->setSceneRect(0, 0, w, h);

    if (hitFlash)
        hitFlash->setRect(0, 0, w, h);
    if (background)
        background->relayout();
    if (atmosphere)
        atmosphere->relayout();
    if (m_hud)
        m_hud->relayout();
    if (m_player) {
        m_player->setPos(m_player->x() * (w / oldW), m_player->y() * (h / oldH));
        m_player->clampToScene();
    }
    if (waveBanner && waveBanner->isVisible()) {
        const QRectF r = waveBanner->boundingRect();
        waveBanner->setPos((w - r.width()) / 2, h * 0.35);
        if (bannerPlate)
            bannerPlate->setPos(waveBanner->pos());
    }
}

void Game::setSafeAreaTop(qreal sceneUnits)
{
    safeAreaTop = qMax<qreal>(0, sceneUnits);
    if (m_hud)
        m_hud->setSafeTop(safeAreaTop);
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
    m_hud->setSafeTop(safeAreaTop);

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
    frameClock.invalidate();
    frameMsSmoothed = GameConst::TickMs;
    s_frameScale = 1.0;
    s_frameMs = GameConst::TickMs;
    running = true;
    paused = false;
    m_score = 0;
    m_level = 1;
    kills = 0;
    levelScore = 0;
    bossActive = false;
    pendingBoss = false;
    pendingClear = false;
    levelingUp = false;
    rapidFireMs = 0;
    shieldMs = 0;
    spreadShotMs = 0;
    speedBoostMs = 0;
    slowMoMs = 0;
    doubleScoreMs = 0;
    plasmaMs = 0;
    novaMs = 0;
    combo = 0;
    comboMs = 0;
    clearClones();
    resetRunFlags();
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
    m_hud->setBest(HighScoreStore::instance().bestScore());
    m_hud->setCombo(0);
    m_player->resetState();
    m_player->setVisible(true);
    m_player->setOpacity(1.0);
    m_player->setPos(GameConst::SceneWidth / 2 - 36, GameConst::SceneHeight - 110);
    m_player->setFocus();
    applyLevelSettings();
    tickTimer->start(GameConst::TickMs);
    spawnTimer->start(spawnIntervalMs);
    AudioManager::instance().setMusicDuck(false);
    AudioManager::instance().playMusic();
    const QString daily = GameConst::dailyModName();
    showBanner(QStringLiteral("LEVEL 1\n%1").arg(daily));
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
    Diag::breadcrumb(QStringLiteral("restart"));
    stop();
    clearWorldItems();
    m_player->resetState();
    start();
}

void Game::stop()
{
    running = false;
    paused = false;
    AudioManager::instance().setMusicDuck(false);
    spawnTimer->stop();
    tickTimer->stop();
    currentShake = QPointF();
    emit shakeUpdated();
}

void Game::clearWorldItems()
{
    Diag::breadcrumb(QStringLiteral("clearWorldItems (%1 children)")
                         .arg(m_world ? m_world->childItems().size() : -1));
    clones.clear();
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
    noteKillCombo(pos);
    hitStop(GameConst::HitStopKillMs);
    const int extra = combo >= 2 ? combo : 0;
    const int gained = (points + extra) * scoreMultiplier();
    addScore(points + extra);
    const QColor color = combo >= 5 ? QColor(255, 210, 80)
                                    : (scoreMultiplier() > 1 ? QColor(255, 220, 80) : QColor(220, 255, 230));
    spawnFloatingText(pos, QStringLiteral("+%1").arg(gained), color);
}

bool Game::playerInvulnerable() const
{
    if (odMs > 0)
        return true;
    return invuln.isValid() && invuln.elapsed() < GameConst::InvulnMs;
}

void Game::noteKillCombo(const QPointF &pos)
{
    ++combo;
    comboMs = GameConst::ComboWindowMs;
    addOverdrive(GameConst::OverdriveKillGain);
    if (m_hud)
        m_hud->setCombo(combo);
    if (combo == 5 || combo == 10 || combo == 15 || (combo >= 20 && combo % 10 == 0)) {
        spawnFloatingText(pos + QPointF(0, -26), QStringLiteral("COMBO x%1").arg(combo), QColor(255, 214, 80));
        AudioManager::instance().playCombo();
        shake(5);
    }
    if (combo >= GameConst::ComboMedal)
        tryUnlockMedal(GameConst::medalKeyCombo(), QStringLiteral("MEDAL  COMBO ACE"));
}

void Game::breakCombo()
{
    if (combo <= 0)
        return;
    combo = 0;
    comboMs = 0;
    if (m_hud)
        m_hud->setCombo(0);
}

void Game::damagePlayer(int amount)
{
    if (GameConst::UnlimitedLives)
        return;
    if (!running || paused || dying)
        return;
    if (playerInvulnerable())
        return;

    if (m_player->hasShield()) {
        m_player->setShielded(false);
        shieldMs = 0;
        invuln.restart();
        AudioManager::instance().playHit();
        Haptics::blocked();
        updateStatusText();
        return;
    }

    // An escort throws itself in front of the shot. The hull is untouched, the
    // combo survives, and tookHullDamage stays false so a flawless run still
    // counts - the ship really was not hit. The invulnerability window is what
    // stops a single bullet stream from eating the whole wing in a few frames.
    if (PlayerClone *victim = sacrificeClone()) {
        invuln.restart();
        hitStop(GameConst::HitStopHurtMs);
        AudioManager::instance().playHit();
        Haptics::blocked();
        shake(9);
        const QPointF at = m_player->sceneBoundingRect().center();
        spawnFloatingText(at + QPointF(0, -46), QStringLiteral("CLONE SHIELD"),
                          QColor(160, 230, 255));
        destroyClone(victim);
        updateStatusText();
        return;
    }

    invuln.restart();
    hitStop(GameConst::HitStopHurtMs);
    breakCombo();
    tookHullDamage = true;
    m_hud->setHealth(m_hud->health() - amount);
    AudioManager::instance().playHit();
    Haptics::hit();
    shake(12);
    if (!Access::reduceMotion()) {
        hitFlashMs = 120;
        hitFlash->setVisible(true);
    }

    if (m_hud->health() <= 0)
        beginDeathSequence();
}

void Game::destroyClone(PlayerClone *clone)
{
    if (!clone || !clones.contains(clone))
        return;
    const QPointF pos = clone->sceneBoundingRect().center();
    spawnExplosion(pos, 0.85);
    spawnSpark(pos);
    spawnFloatingText(pos + QPointF(0, -18), QStringLiteral("CLONE DOWN"), QColor(160, 210, 255));
    AudioManager::instance().playCloneDown();
    shake(6);
    clones.removeOne(clone);
    // retireItem() defers the destructor to the event loop, so a caller part-way
    // through a collidingItems() snapshot that still holds this pointer stays on
    // valid memory. PlayerClone binds a retire object, so this really does
    // deleteLater rather than falling back to an immediate delete.
    retireItem(clone);
    updateStatusText();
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
    if (boss)
        Haptics::bossDown();

    if (enemy->isGold()) {
        spawnPowerUpAt(pos);
        spawnPowerUpAt(pos + QPointF(-28, 8));
        tryUnlockMedal(GameConst::medalKeyGold(), QStringLiteral("MEDAL  GOLD HUNTER"));
        return;
    }

    if (enemy->isAce()) {
        midBossActive = false;
        spawnPowerUpKindAt(PowerUp::Kind::SpreadShot, pos + QPointF(-24, 0));
        spawnPowerUpKindAt(PowerUp::Kind::Clone, pos + QPointF(24, 8));
        showBanner(QStringLiteral("ACE DOWN"), QColor(255, 180, 70), 1200);
        if (!paused && running && !dying)
            spawnTimer->start(spawnIntervalMs);
        return;
    }

    if (boss) {
        bossActive = false;
        spawnPowerUpAt(pos);
        spawnPowerUpAt(pos + QPointF(36, 10));
        if (m_level >= 3 && !tookHullDamage)
            tryUnlockMedal(GameConst::medalKeyFlawless(), QStringLiteral("MEDAL  IRON HEART"));
        if (!levelingUp)
            completeLevel();
        return;
    }

    if (QRandomGenerator::global()->bounded(100) < 22)
        spawnPowerUpAt(pos);
}

void Game::applyPowerUp(PowerUp::Kind kind)
{
    Diag::breadcrumb(QStringLiteral("applyPowerUp %1").arg(int(kind)));
    if (!running || dying || !m_player)
        return;
    if (applyingPowerUp)
        return;
    applyingPowerUp = true;
    Haptics::pickup();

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
        QTimer::singleShot(0, this, [this]() {
            if (running && !dying)
                detonateBomb();
        });
        label = QStringLiteral("BOMB");
        color = QColor(255, 255, 255);
        break;
    case PowerUp::Kind::Clone:
        AudioManager::instance().playPowerUp();
        spawnClones();
        for (PlayerClone *clone : clones) {
            if (clone)
                clone->refreshAssist();
        }
        label = QStringLiteral("CLONE");
        color = QColor(160, 230, 255);
        break;
    case PowerUp::Kind::Plasma:
        AudioManager::instance().playPowerUp();
        plasmaMs = 9000;
        m_player->setPlasma(true);
        label = QStringLiteral("PLASMA");
        color = QColor(255, 130, 40);
        break;
    case PowerUp::Kind::Nova:
        AudioManager::instance().playPowerUp();
        novaMs = 8000;
        m_player->setNova(true);
        label = QStringLiteral("NOVA");
        color = QColor(255, 230, 70);
        break;
    case PowerUp::Kind::Missile:
        AudioManager::instance().playPowerUp();
        m_player->addMissileAmmo(GameConst::MissilePickupAmmo);
        label = QStringLiteral("MISSILE +%1").arg(GameConst::MissilePickupAmmo);
        color = QColor(255, 150, 50);
        break;
    }
    pinLoadout(kind);
    if (m_player && m_player->scene()) {
        spawnFloatingText(m_player->sceneBoundingRect().center() + QPointF(0, -28), label, color);
        spawnSpark(m_player->sceneBoundingRect().center());
    }
    if (atmosphere)
        atmosphere->pulsePickup(color);
    updateAtmosphere();
    updateStatusText();
    applyingPowerUp = false;
}

void Game::spawnExplosion(const QPointF &pos, qreal scale)
{
    auto *boom = new Explosion(scale, m_world);
    boom->setPos(m_world->mapFromScene(pos));
    if (!isPhoneBuild() || scale >= 1.2) {
        if (GameConst::EnableGlowFlash) {
            auto *glow = new GlowFlash(58 * scale, QColor(255, 186, 92), m_world);
            glow->setPos(m_world->mapFromScene(pos));
        }
        spawnDebris(pos, isPhoneBuild() ? 2 : (scale >= 2.0 ? 7 : (scale >= 0.9 ? 3 : 1)));
    }
}

void Game::onEnemyHit(const QPointF &pos)
{
    spawnSpark(pos);
    if (!isPhoneBuild())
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

void Game::refreshStatus()
{
    updateStatusText();
}

void Game::detonateMissile(const QPointF &pos)
{
    Diag::breadcrumb(QStringLiteral("detonateMissile"));
    const qreal radius = GameConst::MissileBlastRadius;
    shake(14);
    hitStop(GameConst::HitStopBigMs);
    spawnExplosion(pos, 1.8);
    spawnShockwave(pos);
    spawnDebris(pos, isPhoneBuild() ? 3 : 8);
    AudioManager::instance().playExplosion(true);
    if (atmosphere)
        atmosphere->pulseWipe(QColor(255, 150, 50));

    QList<Enemy *> ships;
    QList<Meteor *> rocks;
    QList<EnemyBullet *> shots;
    QList<SupplyCrate *> crates;
    for (QGraphicsItem *item : m_world->childItems()) {
        const QPointF center = item->sceneBoundingRect().center();
        if (qHypot(center.x() - pos.x(), center.y() - pos.y()) > radius)
            continue;
        if (auto *enemy = dynamic_cast<Enemy *>(item))
            ships.append(enemy);
        else if (auto *meteor = dynamic_cast<Meteor *>(item))
            rocks.append(meteor);
        else if (auto *shot = dynamic_cast<EnemyBullet *>(item))
            shots.append(shot);
        else if (auto *crate = dynamic_cast<SupplyCrate *>(item))
            crates.append(crate);
    }

    for (Enemy *enemy : ships) {
        if (!enemy || !enemy->scene())
            continue;
        const QPointF ep = enemy->sceneBoundingRect().center();
        if (enemy->takeDamage(GameConst::MissileDamage)) {
            onEnemyKilled(enemy, ep);
            retireItem(enemy);
        } else {
            onEnemyHit(ep);
        }
    }
    for (Meteor *meteor : rocks) {
        if (!meteor || !meteor->scene())
            continue;
        const QPointF mp = meteor->sceneBoundingRect().center();
        addScoreAt(2, mp);
        spawnExplosion(mp, 0.7);
        retireItem(meteor);
    }
    for (EnemyBullet *shot : shots)
        retireItem(shot);
    for (SupplyCrate *crate : crates) {
        if (crate && crate->scene())
            openCrate(crate);
    }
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

void Game::hitStop(int ms)
{
    // Take the longest request rather than accumulating, so a chain of kills
    // punctuates the action instead of stuttering it to a halt.
    hitStopMs = qMax(hitStopMs, ms);
}

bool Game::overdriveReady() const
{
    return odCharge >= GameConst::OverdriveMax && odMs <= 0;
}

void Game::addOverdrive(int amount)
{
    if (!running || dying || odMs > 0)
        return;
    const bool wasReady = overdriveReady();
    odCharge = qBound(0, odCharge + amount, GameConst::OverdriveMax);
    if (m_hud)
        m_hud->setOverdrive(odCharge, GameConst::OverdriveMax, false);
    if (!wasReady && overdriveReady()) {
        // Touch builds have no spare input for this: the keyboard trigger is
        // Shift and double-tap is already the missile. Rather than show a meter
        // that cannot be spent, fire it on the player's behalf the moment it
        // fills. Keyboard players keep the timing decision.
        if (usesTouchUi()) {
            triggerOverdrive();
            return;
        }
        showBanner(QStringLiteral("OVERDRIVE READY"), QColor(130, 240, 255), 1100);
        AudioManager::instance().playPowerUp();
    }
}

void Game::triggerOverdrive()
{
    if (!running || paused || dying || !overdriveReady())
        return;
    Diag::breadcrumb(QStringLiteral("triggerOverdrive"));
    odCharge = 0;
    odMs = GameConst::OverdriveMs;
    if (m_player)
        m_player->setOverdrive(true);
    if (m_hud)
        m_hud->setOverdrive(0, GameConst::OverdriveMax, true);
    if (atmosphere)
        atmosphere->pulseWipe(QColor(120, 220, 255));
    showBanner(QStringLiteral("OVERDRIVE"), QColor(130, 240, 255), 900);
    AudioManager::instance().playShield();
    shake(11);
    hitStop(GameConst::HitStopBigMs);
    updateStatusText();
}

void Game::shake(int intensity)
{
    if (Access::reduceMotion())
        return;
    shakeIntensity = intensity;
    shakeMs = 220;
}

void Game::tick()
{
    if (!running)
        return;

    // Frame timing and a once-a-second state sample. A long worst-frame is what
    // the iOS watchdog kills for; a falling memory headroom is what the memory
    // killer kills for. The two look identical from the outside.
    if (frameClock.isValid()) {
        const qint64 rawMs = frameClock.elapsed();
        Diag::noteFrameMs(int(rawMs));
        // Clamp so a stall (backgrounded app, debugger) cannot teleport everything,
        // then smooth so per-frame timer jitter does not show up as judder.
        const qreal clamped = qBound<qreal>(4.0, qreal(rawMs), 50.0);
        frameMsSmoothed += (clamped - frameMsSmoothed) * 0.25;
        s_frameScale = frameMsSmoothed / GameConst::TickMs;
        s_frameMs = qMax(1, qRound(frameMsSmoothed));
    }
    frameClock.restart();
    ++framesThisSecond;
    if (!heartbeatClock.isValid())
        heartbeatClock.start();
    if (heartbeatClock.elapsed() >= 1000) {
        Diag::heartbeat(m_scene ? int(m_scene->items().size()) : -1,
                        m_level, m_score, framesThisSecond);
        framesThisSecond = 0;
        heartbeatClock.restart();
    }

    if (paused) {
        currentShake = QPointF();
        return;
    }

    if (hitStopMs > 0)
        hitStopMs = qMax(0, hitStopMs - s_frameMs);

    if (odMs > 0) {
        odMs -= s_frameMs;
        if (odMs <= 0) {
            odMs = 0;
            if (m_player)
                m_player->setOverdrive(false);
            if (m_hud)
                m_hud->setOverdrive(odCharge, GameConst::OverdriveMax, false);
            updateStatusText();
        }
    }

    if (dying) {
        deathMs -= s_frameMs;
    } else if (m_player && m_player->isVisible()) {
        m_player->tick();
        if (playerInvulnerable())
            m_player->setOpacity((invuln.elapsed() / 80) % 2 == 0 ? 0.35 : 1.0);
        else if (m_player->opacity() < 1.0)
            m_player->setOpacity(1.0);
    }

    if (!dying) {
        if (rapidFireMs > 0 && !loadoutHas(PowerUp::Kind::RapidFire)) {
            rapidFireMs -= s_frameMs;
            if (rapidFireMs <= 0) {
                rapidFireMs = 0;
                m_player->setRapidFire(false);
                updateStatusText();
            }
        }
        if (shieldMs > 0 && !loadoutHas(PowerUp::Kind::Shield)) {
            shieldMs -= s_frameMs;
            if (shieldMs <= 0) {
                shieldMs = 0;
                m_player->setShielded(false);
                updateStatusText();
            }
        }
        if (spreadShotMs > 0 && !loadoutHas(PowerUp::Kind::SpreadShot)) {
            spreadShotMs -= s_frameMs;
            if (spreadShotMs <= 0) {
                spreadShotMs = 0;
                m_player->setSpreadShot(false);
                updateStatusText();
            }
        }
        if (speedBoostMs > 0 && !loadoutHas(PowerUp::Kind::SpeedBoost)) {
            speedBoostMs -= s_frameMs;
            if (speedBoostMs <= 0) {
                speedBoostMs = 0;
                m_player->setSpeedBoost(false);
                updateStatusText();
            }
        }
        if (slowMoMs > 0 && !loadoutHas(PowerUp::Kind::SlowMo)) {
            slowMoMs -= s_frameMs;
            if (slowMoMs <= 0) {
                slowMoMs = 0;
                updateStatusText();
            }
        }
        if (doubleScoreMs > 0 && !loadoutHas(PowerUp::Kind::DoubleScore)) {
            doubleScoreMs -= s_frameMs;
            if (doubleScoreMs <= 0) {
                doubleScoreMs = 0;
                updateStatusText();
            }
        }
        if (plasmaMs > 0 && !loadoutHas(PowerUp::Kind::Plasma)) {
            plasmaMs -= s_frameMs;
            if (plasmaMs <= 0) {
                plasmaMs = 0;
                m_player->setPlasma(false);
                updateStatusText();
            }
        }
        if (novaMs > 0 && !loadoutHas(PowerUp::Kind::Nova)) {
            novaMs -= s_frameMs;
            if (novaMs <= 0) {
                novaMs = 0;
                m_player->setNova(false);
                updateStatusText();
            }
        }
        if (!clones.isEmpty())
            tickClones();
        if (comboMs > 0) {
            comboMs -= s_frameMs;
            if (comboMs <= 0)
                breakCombo();
        }
        if (grazeCoolMs > 0)
            grazeCoolMs -= s_frameMs;
        checkSetPieces();
        tickSetPieces();
        if (!dailyMedalGiven && m_score >= GameConst::dailyScoreTarget()) {
            dailyMedalGiven = true;
            tryUnlockMedal(GameConst::medalKeyDaily(), QStringLiteral("MEDAL  DAILY"));
        }
        if (pendingClear && !levelingUp && !bossActive && warningMs <= 0 && !leftoverEnemies()) {
            pendingClear = false;
            if (m_level >= 3)
                beginBossWarning();
            else
                completeLevel();
        }
    }

    if (warningMs > 0) {
        warningMs -= s_frameMs;
        if (warningMs <= 0) {
            warningMs = 0;
            pendingBoss = false;
            if (atmosphere)
                atmosphere->setWarning(false);
            if (background)
                background->setAlert(false);
            AudioManager::instance().setMusicDuck(false);
            spawnBoss();
        }
    }

    if (shakeMs > 0) {
        shakeMs -= s_frameMs;
        currentShake = QPointF(QRandomGenerator::global()->bounded(-shakeIntensity, shakeIntensity + 1),
                               QRandomGenerator::global()->bounded(-shakeIntensity, shakeIntensity + 1));
        if (shakeMs <= 0)
            currentShake = QPointF();
        emit shakeUpdated();
    }

    if (hitFlashMs > 0) {
        hitFlashMs -= s_frameMs;
        if (hitFlashMs <= 0)
            hitFlash->setVisible(false);
    }

    if (bannerMs > 0) {
        bannerMs -= s_frameMs;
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
    if (bossActive || pendingBoss || pendingClear)
        return;

    if (midBossActive || quietMs > 0)
        return;

    const int roll = QRandomGenerator::global()->bounded(100);
    if (roll < 5 || (GameConst::todaysMod() == GameConst::DailyMod::GoldRush && roll < 10)) {
        spawnGoldShip();
        return;
    }
    if (roll < 12) {
        spawnCrate();
        return;
    }
    const int meteorChance = (m_level == 1) ? 12 : (m_level == 2) ? 22 : 36;
    const int meteorBoost = (GameConst::todaysMod() == GameConst::DailyMod::MeteorDay) ? 12 : 0;
    if (QRandomGenerator::global()->bounded(100) < meteorChance + meteorBoost) {
        spawnMeteor();
        return;
    }

    const Enemy::Type type = pickEnemyType();
    auto *lead = new Enemy(type, m_world);
    const qreal lx = lead->x();
    const qreal ly = lead->y();

    const int form = QRandomGenerator::global()->bounded(100);
    if (m_level >= 4 && form < 22) {
        spawnWing(type, lx + 72, ly - 18);
        spawnWing(type, lx - 72, ly - 18);
    } else if (m_level >= 3 && form < 30) {
        spawnWing(type, lx + 68, ly - 14);
    } else if (m_level >= 2 && form < 24) {
        spawnWing(type, lx + ((form % 2 == 0) ? 62 : -62), ly - 10);
    }
}

void Game::spawnWing(Enemy::Type type, qreal x, qreal y)
{
    auto *wing = new Enemy(type, m_world);
    const qreal maxX = qMax(0.0, GameConst::SceneWidth - wing->boundingRect().width());
    wing->setSpawnPos(qBound(0.0, x, maxX), y);
}

void Game::spawnMeteor()
{
    new Meteor(m_world);
}

void Game::spawnBoss()
{
    Diag::breadcrumb(QStringLiteral("spawnBoss level %1").arg(m_level));
    bossActive = true;
    pendingBoss = false;
    new Enemy(Enemy::Type::Boss, m_world);
    showBanner(QStringLiteral("BOSS"), QColor(255, 90, 70), 1400);
}

void Game::spawnPowerUpAt(const QPointF &pos)
{
    const int roll = QRandomGenerator::global()->bounded(100);
    PowerUp::Kind kind = PowerUp::Kind::Health;
    if (roll < 10)
        kind = PowerUp::Kind::Health;
    else if (roll < 20)
        kind = PowerUp::Kind::RapidFire;
    else if (roll < 30)
        kind = PowerUp::Kind::Shield;
    else if (roll < 40)
        kind = PowerUp::Kind::SpreadShot;
    else if (roll < 48)
        kind = PowerUp::Kind::SpeedBoost;
    else if (roll < 56)
        kind = PowerUp::Kind::SlowMo;
    else if (roll < 64)
        kind = PowerUp::Kind::DoubleScore;
    else if (roll < 73)
        kind = PowerUp::Kind::Clone;
    else if (roll < 82)
        kind = PowerUp::Kind::Plasma;
    else if (roll < 90)
        kind = PowerUp::Kind::Nova;
    else if (roll < 96)
        kind = PowerUp::Kind::Missile;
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
        spawnIntervalMs = qMax(GameConst::SpawnIntervalFloorMs, 1050 - (m_level - 3) * 80);
        scoreTarget = 15 + (m_level - 3) * 5;
        background->setScrollSpeed(3.4 + (m_level - 3) * 0.25);
        break;
    }
    background->setTheme(m_level);
    m_hud->setLevel(m_level, levelScore, scoreTarget);
}

void Game::checkLevelProgress()
{
    if (levelingUp || bossActive || warningMs > 0 || dying || pendingBoss || pendingClear)
        return;
    if (levelScore < scoreTarget)
        return;
    pendingClear = true;
    spawnTimer->stop();
    if (!leftoverEnemies()) {
        pendingClear = false;
        if (m_level >= 3)
            beginBossWarning();
        else
            completeLevel();
    }
}

bool Game::leftoverEnemies() const
{
    if (!m_world)
        return false;
    for (QGraphicsItem *item : m_world->childItems()) {
        auto *enemy = dynamic_cast<Enemy *>(item);
        if (enemy && !enemy->isBoss())
            return true;
    }
    return false;
}

void Game::beginBossWarning()
{
    if (warningMs > 0 || bossActive)
        return;
    pendingBoss = true;
    warningMs = 2200;
    AudioManager::instance().setMusicDuck(true);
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
    Diag::breadcrumb(QStringLiteral("beginDeathSequence score %1").arg(m_score));
    dying = true;
    deathMs = 1400;
    spawnTimer->stop();
    const QPointF pos = m_player->sceneBoundingRect().center();
    spawnExplosion(pos, 1.9);
    spawnShockwave(pos);
    spawnDebris(pos, 8);
    AudioManager::instance().playExplosion(true);
    AudioManager::instance().playLose();
    Haptics::gameOver();
    m_player->setVisible(false);
    m_player->resetState();
    breakCombo();
    clearClones();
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
    Haptics::levelUp();
    const int clearBonus = 10 + m_level * 5;
    addScore(clearBonus);
    if (m_player)
        spawnFloatingText(m_player->sceneBoundingRect().center() + QPointF(0, -40),
                          QStringLiteral("CLEAR +%1").arg(clearBonus * scoreMultiplier()),
                          QColor(124, 255, 158));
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
    Diag::breadcrumb(QStringLiteral("beginNextLevel -> %1").arg(m_level + 1));
    ++m_level;
    levelScore = 0;
    levelingUp = false;
    bossActive = false;
    pendingClear = false;
    aceSpawned = false;
    stormDone = false;
    corridorDone = false;
    quietDone = false;
    applyLevelSettings();
    if (m_hud->health() < GameConst::MaxHealth)
        m_hud->addHealth();
    if (m_player && shieldMs < 2500) {
        shieldMs = 2500;
        m_player->setShielded(true);
        updateStatusText();
    }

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
    waveBanner->setPos((GameConst::SceneWidth - r.width()) / 2, GameConst::SceneHeight * 0.35);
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
    if (!m_hud || !m_player)
        return;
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
    if (novaMs > 0)
        parts << QStringLiteral("NOVA");
    else if (plasmaMs > 0)
        parts << QStringLiteral("PLASMA");
    if (m_hud && m_player)
        m_hud->setMissiles(m_player->missileAmmo());
    int cloneRemain = 0;
    for (PlayerClone *clone : clones) {
        if (clone)
            cloneRemain = qMax(cloneRemain, clone->remainMs());
    }
    if (!clones.isEmpty()) {
        parts << QStringLiteral("CLONE x%1  %2s")
                     .arg(clones.size())
                     .arg((cloneRemain + 999) / 1000);
    }
    if (!loadout.isEmpty()) {
        QStringList built;
        for (PowerUp::Kind kind : loadout)
            built << loadoutName(kind);
        parts << QStringLiteral("BUILD %1").arg(built.join(QStringLiteral("+")));
    }
    m_hud->setStatus(parts.join(QStringLiteral("  •  ")));
}

void Game::spawnClones()
{
    Diag::breadcrumb(QStringLiteral("spawnClones (have %1)").arg(clones.size()));
    if (!m_player || !m_world)
        return;

    // One more escort per pickup, so a wing builds up over a run. At the cap the
    // pickup still pays: it refreshes the timers on the escorts already flying.
    if (clones.size() >= GameConst::CloneMax) {
        for (PlayerClone *clone : clones) {
            if (clone)
                clone->refreshAssist();
        }
        spawnFloatingText(m_player->sceneBoundingRect().center() + QPointF(0, -58),
                          QStringLiteral("WING FULL"), QColor(160, 230, 255));
        return;
    }

    // Fill the lighter side first so the formation stays balanced.
    int left = 0;
    int right = 0;
    for (PlayerClone *clone : clones) {
        if (!clone)
            continue;
        if (clone->flank() < 0)
            ++left;
        else
            ++right;
    }
    const qreal dir = (left <= right) ? -1.0 : 1.0;
    const int rank = nextCloneRank(dir);
    if (rank <= 0)
        return;

    auto *clone = new PlayerClone(dir * rank, m_world);
    clone->setPos(m_player->pos());
    clones.push_back(clone);
    tickClones();
}

PlayerClone *Game::sacrificeClone() const
{
    // Outermost first, so the wing closes inward as it is spent. Skip escorts
    // still in their spawn-in grace period.
    PlayerClone *pick = nullptr;
    qreal bestRank = 0;
    for (PlayerClone *clone : clones) {
        if (!clone || !clone->canTakeHit())
            continue;
        const qreal rank = qAbs(clone->flank());
        if (!pick || rank > bestRank) {
            pick = clone;
            bestRank = rank;
        }
    }
    return pick;
}

int Game::nextCloneRank(qreal dir) const
{
    // Lowest free rank on this side, so a wing refills the gap a sacrificed
    // escort left rather than growing ever wider.
    QSet<int> used;
    for (PlayerClone *clone : clones) {
        if (!clone)
            continue;
        if ((clone->flank() < 0) == (dir < 0))
            used.insert(qRound(qAbs(clone->flank())));
    }
    for (int rank = 1; rank <= GameConst::CloneMax; ++rank) {
        if (!used.contains(rank))
            return rank;
    }
    return 0;
}

void Game::clearClones()
{
    for (PlayerClone *clone : clones) {
        if (!clone)
            continue;
        retireItem(clone);   // deferred, for the same reason as destroyClone()
    }
    clones.clear();
}

void Game::tickClones()
{
    if (!m_player)
        return;
    QList<PlayerClone *> expired;
    for (PlayerClone *clone : clones) {
        if (!clone)
            continue;
        if (!clone->tick(m_player, loadoutHas(PowerUp::Kind::Clone)))
            expired.push_back(clone);
    }
    for (PlayerClone *clone : expired) {
        const QPointF pos = clone->sceneBoundingRect().center();
        spawnFloatingText(pos + QPointF(0, -18), QStringLiteral("CLONE OUT"), QColor(160, 230, 255));
        clones.removeOne(clone);
        if (clone->scene())
            clone->scene()->removeItem(clone);
        delete clone;
    }
    updateStatusText();
}

void Game::detonateBomb()
{
    Diag::breadcrumb(QStringLiteral("detonateBomb"));
    shake(18);
    hitStop(GameConst::HitStopBigMs);
    spawnShockwave(QPointF(GameConst::SceneWidth / 2, GameConst::SceneHeight / 2));
    if (atmosphere)
        atmosphere->pulseWipe(QColor(255, 255, 255));
    QList<Enemy *> ships;
    QList<QGraphicsItem *> junk;
    for (QGraphicsItem *item : m_world->childItems()) {
        if (auto *enemy = dynamic_cast<Enemy *>(item)) {
            if (!enemy->isBoss())
                ships.push_back(enemy);
        } else if (dynamic_cast<Meteor *>(item) || dynamic_cast<EnemyBullet *>(item)
                   || dynamic_cast<SupplyCrate *>(item)) {
            junk.push_back(item);
        }
    }
    for (Enemy *enemy : ships) {
        if (!enemy || !enemy->scene())
            continue;
        const QPointF pos = enemy->sceneBoundingRect().center();
        onEnemyKilled(enemy, pos);
        retireItem(enemy);
    }
    for (QGraphicsItem *item : junk) {
        if (!item || !item->scene())
            continue;
        spawnExplosion(item->sceneBoundingRect().center(), 0.55);
        retireItem(item);
    }
}

void Game::resetRunFlags()
{
    loadout.clear();
    runMedals.clear();
    midBossActive = false;
    aceSpawned = false;
    stormDone = false;
    corridorDone = false;
    quietDone = false;
    pendingClear = false;
    tookHullDamage = false;
    dailyMedalGiven = false;
    stormMs = 0;
    stormTick = 0;
    quietMs = 0;
    grazeCoolMs = 0;
    hitStopMs = 0;
    odMs = 0;
    odCharge = 0;
    if (m_player)
        m_player->setOverdrive(false);
    if (m_hud)
        m_hud->setOverdrive(0, GameConst::OverdriveMax, false);
    goldDelayMs = (GameConst::todaysMod() == GameConst::DailyMod::GoldRush) ? 1600 : 0;
    applyingPowerUp = false;
}

void Game::onAceFled()
{
    midBossActive = false;
    if (running && !dying) {
        showBanner(QStringLiteral("ACE ESCAPED"), QColor(255, 140, 90), 1100);
        if (!paused)
            spawnTimer->start(spawnIntervalMs);
    }
}

bool Game::isJammed(const QPointF &scenePos) const
{
    if (!m_world)
        return false;
    for (QGraphicsItem *item : m_world->childItems()) {
        auto *enemy = dynamic_cast<Enemy *>(item);
        if (!enemy || !enemy->isJammer())
            continue;
        const QRectF body = enemy->sceneBoundingRect();
        if (body.contains(scenePos))
            continue;
        const QPointF c = body.center();
        if (qHypot(c.x() - scenePos.x(), c.y() - scenePos.y()) < enemy->jamRadius())
            return true;
    }
    return false;
}

void Game::noteGraze(const QPointF &pos)
{
    if (!running || dying || grazeCoolMs > 0)
        return;
    grazeCoolMs = 140;
    if (comboMs > 0)
        comboMs = GameConst::ComboWindowMs;
    addScore(1);
    addOverdrive(GameConst::OverdriveGrazeGain);
    spawnSpark(pos);
    spawnFloatingText(pos, QStringLiteral("GRAZE"), QColor(190, 255, 230));
    AudioManager::instance().playGraze();
}

void Game::openCrate(SupplyCrate *crate)
{
    if (!crate || !crate->scene())
        return;
    const QPointF pos = crate->sceneBoundingRect().center();
    retireItem(crate);
    spawnExplosion(pos, 0.7);
    spawnPowerUpAt(pos + QPointF(-18, 0));
    spawnPowerUpAt(pos + QPointF(18, 6));
    spawnFloatingText(pos + QPointF(0, -16), QStringLiteral("SUPPLY"), QColor(255, 220, 90));
    AudioManager::instance().playPowerUp();
}

void Game::spawnCrate()
{
    new SupplyCrate(m_world);
}

void Game::spawnGoldShip()
{
    new Enemy(Enemy::Type::Gold, m_world);
    showBanner(QStringLiteral("GOLD SHIP"), QColor(255, 210, 70), 900);
}

void Game::spawnAce()
{
    if (aceSpawned || midBossActive || bossActive)
        return;
    aceSpawned = true;
    midBossActive = true;
    spawnTimer->stop();
    new Enemy(Enemy::Type::Ace, m_world);
    showBanner(QStringLiteral("ACE PILOT"), QColor(255, 120, 80), 1400);
}

void Game::spawnElite(Enemy::Type type)
{
    new Enemy(type, m_world);
}

void Game::spawnPowerUpKindAt(PowerUp::Kind kind, const QPointF &pos)
{
    auto *item = new PowerUp(kind, m_world);
    item->setPos(m_world->mapFromScene(pos));
}

void Game::checkSetPieces()
{
    if (levelingUp || dying || bossActive || pendingBoss || pendingClear || warningMs > 0)
        return;
    const qreal t = (scoreTarget > 0) ? qreal(levelScore) / qreal(scoreTarget) : 0;
    const bool aceEarly = GameConst::todaysMod() == GameConst::DailyMod::AceHunt;
    const qreal stormAt = (GameConst::todaysMod() == GameConst::DailyMod::MeteorDay && m_level == 1)
                              ? 0.25 : 0.5;

    if (m_level == 1 && !stormDone && t >= stormAt)
        beginMeteorStorm();
    if (m_level == 2 && !aceSpawned && t >= (aceEarly ? 0.25 : 0.38))
        spawnAce();
    if (m_level == 2 && !quietDone && t >= 0.78)
        beginQuietElite();
    if (m_level >= 3 && !corridorDone && t >= 0.38)
        beginCorridor();
    if (m_level >= 3 && !stormDone && t >= 0.62)
        beginMeteorStorm();
}

void Game::beginMeteorStorm()
{
    Diag::breadcrumb(QStringLiteral("beginMeteorStorm"));
    stormDone = true;
    stormMs = 2200;
    stormTick = 0;
    showBanner(QStringLiteral("METEOR STORM"), QColor(255, 170, 90), 1100);
}

void Game::beginCorridor()
{
    corridorDone = true;
    showBanner(QStringLiteral("CROSSFIRE"), QColor(255, 90, 90), 1200);
    const qreal xs[] = { 70, 180, 300, 420 };
    const qreal ys[] = { 70, 130, 90, 150 };
    for (int i = 0; i < 4; ++i) {
        auto *ufo = new Enemy(Enemy::Type::Ufo, m_world);
        ufo->setSpawnPos(xs[i] * (GameConst::SceneWidth / GameConst::DesignWidth), ys[i]);
    }
}

void Game::beginQuietElite()
{
    quietDone = true;
    quietMs = 2800;
    spawnTimer->stop();
    const bool jam = QRandomGenerator::global()->bounded(2) == 0;
    spawnElite(jam ? Enemy::Type::Jammer : Enemy::Type::Cloak);
    showBanner(jam ? QStringLiteral("JAMMER") : QStringLiteral("GHOST"),
               QColor(180, 140, 255), 1200);
}

void Game::tickSetPieces()
{
    const bool hold = pendingClear || pendingBoss || bossActive;
    if (goldDelayMs > 0) {
        goldDelayMs -= s_frameMs;
        if (goldDelayMs <= 0 && !hold)
            spawnGoldShip();
    }
    if (stormMs > 0) {
        stormMs -= s_frameMs;
        stormTick += s_frameMs;
        if (stormTick >= 160) {
            stormTick = 0;
            if (!hold)
                spawnMeteor();
        }
    }
    if (quietMs > 0) {
        quietMs -= s_frameMs;
        if (quietMs <= 0 && !paused && running && !dying && !hold && !midBossActive)
            spawnTimer->start(spawnIntervalMs);
    }
}

void Game::pinLoadout(PowerUp::Kind kind)
{
    if (kind == PowerUp::Kind::Health || kind == PowerUp::Kind::Bomb || kind == PowerUp::Kind::Missile)
        return;
    if (loadout.contains(kind))
        return;
    if (loadout.size() >= 2)
        dropLoadout(loadout.takeFirst());
    loadout.append(kind);
    updateStatusText();
}

void Game::dropLoadout(PowerUp::Kind kind)
{
    switch (kind) {
    case PowerUp::Kind::RapidFire:
        rapidFireMs = 0;
        if (m_player)
            m_player->setRapidFire(false);
        break;
    case PowerUp::Kind::Shield:
        shieldMs = 0;
        if (m_player)
            m_player->setShielded(false);
        break;
    case PowerUp::Kind::SpreadShot:
        spreadShotMs = 0;
        if (m_player)
            m_player->setSpreadShot(false);
        break;
    case PowerUp::Kind::SpeedBoost:
        speedBoostMs = 0;
        if (m_player)
            m_player->setSpeedBoost(false);
        break;
    case PowerUp::Kind::SlowMo:
        slowMoMs = 0;
        break;
    case PowerUp::Kind::DoubleScore:
        doubleScoreMs = 0;
        break;
    case PowerUp::Kind::Clone:
        // Deliberately does NOT clear the wing. Escorts are lives now (see
        // damagePlayer), so having a stockpile deleted by picking up an
        // unrelated powerup would be a nasty surprise. Losing the loadout slot
        // just unpins them: tick() stops refreshing their timer and they run
        // down and expire on their own.
        break;
    case PowerUp::Kind::Plasma:
        plasmaMs = 0;
        if (m_player)
            m_player->setPlasma(false);
        break;
    case PowerUp::Kind::Nova:
        novaMs = 0;
        if (m_player)
            m_player->setNova(false);
        break;
    default:
        break;
    }
    updateStatusText();
}

bool Game::loadoutHas(PowerUp::Kind kind) const
{
    return loadout.contains(kind);
}

QString Game::loadoutName(PowerUp::Kind kind) const
{
    switch (kind) {
    case PowerUp::Kind::RapidFire: return QStringLiteral("RAPID");
    case PowerUp::Kind::Shield: return QStringLiteral("SHIELD");
    case PowerUp::Kind::SpreadShot: return QStringLiteral("SPREAD");
    case PowerUp::Kind::SpeedBoost: return QStringLiteral("BOOST");
    case PowerUp::Kind::SlowMo: return QStringLiteral("SLOW");
    case PowerUp::Kind::DoubleScore: return QStringLiteral("x2");
    case PowerUp::Kind::Clone: return QStringLiteral("CLONE");
    case PowerUp::Kind::Plasma: return QStringLiteral("PLASMA");
    case PowerUp::Kind::Nova: return QStringLiteral("NOVA");
    case PowerUp::Kind::Missile: return QStringLiteral("MISSILE");
    default: return QString();
    }
}

void Game::tryUnlockMedal(const QString &id, const QString &label)
{
    const bool already = GameConst::medalUnlocked(id);
    GameConst::persistMedal(id);
    if (!runMedals.contains(label))
        runMedals << label;
    if (!already && m_player) {
        spawnFloatingText(m_player->sceneBoundingRect().center() + QPointF(0, -48),
                          label, QColor(255, 220, 90));
        AudioManager::instance().playLevelUp();
        Haptics::levelUp();
    }
}

QString Game::runMedalsText() const
{
    if (runMedals.isEmpty())
        return GameConst::medalsSummary();
    return runMedals.join(QStringLiteral("   "));
}

