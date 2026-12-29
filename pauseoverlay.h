#ifndef PAUSEOVERLAY_H
#define PAUSEOVERLAY_H

#include <QWidget>

class QPushButton;
class QCheckBox;
class QSlider;

class PauseOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit PauseOverlay(QWidget *parent = nullptr);
    void refreshMuteState();
    void refreshControlState();

signals:
    void resumeClicked();
    void menuClicked();
    void muteToggled(bool muted);
    void padsToggled(bool visible);
    void leftHandedToggled(bool on);

private:
    QCheckBox *muteBox = nullptr;
    QCheckBox *padsBox = nullptr;
    QCheckBox *hapticsBox = nullptr;
    QCheckBox *leftBox = nullptr;
    QCheckBox *motionBox = nullptr;
};

#endif
