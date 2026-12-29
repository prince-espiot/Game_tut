#include "gameoveroverlay.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QShowEvent>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

GameOverOverlay::GameOverOverlay(QWidget *parent)
    : QWidget(parent)
{
    auto *title = new QLabel(QStringLiteral("GAME OVER"));
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName(QStringLiteral("overlayTitle"));

    scoreLabel = new QLabel;
    scoreLabel->setAlignment(Qt::AlignCenter);
    bestLabel = new QLabel;
    bestLabel->setAlignment(Qt::AlignCenter);
    newBestLabel = new QLabel(QStringLiteral("New high score!"));
    newBestLabel->setAlignment(Qt::AlignCenter);
    newBestLabel->setObjectName(QStringLiteral("highlightLabel"));
    medalsLabel = new QLabel;
    medalsLabel->setAlignment(Qt::AlignCenter);
    medalsLabel->setWordWrap(true);

    auto *againBtn = new QPushButton(QStringLiteral("Play Again"));
    auto *menuBtn = new QPushButton(QStringLiteral("Main Menu"));

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(12);
    layout->addWidget(scoreLabel);
    layout->addWidget(bestLabel);
    layout->addWidget(newBestLabel);
    layout->addWidget(medalsLabel);
    layout->addSpacing(16);
    layout->addWidget(againBtn);
    layout->addWidget(menuBtn);
    layout->addStretch();
    layout->setSpacing(10);

    fade = new QGraphicsOpacityEffect(this);
    fade->setOpacity(1.0);
    setGraphicsEffect(fade);

    connect(againBtn, &QPushButton::clicked, this, &GameOverOverlay::playAgainClicked);
    connect(menuBtn, &QPushButton::clicked, this, &GameOverOverlay::menuClicked);
}

void GameOverOverlay::setResults(int score, int best, bool isNewBest, const QString &medals)
{
    scoreLabel->setText(QStringLiteral("Score: %1").arg(score));
    bestLabel->setText(QStringLiteral("Best: %1").arg(best));
    newBestLabel->setVisible(isNewBest);
    medalsLabel->setText(medals);
    medalsLabel->setVisible(!medals.isEmpty());
}

void GameOverOverlay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    fade->setOpacity(0.0);
    auto *anim = new QPropertyAnimation(fade, "opacity", this);
    anim->setDuration(700);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}
