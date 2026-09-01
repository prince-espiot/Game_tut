#ifndef INTROWINDOW_H
#define INTROWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class QLineEdit;
class QTableWidget;
class QSlider;
class QCheckBox;
class QLabel;

class IntroWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit IntroWindow(QWidget *parent = nullptr);

signals:
    void startGameSignal(const QString &playerName);

public slots:
    void showTitle();

private slots:
    void onPlayClicked();
    void onStartClicked();
    void onHighScoresClicked();
    void onSettingsClicked();
    void onVolumeChanged(int value);
    void onMuteToggled(bool muted);

private:
    void refreshHighScores();
    void refreshSettings();

    QStackedWidget *stack = nullptr;
    QLineEdit *nameEdit = nullptr;
    QTableWidget *scoresTable = nullptr;
    QSlider *volumeSlider = nullptr;
    QCheckBox *muteBox = nullptr;
    QLabel *volumeValue = nullptr;
};

#endif
