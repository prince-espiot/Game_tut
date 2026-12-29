#include "pauseoverlay.h"
#include "audiomanager.h"
#include "constants.h"
#include "haptics.h"

#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QSettings>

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
    padsBox = new QCheckBox(QStringLiteral("On-screen controls"));
    padsBox->setChecked(QSettings().value(QStringLiteral("touch/showPads"), true).toBool());

    // Haptics only exist on touch devices, so the switch is only offered there.
    if (usesTouchUi()) {
        hapticsBox = new QCheckBox(QStringLiteral("Haptic feedback"));
        hapticsBox->setChecked(Haptics::enabled());
    }

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(16);
    layout->addWidget(resumeBtn);
    layout->addWidget(menuBtn);
    layout->addWidget(muteBox, 0, Qt::AlignCenter);
    layout->addWidget(padsBox, 0, Qt::AlignCenter);
    if (hapticsBox)
        layout->addWidget(hapticsBox, 0, Qt::AlignCenter);
    layout->addStretch();
    layout->setSpacing(12);

    connect(resumeBtn, &QPushButton::clicked, this, &PauseOverlay::resumeClicked);
    connect(menuBtn, &QPushButton::clicked, this, &PauseOverlay::menuClicked);
    connect(muteBox, &QCheckBox::toggled, this, &PauseOverlay::muteToggled);
    connect(padsBox, &QCheckBox::toggled, this, &PauseOverlay::padsToggled);
    if (hapticsBox) {
        connect(hapticsBox, &QCheckBox::toggled, this, [](bool on) {
            Haptics::setEnabled(on);
            if (on)
                Haptics::pickup(); // a small tap confirms it is on
        });
    }
}

void PauseOverlay::refreshControlState()
{
    padsBox->blockSignals(true);
    padsBox->setChecked(QSettings().value(QStringLiteral("touch/showPads"), true).toBool());
    padsBox->blockSignals(false);
}

void PauseOverlay::refreshMuteState()
{
    muteBox->blockSignals(true);
    muteBox->setChecked(AudioManager::instance().isMuted());
    muteBox->blockSignals(false);
}
