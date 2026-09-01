#include "mainwindow.h"
#include "introWindow.h"
#include "highscorestore.h"
#include "audiomanager.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setOrganizationName(QStringLiteral("SkyJet"));
    a.setApplicationName(QStringLiteral("SkyJet"));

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
