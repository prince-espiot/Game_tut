#ifndef GAMEOVEROVERLAY_H
#define GAMEOVEROVERLAY_H

#include <QWidget>

class QLabel;

class GameOverOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit GameOverOverlay(QWidget *parent = nullptr);
    void setResults(int score, int best, bool isNewBest);

signals:
    void playAgainClicked();
    void menuClicked();

private:
    QLabel *scoreLabel = nullptr;
    QLabel *bestLabel = nullptr;
    QLabel *newBestLabel = nullptr;
};

#endif
