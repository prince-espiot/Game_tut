#include "touchcontrols.h"

#include <QPushButton>
#include <QWidget>

TouchControls::TouchControls(QWidget *host)
    : QObject(host), host(host)
{
    auto makeHoldButton = [host](const QString &text, const QString &name) {
        auto *btn = new QPushButton(text, host);
        btn->setObjectName(name);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setAutoRepeat(false);
        btn->raise();
        return btn;
    };

    leftBtn = makeHoldButton(QStringLiteral("◀"), QStringLiteral("touchMove"));
    rightBtn = makeHoldButton(QStringLiteral("▶"), QStringLiteral("touchMove"));
    fireBtn = makeHoldButton(QStringLiteral("FIRE"), QStringLiteral("touchFire"));
    pauseBtn = makeHoldButton(QStringLiteral("II"), QStringLiteral("touchPause"));

    connect(leftBtn, &QPushButton::pressed, this, [this]() { emit moveLeftChanged(true); });
    connect(leftBtn, &QPushButton::released, this, [this]() { emit moveLeftChanged(false); });
    connect(rightBtn, &QPushButton::pressed, this, [this]() { emit moveRightChanged(true); });
    connect(rightBtn, &QPushButton::released, this, [this]() { emit moveRightChanged(false); });
    connect(fireBtn, &QPushButton::pressed, this, [this]() { emit fireChanged(true); });
    connect(fireBtn, &QPushButton::released, this, [this]() { emit fireChanged(false); });
    connect(pauseBtn, &QPushButton::clicked, this, &TouchControls::pauseClicked);

    setMovementVisible(false);
}

void TouchControls::setMovementVisible(bool visible)
{
    movementVisible = visible;
    leftBtn->setVisible(visible);
    rightBtn->setVisible(visible);
    fireBtn->setVisible(visible);
}

void TouchControls::reposition(const QSize &size)
{
    const int w = size.width();
    const int h = size.height();
    const int pad = qMax(16, w / 40);
#ifdef Q_OS_IOS
    const int topPad = pad + 28;
#else
    const int topPad = pad;
#endif
    const int btn = qBound(64, w / 7, 92);
    const int pause = qBound(44, w / 12, 56);

    pauseBtn->setGeometry(w - pause - pad, topPad, pause, pause);
    leftBtn->setGeometry(pad, h - btn - pad, btn, btn);
    rightBtn->setGeometry(pad + btn + 12, h - btn - pad, btn, btn);
    fireBtn->setGeometry(w - btn - pad, h - btn - pad, btn, btn);
    pauseBtn->raise();
    leftBtn->raise();
    rightBtn->raise();
    fireBtn->raise();
}
