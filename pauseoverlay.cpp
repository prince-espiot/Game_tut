#include "pauseoverlay.h"
#include "audiomanager.h"

#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>

PauseOverlay::PauseOverlay(QWidget *parent)
    : QWidget(parent)
{
    auto *title = new QLabel(QStringLiteral("PAUSED"));
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName(QStringLiteral("overlayTitle"));

    auto *resumeBtn = new QPushButton(QStringLiteral("Resume"));
    auto *menuBtn = new QPushButton(QStringLiteral("Main Menu"));
    muteBox = new QCheckBox(QStringLiteral("Mute audio"));
    muteBox->setChecked(AudioManager::instance().isMuted());

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(16);
    layout->addWidget(resumeBtn);
    layout->addWidget(menuBtn);
    layout->addWidget(muteBox, 0, Qt::AlignCenter);
    layout->addStretch();
    layout->setSpacing(12);

    connect(resumeBtn, &QPushButton::clicked, this, &PauseOverlay::resumeClicked);
    connect(menuBtn, &QPushButton::clicked, this, &PauseOverlay::menuClicked);
    connect(muteBox, &QCheckBox::toggled, this, &PauseOverlay::muteToggled);
}

void PauseOverlay::refreshMuteState()
{
    muteBox->blockSignals(true);
    muteBox->setChecked(AudioManager::instance().isMuted());
    muteBox->blockSignals(false);
}
