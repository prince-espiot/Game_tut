#include "mainwindow.h"
#include "introWindow.h"
#include "highscorestore.h"
#include "audiomanager.h"
#include "constants.h"
#include "diagnostics.h"

#include <QApplication>
#include <QSurfaceFormat>
#include <QFontDatabase>
#include <QPixmapCache>
#include <QFont>

int main(int argc, char *argv[])
{
    // Qt's OpenGL paint engine clips and fills complex paths (rounded rects,
    // ellipses, non-rectangular clips) using the stencil buffer. The default
    // surface format does not ask for one, so on the GL viewport every such
    // fill logged "attempted to use stencil test without requesting a stencil
    // buffer" and the clip silently failed. Must be set before the first
    // context is created, hence before QApplication.
#ifdef STAR_BATTLE_GL_VIEW
    {
        QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
        fmt.setStencilBufferSize(8);
        fmt.setDepthBufferSize(24);
        // Say no to multisampling explicitly. Left unspecified the driver may
        // pick MSAA, which multiplies every full-screen buffer by the sample
        // count - on a 3x phone screen that is tens of megabytes for antialiasing
        // this game does not use (the view runs with Antialiasing off).
        fmt.setSamples(0);
        QSurfaceFormat::setDefaultFormat(fmt);
    }
#endif

    QApplication a(argc, argv);
    a.setOrganizationName(QStringLiteral("StarBattle"));
    a.setApplicationName(QStringLiteral("Star Battle"));
    // Needs the app name set first: the log lives in the per-app data dir.
    Diag::install();
    // Sprite atlas ceiling. Phones get the smaller budget: exceeding it there
    // means the OS kills the process rather than just swapping.
    QPixmapCache::setCacheLimit(isPhoneBuild() ? 12 * 1024 : 49 * 1024);
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/kenvector_future.ttf"));
    a.setFont(uiFont(16, QFont::DemiBold));

    HighScoreStore::instance().init();
    AudioManager::instance();

    auto *intro = new IntroWindow;
    intro->setAttribute(Qt::WA_DeleteOnClose, false);
    intro->show();

    QObject::connect(intro, &IntroWindow::startGameSignal, intro, [intro](const QString &name) {
        auto *window = new MainWindow(name);
        window->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(window, &MainWindow::returnToMenu, intro, [intro]() {
            intro->showTitle();
            intro->show();
        });
        window->show();
    });

    return a.exec();
}
