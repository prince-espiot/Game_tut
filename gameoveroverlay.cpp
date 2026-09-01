#include "gameoveroverlay.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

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
    layout->addSpacing(16);
    layout->addWidget(againBtn);
    layout->addWidget(menuBtn);
    layout->addStretch();
    layout->setSpacing(10);

    connect(againBtn, &QPushButton::clicked, this, &GameOverOverlay::playAgainClicked);
    connect(menuBtn, &QPushButton::clicked, this, &GameOverOverlay::menuClicked);
}

void GameOverOverlay::setResults(int score, int best, bool isNewBest)
{
    scoreLabel->setText(QStringLiteral("Score: %1").arg(score));
    bestLabel->setText(QStringLiteral("Best: %1").arg(best));
    newBestLabel->setVisible(isNewBest);
}
