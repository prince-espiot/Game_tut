#include "introWindow.h"
#include "audiomanager.h"
#include "highscorestore.h"
#include "constants.h"

#include <QStackedWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QSlider>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QSettings>
#include <QApplication>
#include <QDateTime>
#include <QTimer>
#include <QPainter>
#include <QVector>
#include <QRandomGenerator>
#include <QPixmap>
#include <QSizePolicy>
#include <QtMath>

namespace {
class TitleFxWidget : public QWidget
{
public:
    explicit TitleFxWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_TranslucentBackground);
        const QStringList paths = {
            QStringLiteral(":/studio/player.png"),
            QStringLiteral(":/studio/enemy_normal.png"),
            QStringLiteral(":/studio/enemy_fast.png"),
            QStringLiteral(":/studio/star1.png"),
            QStringLiteral(":/studio/star2.png"),
            QStringLiteral(":/studio/star3.png"),
        };
        for (int i = 0; i < 10; ++i) {
            Flyer f;
            const int kind = i < 3 ? i : (3 + QRandomGenerator::global()->bounded(3));
            const int size = (kind < 3) ? 42 : 16;
            f.pix = scaledPixmap(paths[kind], size, size);
            f.x = QRandomGenerator::global()->bounded(420);
            f.y = QRandomGenerator::global()->bounded(720);
            f.speed = (kind < 3) ? 1.1 + QRandomGenerator::global()->bounded(20) / 10.0
                                 : 0.5 + QRandomGenerator::global()->bounded(12) / 10.0;
            flyers.push_back(f);
        }
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            for (Flyer &f : flyers) {
                f.y += f.speed;
                if (height() > 0 && f.y > height()) {
                    f.y = -f.pix.height();
                    f.x = width() > 8 ? QRandomGenerator::global()->bounded(width() - 8) : 0;
                }
            }
            update();
        });
        timer->start(33);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setOpacity(0.18);
        for (const Flyer &f : flyers)
            painter.drawPixmap(QPointF(f.x, f.y), f.pix);
    }

private:
    struct Flyer {
        QPixmap pix;
        qreal x = 0;
        qreal y = 0;
        qreal speed = 1;
    };
    QVector<Flyer> flyers;
};

QString menuStyle()
{
    QString style = QStringLiteral(
        "QWidget { background-color: #070814; background-image: url(:/studio/bg_menu.png);"
        "  color: #ffffff; font-family: 'Avenir Next', 'Helvetica Neue', 'Segoe UI', sans-serif; }"
        "QLabel { color: #ffffff; font-size: 16px; font-weight: 600; }"
        "QLabel#title { color: #ffffff; font-size: 42px; font-weight: 800; }"
        "QLabel#subtitle { color: #e8f1ff; font-size: 17px; font-weight: 600; }"
        "QPushButton { background-color: rgba(8, 18, 42, 235); color: #ffffff;"
        "  border: 2px solid #7ecbff; border-radius: 10px; padding: 14px 22px;"
        "  font-size: 17px; font-weight: 700; min-width: 160px; max-width: 360px; }"
        "QPushButton:hover { background-color: #1d4f88; border-color: #d6f0ff; color: #ffffff; }"
        "QPushButton:pressed { background-color: #e8c547; color: #0b1220; }"
        "QLineEdit, QTableWidget, QSlider { background: rgba(6, 12, 28, 235);"
        "  border: 2px solid #7ecbff; border-radius: 8px; padding: 10px; color: #ffffff;"
        "  font-size: 16px; font-weight: 600; }"
        "QHeaderView::section { background: #12345a; color: #ffffff; padding: 8px; border: none;"
        "  font-size: 15px; font-weight: 700; }"
        "QCheckBox { color: #ffffff; font-size: 16px; font-weight: 600; spacing: 8px; }"
        "QTableWidget { font-size: 15px; font-weight: 600; color: #ffffff; }");
#ifdef Q_OS_IOS
    style += QStringLiteral(
        "QPushButton { min-height: 54px; font-size: 20px; min-width: 240px; padding: 16px 24px; }"
        "QLineEdit { min-height: 50px; font-size: 18px; }"
        "QSlider::groove:horizontal { height: 10px; }"
        "QSlider::handle:horizontal { width: 28px; height: 28px; margin: -10px 0; border-radius: 14px;"
        "  background: #7ecbff; }"
        "QCheckBox { font-size: 18px; min-height: 40px; }"
        "QLabel#title { font-size: 40px; }");
#endif
    return style;
}
}

IntroWindow::IntroWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Star Battle"));
#ifndef Q_OS_IOS
    setFixedSize(620, 860);
    setWindowFlag(Qt::WindowMaximizeButtonHint, false);
#endif
    setStyleSheet(menuStyle());

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    auto makeBack = [](const QString &text = QStringLiteral("Back")) {
        return new QPushButton(text);
    };

    auto *titlePage = new QWidget;
    auto *fx = new TitleFxWidget(titlePage);
    auto *titleLayout = new QVBoxLayout(titlePage);
    titleLayout->setAlignment(Qt::AlignCenter);
    titleLabel = new QLabel(QStringLiteral("STAR BATTLE"));
    titleLabel->setObjectName(QStringLiteral("title"));
    titleLabel->setAlignment(Qt::AlignCenter);
    auto *subtitle = new QLabel(usesTouchUi()
                                   ? QStringLiteral("Drag to fly  •  double-tap missiles  •  3 sectors")
                                   : QStringLiteral("Double-click or X  missile  •  3 sectors"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    dailyLabel = new QLabel;
    dailyLabel->setObjectName(QStringLiteral("subtitle"));
    dailyLabel->setAlignment(Qt::AlignCenter);
    dailyLabel->setWordWrap(true);
    medalsLabel = new QLabel;
    medalsLabel->setObjectName(QStringLiteral("subtitle"));
    medalsLabel->setAlignment(Qt::AlignCenter);
    medalsLabel->setWordWrap(true);
    auto *playBtn = new QPushButton(QStringLiteral("Play"));
    auto *scoresBtn = new QPushButton(QStringLiteral("High Scores"));
    auto *settingsBtn = new QPushButton(QStringLiteral("Settings"));
    auto *quitBtn = new QPushButton(QStringLiteral("Quit"));
    titleLayout->addStretch();
    titleLayout->addWidget(titleLabel);
    titleLayout->addWidget(subtitle);
    titleLayout->addWidget(dailyLabel);
    titleLayout->addWidget(medalsLabel);
    titleLayout->addSpacing(28);
    titleLayout->addWidget(playBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(scoresBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(settingsBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(quitBtn, 0, Qt::AlignCenter);
    titleLayout->addStretch();
    fx->lower();

    titlePulse = new QTimer(this);
    connect(titlePulse, &QTimer::timeout, this, [this]() {
        titlePhase += 0.09;
        const int extra = qRound(2.5 * (0.5 + 0.5 * qSin(titlePhase)));
        const int glow = 180 + qRound(50 * (0.5 + 0.5 * qSin(titlePhase * 1.3)));
        titleLabel->setStyleSheet(QStringLiteral(
                                      "color: rgb(255, 255, %1); font-size: %2px; font-weight: 800;"
                                      "font-family: 'Avenir Next', 'Helvetica Neue', 'Segoe UI', sans-serif;")
                                      .arg(glow)
                                      .arg(42 + extra));
    });
    titlePulse->start(40);

    auto *pageFilter = new QTimer(this);
    connect(pageFilter, &QTimer::timeout, this, [titlePage, fx]() {
        fx->setGeometry(titlePage->rect());
        fx->lower();
    });
    pageFilter->start(200);

    // Name
    auto *namePage = new QWidget;
    auto *nameLayout = new QVBoxLayout(namePage);
    nameLayout->setAlignment(Qt::AlignCenter);
    auto *nameTitle = new QLabel(QStringLiteral("Pilot name"));
    nameTitle->setObjectName(QStringLiteral("title"));
    nameTitle->setAlignment(Qt::AlignCenter);
    nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText(QStringLiteral("Enter your name"));
    nameEdit->setMaximumWidth(usesTouchUi() ? 360 : 280);
    nameEdit->setMinimumHeight(usesTouchUi() ? 50 : 36);
    nameEdit->setAlignment(Qt::AlignCenter);
    auto *startBtn = new QPushButton(QStringLiteral("Start Game"));
    auto *nameBack = makeBack();
    nameLayout->addStretch();
    nameLayout->addWidget(nameTitle);
    nameLayout->addSpacing(12);
    nameLayout->addWidget(nameEdit, 0, Qt::AlignCenter);
    nameLayout->addSpacing(16);
    nameLayout->addWidget(startBtn, 0, Qt::AlignCenter);
    nameLayout->addWidget(nameBack, 0, Qt::AlignCenter);
    nameLayout->addStretch();

    // High scores
    auto *scorePage = new QWidget;
    auto *scoreLayout = new QVBoxLayout(scorePage);
    auto *scoreTitle = new QLabel(QStringLiteral("HIGH SCORES"));
    scoreTitle->setObjectName(QStringLiteral("title"));
    scoreTitle->setAlignment(Qt::AlignCenter);
    scoresTable = new QTableWidget(0, 3);
    scoresTable->setHorizontalHeaderLabels({QStringLiteral("#"), QStringLiteral("Pilot"), QStringLiteral("Score")});
    scoresTable->horizontalHeader()->setStretchLastSection(true);
    scoresTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    scoresTable->verticalHeader()->setVisible(false);
    scoresTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    scoresTable->setSelectionMode(QAbstractItemView::NoSelection);
    auto *scoreBack = makeBack();
    scoreLayout->addWidget(scoreTitle);
    scoreLayout->addWidget(scoresTable);
    scoreLayout->addWidget(scoreBack, 0, Qt::AlignCenter);

    // Settings
    auto *settingsPage = new QWidget;
    auto *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setAlignment(Qt::AlignCenter);
    auto *settingsTitle = new QLabel(QStringLiteral("SETTINGS"));
    settingsTitle->setObjectName(QStringLiteral("title"));
    settingsTitle->setAlignment(Qt::AlignCenter);
    volumeSlider = new QSlider(Qt::Horizontal);
    volumeSlider->setRange(0, 100);
    volumeSlider->setMaximumWidth(usesTouchUi() ? 340 : 280);
    volumeSlider->setMinimumHeight(usesTouchUi() ? 36 : 22);
    volumeValue = new QLabel;
    volumeValue->setAlignment(Qt::AlignCenter);
    muteBox = new QCheckBox(QStringLiteral("Mute"));
    autoFireBox = new QCheckBox(QStringLiteral("Auto-fire on touch"));
    padsBox = new QCheckBox(QStringLiteral("On-screen controls"));
    auto *settingsBack = makeBack();
    settingsLayout->addStretch();
    settingsLayout->addWidget(settingsTitle);
    settingsLayout->addSpacing(18);
    settingsLayout->addWidget(new QLabel(QStringLiteral("Volume")), 0, Qt::AlignCenter);
    settingsLayout->addWidget(volumeSlider, 0, Qt::AlignCenter);
    settingsLayout->addWidget(volumeValue);
    settingsLayout->addWidget(muteBox, 0, Qt::AlignCenter);
    settingsLayout->addWidget(autoFireBox, 0, Qt::AlignCenter);
    settingsLayout->addWidget(padsBox, 0, Qt::AlignCenter);
    settingsLayout->addSpacing(16);
    settingsLayout->addWidget(settingsBack, 0, Qt::AlignCenter);
    settingsLayout->addStretch();

    stack->addWidget(titlePage);
    stack->addWidget(namePage);
    stack->addWidget(scorePage);
    stack->addWidget(settingsPage);

    connect(playBtn, &QPushButton::clicked, this, &IntroWindow::onPlayClicked);
    connect(scoresBtn, &QPushButton::clicked, this, &IntroWindow::onHighScoresClicked);
    connect(settingsBtn, &QPushButton::clicked, this, &IntroWindow::onSettingsClicked);
    connect(quitBtn, &QPushButton::clicked, qApp, &QApplication::quit);
    connect(startBtn, &QPushButton::clicked, this, &IntroWindow::onStartClicked);
    connect(nameBack, &QPushButton::clicked, this, &IntroWindow::showTitle);
    connect(scoreBack, &QPushButton::clicked, this, &IntroWindow::showTitle);
    connect(settingsBack, &QPushButton::clicked, this, &IntroWindow::showTitle);
    connect(volumeSlider, &QSlider::valueChanged, this, &IntroWindow::onVolumeChanged);
    connect(muteBox, &QCheckBox::toggled, this, &IntroWindow::onMuteToggled);
    connect(autoFireBox, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue(QStringLiteral("touch/autoFire"), on);
    });
    connect(padsBox, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue(QStringLiteral("touch/showPads"), on);
    });

    QSettings settings;
    nameEdit->setText(settings.value(QStringLiteral("player/name"), QStringLiteral("Pilot")).toString());
    HighScoreStore::instance().init();
    dailyLabel->setText(QStringLiteral("Today: %1   •   Target %2")
                            .arg(GameConst::dailyModName())
                            .arg(GameConst::dailyScoreTarget()));
    medalsLabel->setText(GameConst::medalsSummary());
    AudioManager::instance().playMusic();
#ifdef Q_OS_IOS
    showFullScreen();
#endif
}

void IntroWindow::showTitle()
{
    dailyLabel->setText(QStringLiteral("Today: %1   •   Target %2")
                            .arg(GameConst::dailyModName())
                            .arg(GameConst::dailyScoreTarget()));
    medalsLabel->setText(GameConst::medalsSummary());
    stack->setCurrentIndex(0);
}

void IntroWindow::onPlayClicked()
{
    stack->setCurrentIndex(1);
    nameEdit->setFocus();
    nameEdit->selectAll();
}

void IntroWindow::onStartClicked()
{
    QString name = nameEdit->text().trimmed();
    if (name.isEmpty())
        name = QStringLiteral("Pilot");
    QSettings settings;
    settings.setValue(QStringLiteral("player/name"), name);
    emit startGameSignal(name);
    hide();
}

void IntroWindow::onHighScoresClicked()
{
    refreshHighScores();
    stack->setCurrentIndex(2);
}

void IntroWindow::onSettingsClicked()
{
    refreshSettings();
    stack->setCurrentIndex(3);
}

void IntroWindow::onVolumeChanged(int value)
{
    AudioManager::instance().setVolume(value / 100.0);
    volumeValue->setText(QStringLiteral("%1%").arg(value));
}

void IntroWindow::onMuteToggled(bool muted)
{
    AudioManager::instance().setMuted(muted);
}

void IntroWindow::refreshHighScores()
{
    const auto scores = HighScoreStore::instance().topScores(10);
    scoresTable->setRowCount(int(scores.size()));
    for (int i = 0; i < scores.size(); ++i) {
        auto *rank = new QTableWidgetItem(QString::number(i + 1));
        auto *name = new QTableWidgetItem(scores[i].name);
        auto *score = new QTableWidgetItem(QString::number(scores[i].score));
        rank->setTextAlignment(Qt::AlignCenter);
        score->setTextAlignment(Qt::AlignCenter);
        scoresTable->setItem(i, 0, rank);
        scoresTable->setItem(i, 1, name);
        scoresTable->setItem(i, 2, score);
    }
}

void IntroWindow::refreshSettings()
{
    volumeSlider->blockSignals(true);
    muteBox->blockSignals(true);
    const int vol = qRound(AudioManager::instance().volume() * 100);
    volumeSlider->setValue(vol);
    volumeValue->setText(QStringLiteral("%1%").arg(vol));
    muteBox->setChecked(AudioManager::instance().isMuted());
    autoFireBox->setChecked(QSettings().value(QStringLiteral("touch/autoFire"), true).toBool());
    padsBox->setChecked(QSettings().value(QStringLiteral("touch/showPads"), true).toBool());
    volumeSlider->blockSignals(false);
    muteBox->blockSignals(false);
}
