#ifndef PAUSEOVERLAY_H
#define PAUSEOVERLAY_H

#include <QWidget>

class QPushButton;
class QCheckBox;

class PauseOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit PauseOverlay(QWidget *parent = nullptr);
    void refreshMuteState();

signals:
    void resumeClicked();
    void menuClicked();
    void muteToggled(bool muted);

private:
    QCheckBox *muteBox = nullptr;
};

#endif
