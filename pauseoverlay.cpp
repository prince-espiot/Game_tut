#include "pauseoverlay.h"
#include "audiomanager.h"
#include "constants.h"
#include "haptics.h"
#include "accessibility.h"

#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QSettings>
#include <QSlider>
#include <QHBoxLayout>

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

    motionBox = new QCheckBox(QStringLiteral("Reduce motion (no shake or flashes)"));
    motionBox->setChecked(Access::reduceMotion());

    auto makeSlider = [](qreal value) {
        auto *s = new QSlider(Qt::Horizontal);
        s->setRange(0, 100);
        s->setValue(qRound(value * 100));
        s->setMinimumWidth(180);
        return s;
    };
    auto *musicSlider = makeSlider(AudioManager::instance().musicVolume());
    auto *sfxSlider = makeSlider(AudioManager::instance().sfxVolume());
    auto sliderRow = [](const QString &label, QSlider *slider) {
        auto *row = new QHBoxLayout;
        auto *text = new QLabel(label);
        text->setMinimumWidth(60);
        text->setStyleSheet(QStringLiteral("color: #ffffff; font-size: 15px; font-weight: 600;"));
        row->addStretch();
        row->addWidget(text);
        row->addWidget(slider);
        row->addStretch();
        return row;
    };

    // Haptics only exist on touch devices, so the switch is only offered there.
    if (usesTouchUi()) {
        leftBox = new QCheckBox(QStringLiteral("Left-handed controls"));
        leftBox->setChecked(QSettings().value(QStringLiteral("touch/leftHanded"), false).toBool());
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
    if (leftBox)
        layout->addWidget(leftBox, 0, Qt::AlignCenter);
    if (hapticsBox)
        layout->addWidget(hapticsBox, 0, Qt::AlignCenter);
    layout->addWidget(motionBox, 0, Qt::AlignCenter);
    layout->addLayout(sliderRow(QStringLiteral("Music"), musicSlider));
    layout->addLayout(sliderRow(QStringLiteral("Effects"), sfxSlider));
    layout->addStretch();
    layout->setSpacing(12);

    connect(resumeBtn, &QPushButton::clicked, this, &PauseOverlay::resumeClicked);
    connect(menuBtn, &QPushButton::clicked, this, &PauseOverlay::menuClicked);
    connect(muteBox, &QCheckBox::toggled, this, &PauseOverlay::muteToggled);
    connect(padsBox, &QCheckBox::toggled, this, &PauseOverlay::padsToggled);
    connect(motionBox, &QCheckBox::toggled, this, [](bool on) { Access::setReduceMotion(on); });
    connect(musicSlider, &QSlider::valueChanged, this,
            [](int v) { AudioManager::instance().setMusicVolume(v / 100.0); });
    connect(sfxSlider, &QSlider::valueChanged, this,
            [](int v) { AudioManager::instance().setSfxVolume(v / 100.0); });
    if (leftBox)
        connect(leftBox, &QCheckBox::toggled, this, &PauseOverlay::leftHandedToggled);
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
