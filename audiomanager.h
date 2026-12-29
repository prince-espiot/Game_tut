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
    void playShoot(int gunPower = 0);
    void playExplosion(bool big = false);
    void playHit();
    void playPowerUp();
    void playShield();
    void playLevelUp();
    void playLose();
    void playCombo();
    void playCloneDown();
    void playGraze();
    void setMusicDuck(bool ducked);

    void setVolume(qreal volume);
    qreal volume() const;
    void setMusicVolume(qreal volume);
    qreal musicVolume() const { return m_musicVolume; }
    void setSfxVolume(qreal volume);
    qreal sfxVolume() const { return m_sfxVolume; }
    // Called when the app leaves/returns to the foreground: music pauses, nothing plays in the background.
    void setSuspended(bool suspended);
    void setMuted(bool muted);
    bool isMuted() const;

private:
    explicit AudioManager(QObject *parent = nullptr);
    void applyVolume();
    void playSfx(QSoundEffect *fx);
    void bindMusicSource();

    QMediaPlayer *music = nullptr;
    QAudioOutput *audioOutput = nullptr;
    QSoundEffect *shootSfx = nullptr;
    QSoundEffect *shootPlasmaSfx = nullptr;
    QSoundEffect *shootNovaSfx = nullptr;
    QSoundEffect *explosionSfx = nullptr;
    QSoundEffect *explosionBigSfx = nullptr;
    QSoundEffect *hitSfx = nullptr;
    QSoundEffect *powerUpSfx = nullptr;
    QSoundEffect *shieldSfx = nullptr;
    QSoundEffect *levelUpSfx = nullptr;
    QSoundEffect *loseSfx = nullptr;
    qreal m_volume = 0.4;
    qreal m_musicVolume = 1.0;
    qreal m_sfxVolume = 1.0;
    bool m_suspended = false;
    bool m_muted = false;
    bool m_ducked = false;
    bool wantMusic = false;
};

#endif
