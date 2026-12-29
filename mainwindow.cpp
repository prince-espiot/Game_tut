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
#include "diagnostics.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QApplication>
#include <QWindow>
#include <QGuiApplication>
#include <QPainter>
#include <QSizePolicy>
#include <QSettings>
#include <QTimer>
#include <QTouchEvent>
#include <QLineF>
#ifdef STAR_BATTLE_GL_VIEW
#include <QOpenGLWidget>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#endif

namespace {
QString overlayStyle()
{
    QString style = QStringLiteral(
        "QWidget { background-color: rgba(6, 10, 24, 230); color: #ffffff;"
        "  font-family: 'Avenir Next', 'Helvetica Neue', 'Segoe UI', sans-serif; }"
        "QLabel { color: #ffffff; font-size: 18px; font-weight: 600; }"
        "QLabel#overlayTitle { color: #ffffff; font-size: 34px; font-weight: 800; }"
        "QLabel#highlightLabel { color: #7CFF9E; font-size: 18px; font-weight: 700; }"
        "QPushButton { background-color: rgba(8, 18, 42, 240); color: #ffffff;"
        "  border: 2px solid #7ecbff; border-radius: 10px; padding: 12px 18px;"
        "  font-size: 17px; font-weight: 700; min-width: 140px; }"
        "QPushButton:hover { background-color: #1d4f88; color: #ffffff; }"
        "QCheckBox { color: #ffffff; font-size: 16px; font-weight: 600; }"
        "QPushButton#touchMove, QPushButton#touchFire, QPushButton#touchPause, QPushButton#touchMissile {"
        "  background-color: rgba(8, 18, 42, 220); color: #ffffff; border: 2px solid #7ecbff;"
        "  border-radius: 18px; font-size: 18px; font-weight: 800; min-width: 0; padding: 0; }"
        "QPushButton#touchFire { background-color: rgba(180, 50, 40, 220); border-color: #ffb14a; }"
        "QPushButton#touchMissile { background-color: rgba(160, 70, 20, 220); border-color: #ff8a3a;"
        "  font-size: 15px; }"
        "QPushButton#touchPause { background-color: rgba(8, 18, 42, 150); border-color: rgba(126, 203, 255, 140);"
        "  font-size: 15px; border-radius: 14px; }");
#ifdef Q_OS_IOS
    style += QStringLiteral(
        "QPushButton { min-height: 54px; font-size: 20px; padding: 16px 22px; }"
        "QCheckBox { font-size: 18px; min-height: 36px; }");
#endif
    return style;
}

}

GameView::GameView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // On the GL viewport smooth sampling is just GL_LINEAR, so it costs nothing
    // and stops fitInView's non-integer scale from hard-edging every sprite.
    // Raster phone builds keep the cheaper nearest sampling.
#ifdef STAR_BATTLE_GL_VIEW
    setRenderHint(QPainter::SmoothPixmapTransform, true);
#else
    setRenderHint(QPainter::SmoothPixmapTransform, !isPhoneBuild());
#endif
    setRenderHint(QPainter::Antialiasing, false);
    setOptimizationFlag(QGraphicsView::DontSavePainterState, true);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);
    setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
    setFrameShape(QFrame::NoFrame);
    setBackgroundBrush(Qt::black);
    setAlignment(Qt::AlignCenter);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
#ifdef STAR_BATTLE_GL_VIEW
    if (GameConst::ForceRasterViewport) {
        Diag::note(QStringLiteral("GL viewport disabled by ForceRasterViewport;"
                                  " running on the raster engine"));
    } else {
        auto *gl = new QOpenGLWidget;
        // Belt and braces alongside the default format set in main(): without a
        // stencil buffer the GL paint engine cannot clip.
        QSurfaceFormat fmt = gl->format();
        fmt.setStencilBufferSize(8);
        fmt.setDepthBufferSize(24);
        fmt.setSamples(0);
        gl->setFormat(fmt);
        setViewport(gl);
        Diag::note(QStringLiteral("GL viewport requested: stencil %1 depth %2 samples %3")
                       .arg(gl->format().stencilBufferSize())
                       .arg(gl->format().depthBufferSize())
                       .arg(gl->format().samples()));

        // Report what the driver actually granted, plus what the buffers cost.
        // This is the difference between "Qt's binary is big" and "we are
        // allocating a hundred megabytes of framebuffer".
        QObject::connect(gl, &QOpenGLWidget::frameSwapped, gl, [gl]() {
            static bool reported = false;
            if (reported)
                return;
            reported = true;
            if (QOpenGLContext *ctx = gl->context()) {
                const QSurfaceFormat got = ctx->format();
                Diag::note(QStringLiteral("GL context granted: stencil %1 depth %2"
                                          " samples %3 (%4)")
                               .arg(got.stencilBufferSize())
                               .arg(got.depthBufferSize())
                               .arg(got.samples())
                               .arg(got.renderableType() == QSurfaceFormat::OpenGLES
                                        ? QStringLiteral("OpenGL ES") : QStringLiteral("OpenGL")));
                const qreal dpr = gl->devicePixelRatio();
                const qreal wpx = gl->width() * dpr;
                const qreal hpx = gl->height() * dpr;
                const qreal oneBufferMb = wpx * hpx * 4 / (1024.0 * 1024.0);
                const int samples = qMax(1, got.samples());
                Diag::note(QStringLiteral("viewport %1x%2 logical, %3x%4 physical (dpr %5):"
                                          " %6 MB per RGBA buffer, x%7 samples")
                               .arg(gl->width()).arg(gl->height())
                               .arg(wpx).arg(hpx).arg(dpr)
                               .arg(oneBufferMb, 0, 'f', 1).arg(samples));
            }
        });
        viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);
        setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    }
#endif
}

void GameView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    if (Game::instance())
        Game::instance()->adaptToViewport(viewport()->size());
    if (!sceneRect().isEmpty())
        fitInView(sceneRect(), Qt::KeepAspectRatio);
    emit viewFitted();
}

bool GameView::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::TouchBegin
        || event->type() == QEvent::TouchUpdate
        || event->type() == QEvent::TouchEnd
        || event->type() == QEvent::TouchCancel) {
        const auto *touch = static_cast<const QTouchEvent *>(event);
        QPointF viewPos = lastTouchPos;
        if (!touch->points().isEmpty())
            viewPos = touch->points().first().position();
        lastTouchPos = viewPos;
        noteTouch(event->type(), viewPos);
        if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel
            || touch->points().isEmpty()) {
            emit dragEnded();
            return true;
        }
        emit dragAt(mapToScene(viewPos.toPoint()));
        return true;
    }
    return QGraphicsView::viewportEvent(event);
}

void GameView::noteTouch(QEvent::Type type, const QPointF &viewPos)
{
    const int interval = qMax(280, QApplication::doubleClickInterval());
    if (type == QEvent::TouchBegin) {
        touchPressPos = viewPos;
        touchMoved = false;
        if (haveTap && tapClock.isValid() && tapClock.elapsed() <= interval
            && QLineF(tapPos, viewPos).length() <= 56) {
            haveTap = false;
            skipReleaseTap = true;
            emit doubleTapped();
        }
        return;
    }
    if (type == QEvent::TouchUpdate) {
        if (QLineF(touchPressPos, viewPos).length() > 22)
            touchMoved = true;
        return;
    }
    if (type != QEvent::TouchEnd)
        return;
    if (skipReleaseTap) {
        skipReleaseTap = false;
        haveTap = false;
        return;
    }
    if (touchMoved || QLineF(touchPressPos, viewPos).length() > 28)
        return;
    haveTap = true;
    tapPos = viewPos;
    tapClock.restart();
}

void GameView::keyPressEvent(QKeyEvent *event)
{
    event->ignore();
}

void GameView::keyReleaseEvent(QKeyEvent *event)
{
    event->ignore();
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

void GameView::mouseDoubleClickEvent(QMouseEvent *event)
{
    QGraphicsView::mouseDoubleClickEvent(event);
    emit doubleTapped();
}

MainWindow::MainWindow(const QString &playerName, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , playerName(playerName)
{
    ui->setupUi(this);
    setWindowTitle(QStringLiteral("Star Battle"));
    setStyleSheet(overlayStyle());
#ifndef Q_OS_IOS
    setFixedSize(620, 860);
    setWindowFlag(Qt::WindowMaximizeButtonHint, false);
#endif

    game = new Game(this);
    view = new GameView(game->scene(), this);
    setCentralWidget(view);
    menuBar()->hide();
    statusBar()->hide();

    setupOverlays();

    connect(view, &GameView::viewFitted, this, [this]() { applySafeArea(); });
    connect(game, &Game::gameOver, this, &MainWindow::onGameOver);
    connect(game, &Game::pausedChanged, this, &MainWindow::onPausedChanged);
    // Pause automatically when the app loses the foreground (phone call, app switch,
    // lock screen, Mission Control...). Resuming stays a deliberate player action.
    connect(qApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive && game->isRunning() && !game->isPaused())
            game->pause();
    });
    connect(view, &GameView::dragAt, this, [this](const QPointF &pos) {
        if (game->isRunning() && !game->isPaused() && game->player())
            game->player()->setTargetPos(pos + QPointF(0, -64));
    });
    connect(view, &GameView::dragEnded, this, [this]() {
        if (game->player())
            game->player()->clearTarget();
    });
    connect(view, &GameView::doubleTapped, this, [this]() {
        if (game->isRunning() && !game->isPaused() && game->player())
            game->player()->fireMissile();
    });
    connect(ui->actionQuit, &QAction::triggered, this, &MainWindow::goToMenu);

    Diag::breadcrumb(QStringLiteral("MainWindow ready, starting game"));
    game->start();
    if (game->player()) {
        game->player()->setAutoFire(usesTouchUi()
            && QSettings().value(QStringLiteral("touch/autoFire"), true).toBool());
    }
    game->adaptToViewport(view->viewport()->size());
    view->fitInView(game->scene()->sceneRect(), Qt::KeepAspectRatio);
    view->setFocus();
    layoutOverlays();
    if (touch && touch->isActive())
        QTimer::singleShot(400, touch, &TouchControls::showHint);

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
    connect(pauseOverlay, &PauseOverlay::leftHandedToggled, this, [this](bool on) {
        if (touch)
            touch->setLeftHanded(on);
    });
    connect(pauseOverlay, &PauseOverlay::padsToggled, this, [this](bool visible) {
        if (touch)
            touch->setPadsVisible(visible);
    });

    gameOverOverlay = new GameOverOverlay(view);
    gameOverOverlay->hide();
    connect(gameOverOverlay, &GameOverOverlay::playAgainClicked, this, &MainWindow::playAgain);
    connect(gameOverOverlay, &GameOverOverlay::menuClicked, this, &MainWindow::goToMenu);

    touch = new TouchControls(view);
    touch->setActive(usingTouchControls());
    touch->setPadsVisible(QSettings().value(QStringLiteral("touch/showPads"), true).toBool());
    connect(touch, &TouchControls::analogMoved, this, [this](qreal nx, qreal ny) {
        if (game->player())
            game->player()->setAnalogMove(nx, ny);
    });
    connect(touch, &TouchControls::fireChanged, this, [this](bool on) {
        if (game->player())
            game->player()->setFiring(on);
    });
    connect(touch, &TouchControls::missileChanged, this, [this](bool on) {
        if (game->player())
            game->player()->setMissileWanted(on);
    });
    connect(touch, &TouchControls::pauseClicked, game, &Game::togglePause);
}

bool MainWindow::usingTouchControls() const
{
    return usesTouchUi();
}

void MainWindow::applySafeArea()
{
    QMargins insets; // device pixels relative to this window: notch, Dynamic Island, home indicator
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    if (QWindow *handle = windowHandle()) {
        if (!safeAreaHooked) {
            safeAreaHooked = true;
            connect(handle, &QWindow::safeAreaMarginsChanged, this, [this]() { applySafeArea(); });
        }
        insets = handle->safeAreaMargins();
    }
#endif
    // The HUD lives in scene units; convert using the view's current fit scale.
    // Skip the placeholder-sized layout passes that happen before the window is real.
    if (view->width() < 200 || view->height() < 200)
        return;
    const qreal scale = view->transform().m11();
    game->setSafeAreaTop(scale > 0 ? insets.top() / scale : 0);
    if (touch)
        touch->reposition(view->size(), insets);
}

void MainWindow::layoutOverlays()
{
    pauseOverlay->setGeometry(view->rect());
    gameOverOverlay->setGeometry(view->rect());
    applySafeArea();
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
    if (event->key() == Qt::Key_Shift || event->key() == Qt::Key_Z) {
        if (game->isRunning() && !game->isPaused())
            game->triggerOverdrive();
        event->accept();
        return;
    }
    if (game->player() && game->isRunning() && !game->isPaused())
        game->player()->handleKeyPress(event);
    event->accept();
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (game->player())
        game->player()->handleKeyRelease(event);
    event->accept();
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
    gameOverOverlay->setResults(score, best, score > previousBest, game->runMedalsText());
    gameOverOverlay->show();
    gameOverOverlay->raise();
    pauseOverlay->hide();
}

void MainWindow::onPausedChanged(bool paused)
{
    if (gameOverOverlay->isVisible())
        return;
    pauseOverlay->refreshMuteState();
    pauseOverlay->refreshControlState();
    pauseOverlay->setVisible(paused);
    if (paused)
        pauseOverlay->raise();
    else
        view->setFocus();
}

void MainWindow::playAgain()
{
    gameOverOverlay->hide();
    game->restart();
    if (game->player()) {
        game->player()->setAutoFire(usesTouchUi()
            && QSettings().value(QStringLiteral("touch/autoFire"), true).toBool());
    }
    view->setFocus();
}

void MainWindow::goToMenu()
{
    close();
}
