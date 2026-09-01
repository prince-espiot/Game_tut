#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "game.h"
#include "player.h"
#include "pauseoverlay.h"
#include "gameoveroverlay.h"
#include "touchcontrols.h"
#include "audiomanager.h"
#include "highscorestore.h"
#include "constants.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QApplication>
#include <QPainter>

namespace {
const QString overlayStyle = QStringLiteral(
    "QWidget { background-color: rgba(8, 12, 24, 220); color: white; font-family: Arial; }"
    "QLabel#overlayTitle { color: #e8c547; font-size: 34px; font-weight: 800; }"
    "QLabel#highlightLabel { color: #7CFF9E; font-size: 18px; font-weight: 700; }"
    "QPushButton { background-color: #1a3a5c; color: white; border: 1px solid #3d6d9a;"
    "  border-radius: 10px; padding: 12px 18px; font-size: 16px; min-width: 180px; }"
    "QPushButton:hover { background-color: #25507c; }"
    "QCheckBox { font-size: 15px; }"
    "QPushButton#touchMove, QPushButton#touchFire, QPushButton#touchPause {"
    "  background-color: rgba(26, 58, 92, 180); color: white; border: 2px solid #e8c547;"
    "  border-radius: 18px; font-size: 18px; font-weight: 800; min-width: 0; padding: 0; }"
    "QPushButton#touchFire { background-color: rgba(180, 50, 40, 190); }");
}

GameView::GameView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setFrameShape(QFrame::NoFrame);
    setBackgroundBrush(Qt::black);
    setAlignment(Qt::AlignCenter);
    setFocusPolicy(Qt::StrongFocus);
}

void GameView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(sceneRect(), Qt::KeepAspectRatio);
}

void GameView::mousePressEvent(QMouseEvent *event)
{
    QGraphicsView::mousePressEvent(event);
    emit dragAt(mapToScene(event->pos()));
}

void GameView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);
    if (event->buttons() & Qt::LeftButton)
        emit dragAt(mapToScene(event->pos()));
}

void GameView::mouseReleaseEvent(QMouseEvent *event)
{
    QGraphicsView::mouseReleaseEvent(event);
    emit dragEnded();
}

MainWindow::MainWindow(const QString &playerName, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , playerName(playerName)
{
    ui->setupUi(this);
    setWindowTitle(QStringLiteral("Sky Jet"));
    setStyleSheet(overlayStyle);
    setMinimumSize(360, 520);
    resize(620, 860);

    game = new Game(this);
    view = new GameView(game->scene(), this);
    setCentralWidget(view);
    menuBar()->hide();
    statusBar()->hide();

    setupOverlays();

    connect(game, &Game::gameOver, this, &MainWindow::onGameOver);
    connect(game, &Game::pausedChanged, this, &MainWindow::onPausedChanged);
    connect(game, &Game::shakeUpdated, this, &MainWindow::applyShake);
    connect(view, &GameView::dragAt, this, [this](const QPointF &pos) {
        if (game->isRunning() && !game->isPaused() && game->player())
            game->player()->setTargetPos(pos);
    });
    connect(view, &GameView::dragEnded, this, [this]() {
        if (game->player())
            game->player()->clearTarget();
    });
    connect(ui->actionQuit, &QAction::triggered, this, &MainWindow::goToMenu);

    game->start();
    view->setFocus();
    layoutOverlays();

#ifdef Q_OS_IOS
    showFullScreen();
#endif
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupOverlays()
{
    pauseOverlay = new PauseOverlay(view);
    pauseOverlay->hide();
    connect(pauseOverlay, &PauseOverlay::resumeClicked, game, &Game::resume);
    connect(pauseOverlay, &PauseOverlay::menuClicked, this, &MainWindow::goToMenu);
    connect(pauseOverlay, &PauseOverlay::muteToggled, this, [](bool muted) {
        AudioManager::instance().setMuted(muted);
    });

    gameOverOverlay = new GameOverOverlay(view);
    gameOverOverlay->hide();
    connect(gameOverOverlay, &GameOverOverlay::playAgainClicked, this, &MainWindow::playAgain);
    connect(gameOverOverlay, &GameOverOverlay::menuClicked, this, &MainWindow::goToMenu);

    touch = new TouchControls(view);
    touch->setMovementVisible(usingTouchControls());
    connect(touch, &TouchControls::moveLeftChanged, this, [this](bool on) {
        if (game->player()) game->player()->setMovingLeft(on);
    });
    connect(touch, &TouchControls::moveRightChanged, this, [this](bool on) {
        if (game->player()) game->player()->setMovingRight(on);
    });
    connect(touch, &TouchControls::fireChanged, this, [this](bool on) {
        if (game->player()) game->player()->setFiring(on);
    });
    connect(touch, &TouchControls::pauseClicked, game, &Game::togglePause);
}

bool MainWindow::usingTouchControls() const
{
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    return true;
#else
    return false;
#endif
}

void MainWindow::layoutOverlays()
{
    const QSize size = view->size();
    pauseOverlay->setGeometry(view->rect());
    gameOverOverlay->setGeometry(view->rect());
    touch->reposition(size);
    pauseOverlay->raise();
    gameOverOverlay->raise();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    layoutOverlays();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_P) {
        if (!gameOverOverlay->isVisible())
            game->togglePause();
        return;
    }
    if (game->player() && game->isRunning() && !game->isPaused())
        game->player()->handleKeyPress(event);
    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (game->player())
        game->player()->handleKeyRelease(event);
    QMainWindow::keyReleaseEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    emit returnToMenu();
    QMainWindow::closeEvent(event);
}

void MainWindow::onGameOver(int score)
{
    const int previousBest = HighScoreStore::instance().bestScore();
    HighScoreStore::instance().addScore(playerName, score);
    const int best = qMax(previousBest, score);
    gameOverOverlay->setResults(score, best, score > previousBest);
    gameOverOverlay->show();
    gameOverOverlay->raise();
    pauseOverlay->hide();
}

void MainWindow::onPausedChanged(bool paused)
{
    if (gameOverOverlay->isVisible())
        return;
    pauseOverlay->refreshMuteState();
    pauseOverlay->setVisible(paused);
    if (paused)
        pauseOverlay->raise();
    else
        view->setFocus();
}

void MainWindow::applyShake()
{
    view->fitInView(game->scene()->sceneRect(), Qt::KeepAspectRatio);
}

void MainWindow::playAgain()
{
    gameOverOverlay->hide();
    game->restart();
    view->setFocus();
}

void MainWindow::goToMenu()
{
    close();
}
