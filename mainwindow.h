#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsView>
#include <QEvent>
#include <QElapsedTimer>
#include <QPointF>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class Game;
class PauseOverlay;
class GameOverOverlay;
class TouchControls;

class GameView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit GameView(QGraphicsScene *scene, QWidget *parent = nullptr);

protected:
    bool viewportEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

signals:
    void dragAt(const QPointF &scenePos);
    void dragEnded();
    void doubleTapped();
    void viewFitted();

private:
    void noteTouch(QEvent::Type type, const QPointF &viewPos);

    QElapsedTimer tapClock;
    QPointF tapPos;
    QPointF touchPressPos;
    QPointF lastTouchPos;
    bool haveTap = false;
    bool touchMoved = false;
    bool skipReleaseTap = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &playerName, QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void returnToMenu();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onGameOver(int score);
    void onPausedChanged(bool paused);
    void playAgain();
    void goToMenu();

private:
    void setupOverlays();
    void layoutOverlays();
    void applySafeArea();
    bool usingTouchControls() const;

    Ui::MainWindow *ui;
    Game *game = nullptr;
    GameView *view = nullptr;
    PauseOverlay *pauseOverlay = nullptr;
    GameOverOverlay *gameOverOverlay = nullptr;
    TouchControls *touch = nullptr;
    bool safeAreaHooked = false;
    QString playerName;
};

#endif
