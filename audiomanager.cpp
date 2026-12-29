#include "audiomanager.h"

#include <QSettings>
#include <QUrl>
#include <QDebug>
#include <QTimer>
#include <QGuiApplication>
#include <QFile>
#include <QDir>
#include <QStandardPaths>

AudioManager &AudioManager::instance()
{
    static AudioManager mgr;
    return mgr;
}

AudioManager::AudioManager(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_volume = settings.value("audio/volume", 0.4).toReal();
    m_muted = settings.value("audio/muted", false).toBool();
    m_musicVolume = qBound(0.0, settings.value("audio/music", 1.0).toReal(), 1.0);
    m_sfxVolume = qBound(0.0, settings.value("audio/sfx", 1.0).toReal(), 1.0);

    if (qGuiApp) {
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            setSuspended(state != Qt::ApplicationActive);
        });
    }

    audioOutput = new QAudioOutput(this);
    music = new QMediaPlayer(this);
    music->setAudioOutput(audioOutput);
    music->setLoops(QMediaPlayer::Infinite);
    bindMusicSource();

    connect(music, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
            if (wantMusic && music->playbackState() != QMediaPlayer::PlayingState)
                music->play();
        } else if (status == QMediaPlayer::EndOfMedia && wantMusic) {
            music->setPosition(0);
            music->play();
        }
    });
    connect(music, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &errorString) {
        qWarning() << "Music error:" << errorString;
        if (wantMusic)
            QTimer::singleShot(400, this, [this]() {
                if (wantMusic)
                    music->play();
            });
    });

    auto makeSfx = [this](const QString &path) {
        auto *fx = new QSoundEffect(this);
        fx->setSource(QUrl(path));
        return fx;
    };

    shootSfx = makeSfx(QStringLiteral("qrc:/sounds/laser.wav"));
    shootPlasmaSfx = makeSfx(QStringLiteral("qrc:/sounds/laser_plasma.wav"));
    shootNovaSfx = makeSfx(QStringLiteral("qrc:/sounds/laser_nova.wav"));
    explosionSfx = makeSfx(QStringLiteral("qrc:/sounds/explosion.wav"));
    explosionBigSfx = makeSfx(QStringLiteral("qrc:/sounds/explosion_big.wav"));
    hitSfx = makeSfx(QStringLiteral("qrc:/sounds/hit.wav"));
    powerUpSfx = makeSfx(QStringLiteral("qrc:/sounds/powerup.wav"));
    shieldSfx = makeSfx(QStringLiteral("qrc:/sounds/shield.wav"));
    levelUpSfx = makeSfx(QStringLiteral("qrc:/sounds/levelup.wav"));
    loseSfx = makeSfx(QStringLiteral("qrc:/sounds/lose.wav"));

    applyVolume();
}

void AudioManager::bindMusicSource()
{
    const QStringList candidates{
        QStringLiteral(":/sounds/battle.mp3"),
        QStringLiteral(":/sounds/music.mp3"),
    };
    QString resource;
    for (const QString &path : candidates) {
        if (QFile::exists(path)) {
            resource = path;
            break;
        }
    }
    if (resource.isEmpty()) {
        qWarning() << "No music resource found";
        return;
    }

    const QString dest = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                             .filePath(QStringLiteral("starbattle_music.mp3"));
    QFile::remove(dest);
    if (QFile::copy(resource, dest)) {
        music->setSource(QUrl::fromLocalFile(dest));
        return;
    }

    qWarning() << "Could not extract music, falling back to qrc" << resource;
    music->setSource(QUrl(QStringLiteral("qrc") + resource));
}

void AudioManager::playMusic()
{
    wantMusic = true;
    if (music->source().isEmpty())
        bindMusicSource();
    if (m_suspended || music->playbackState() == QMediaPlayer::PlayingState)
        return;
    music->play();
}

void AudioManager::stopMusic()
{
    wantMusic = false;
    music->stop();
}

void AudioManager::playSfx(QSoundEffect *fx)
{
    if (m_muted || !fx)
        return;
    if (fx->isPlaying())
        fx->stop();
    fx->play();
}

void AudioManager::playShoot(int gunPower)
{
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    static int skip = 0;
    if ((++skip % 3) != 0)
        return;
#endif
    if (gunPower >= 2)
        playSfx(shootNovaSfx);
    else if (gunPower >= 1)
        playSfx(shootPlasmaSfx);
    else
        playSfx(shootSfx);
}
void AudioManager::playExplosion(bool big) { playSfx(big ? explosionBigSfx : explosionSfx); }
void AudioManager::playHit() { playSfx(hitSfx); }
void AudioManager::playPowerUp() { playSfx(powerUpSfx); }
void AudioManager::playShield() { playSfx(shieldSfx); }
void AudioManager::playLevelUp() { playSfx(levelUpSfx); }
void AudioManager::playLose() { playSfx(loseSfx); }
void AudioManager::playCombo() { playSfx(levelUpSfx); }
void AudioManager::playCloneDown() { playSfx(hitSfx); }
void AudioManager::playGraze() { playSfx(powerUpSfx); }

void AudioManager::setMusicDuck(bool ducked)
{
    m_ducked = ducked;
    applyVolume();
}

void AudioManager::setVolume(qreal volume)
{
    m_volume = qBound(0.0, volume, 1.0);
    QSettings settings;
    settings.setValue("audio/volume", m_volume);
    applyVolume();
}

qreal AudioManager::volume() const
{
    return m_volume;
}

void AudioManager::setMusicVolume(qreal volume)
{
    m_musicVolume = qBound(0.0, volume, 1.0);
    QSettings().setValue("audio/music", m_musicVolume);
    applyVolume();
}

void AudioManager::setSfxVolume(qreal volume)
{
    m_sfxVolume = qBound(0.0, volume, 1.0);
    QSettings().setValue("audio/sfx", m_sfxVolume);
    applyVolume();
}

void AudioManager::setSuspended(bool suspended)
{
    if (m_suspended == suspended)
        return;
    m_suspended = suspended;
    if (suspended) {
        if (music->playbackState() == QMediaPlayer::PlayingState)
            music->pause();
    } else if (wantMusic && music->playbackState() != QMediaPlayer::PlayingState) {
        music->play();
    }
}

void AudioManager::setMuted(bool muted)
{
    m_muted = muted;
    QSettings settings;
    settings.setValue("audio/muted", m_muted);
    applyVolume();
}

bool AudioManager::isMuted() const
{
    return m_muted;
}

void AudioManager::applyVolume()
{
    const qreal master = m_muted ? 0.0 : m_volume;
    const qreal v = master * m_sfxVolume;
    audioOutput->setVolume(master * m_musicVolume * (m_ducked ? 0.18 : 0.55));
    shootSfx->setVolume(v * 0.52);
    shootPlasmaSfx->setVolume(v * 0.62);
    shootNovaSfx->setVolume(v * 0.78);
    explosionSfx->setVolume(v * 0.8);
    explosionBigSfx->setVolume(v * 0.9);
    hitSfx->setVolume(v * 0.7);
    powerUpSfx->setVolume(v * 0.75);
    shieldSfx->setVolume(v * 0.7);
    levelUpSfx->setVolume(v * 0.8);
    loseSfx->setVolume(v * 0.85);
}
