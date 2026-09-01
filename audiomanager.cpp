#include "audiomanager.h"

#include <QSettings>
#include <QUrl>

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

    audioOutput = new QAudioOutput(this);
    music = new QMediaPlayer(this);
    music->setAudioOutput(audioOutput);
    music->setSource(QUrl(QStringLiteral("qrc:/sounds/DZ.mp3")));
    music->setLoops(QMediaPlayer::Infinite);

    shootSfx = new QSoundEffect(this);
    shootSfx->setSource(QUrl(QStringLiteral("qrc:/sounds/gun-gunshot-01.wav")));

    explosionSfx = new QSoundEffect(this);
    explosionSfx->setSource(QUrl(QStringLiteral("qrc:/sounds/gun-gunshot-01.wav")));

    applyVolume();
}

void AudioManager::playMusic()
{
    if (music->playbackState() != QMediaPlayer::PlayingState)
        music->play();
}

void AudioManager::stopMusic()
{
    music->stop();
}

void AudioManager::playShoot()
{
    if (m_muted)
        return;
    if (shootSfx->isPlaying())
        shootSfx->stop();
    shootSfx->play();
}

void AudioManager::playExplosion()
{
    if (m_muted)
        return;
    if (explosionSfx->isPlaying())
        explosionSfx->stop();
    explosionSfx->play();
}

void AudioManager::playHit()
{
    playExplosion();
}

void AudioManager::playPowerUp()
{
    playShoot();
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
    const qreal v = m_muted ? 0.0 : m_volume;
    audioOutput->setVolume(v);
    shootSfx->setVolume(v * 0.7);
    explosionSfx->setVolume(v * 0.85);
}
