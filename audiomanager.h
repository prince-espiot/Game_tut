#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QSoundEffect>

class AudioManager : public QObject
{
    Q_OBJECT
public:
    static AudioManager &instance();

    void playMusic();
    void stopMusic();
    void playShoot();
    void playExplosion();
    void playHit();
    void playPowerUp();

    void setVolume(qreal volume);
    qreal volume() const;
    void setMuted(bool muted);
    bool isMuted() const;

private:
    explicit AudioManager(QObject *parent = nullptr);
    void applyVolume();

    QMediaPlayer *music = nullptr;
    QAudioOutput *audioOutput = nullptr;
    QSoundEffect *shootSfx = nullptr;
    QSoundEffect *explosionSfx = nullptr;
    qreal m_volume = 0.4;
    bool m_muted = false;
};

#endif
