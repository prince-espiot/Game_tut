#ifndef GAMEOVEROVERLAY_H
#define GAMEOVEROVERLAY_H

#include <QWidget>

class QLabel;
class QGraphicsOpacityEffect;

class GameOverOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit GameOverOverlay(QWidget *parent = nullptr);
    void setResults(int score, int best, bool isNewBest, const QString &medals = QString());

signals:
    void playAgainClicked();
    void menuClicked();

protected:
    void showEvent(QShowEvent *event) override;

private:
    QLabel *scoreLabel = nullptr;
    QLabel *bestLabel = nullptr;
    QLabel *newBestLabel = nullptr;
    QLabel *medalsLabel = nullptr;
    QGraphicsOpacityEffect *fade = nullptr;
};

#endif
