#include "introWindow.h"
#include "audiomanager.h"
#include "highscorestore.h"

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
#include <QSettings>
#include <QApplication>
#include <QDateTime>

static QString menuStyle()
{
    return QStringLiteral(
        "QWidget { background-color: #0b1220; color: #f4f7ff; font-family: Arial; }"
        "QLabel#title { color: #e8c547; font-size: 36px; font-weight: 800; }"
        "QLabel#subtitle { color: #9db4d0; font-size: 14px; }"
        "QPushButton { background-color: #1a3a5c; color: white; border: 1px solid #3d6d9a;"
        "  border-radius: 10px; padding: 12px 18px; font-size: 16px; min-width: 180px; }"
        "QPushButton:hover { background-color: #25507c; }"
        "QPushButton:pressed { background-color: #e8c547; color: #0b1220; }"
        "QLineEdit, QTableWidget, QSlider { background: #132033; border: 1px solid #3d6d9a;"
        "  border-radius: 8px; padding: 8px; color: white; }"
        "QHeaderView::section { background: #1a3a5c; color: #e8c547; padding: 6px; border: none; }"
        "QCheckBox { font-size: 15px; spacing: 8px; }");
}

IntroWindow::IntroWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Sky Jet"));
    setMinimumSize(420, 640);
    resize(480, 720);
    setStyleSheet(menuStyle());

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    auto makeBack = [](const QString &text = QStringLiteral("Back")) {
        return new QPushButton(text);
    };

    // Title
    auto *titlePage = new QWidget;
    auto *titleLayout = new QVBoxLayout(titlePage);
    titleLayout->setAlignment(Qt::AlignCenter);
    auto *title = new QLabel(QStringLiteral("SKY JET"));
    title->setObjectName(QStringLiteral("title"));
    title->setAlignment(Qt::AlignCenter);
    auto *subtitle = new QLabel(QStringLiteral("Hold to move  •  Space to fire  •  Esc to pause"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    auto *playBtn = new QPushButton(QStringLiteral("Play"));
    auto *scoresBtn = new QPushButton(QStringLiteral("High Scores"));
    auto *settingsBtn = new QPushButton(QStringLiteral("Settings"));
    auto *quitBtn = new QPushButton(QStringLiteral("Quit"));
    titleLayout->addStretch();
    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);
    titleLayout->addSpacing(28);
    titleLayout->addWidget(playBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(scoresBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(settingsBtn, 0, Qt::AlignCenter);
    titleLayout->addWidget(quitBtn, 0, Qt::AlignCenter);
    titleLayout->addStretch();

    // Name
    auto *namePage = new QWidget;
    auto *nameLayout = new QVBoxLayout(namePage);
    nameLayout->setAlignment(Qt::AlignCenter);
    auto *nameTitle = new QLabel(QStringLiteral("Pilot name"));
    nameTitle->setObjectName(QStringLiteral("title"));
    nameTitle->setAlignment(Qt::AlignCenter);
    nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText(QStringLiteral("Enter your name"));
    nameEdit->setMaximumWidth(280);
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
    volumeSlider->setMaximumWidth(280);
    volumeValue = new QLabel;
    volumeValue->setAlignment(Qt::AlignCenter);
    muteBox = new QCheckBox(QStringLiteral("Mute"));
    auto *settingsBack = makeBack();
    settingsLayout->addStretch();
    settingsLayout->addWidget(settingsTitle);
    settingsLayout->addSpacing(18);
    settingsLayout->addWidget(new QLabel(QStringLiteral("Volume")), 0, Qt::AlignCenter);
    settingsLayout->addWidget(volumeSlider, 0, Qt::AlignCenter);
    settingsLayout->addWidget(volumeValue);
    settingsLayout->addWidget(muteBox, 0, Qt::AlignCenter);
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

    QSettings settings;
    nameEdit->setText(settings.value(QStringLiteral("player/name"), QStringLiteral("Pilot")).toString());
    HighScoreStore::instance().init();
    AudioManager::instance().playMusic();
}

void IntroWindow::showTitle()
{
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
    scoresTable->setRowCount(scores.size());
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
    volumeSlider->blockSignals(false);
    muteBox->blockSignals(false);
}
