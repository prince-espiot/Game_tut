#include "touchcontrols.h"

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QPainter>
#include <QMouseEvent>
#include <QTouchEvent>
#include <QTimer>
#include <QtMath>
#include <QSettings>

class JoystickPad : public QWidget
{
    Q_OBJECT
public:
    explicit JoystickPad(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_AcceptTouchEvents, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setFocusPolicy(Qt::NoFocus);
    }

signals:
    void analogMoved(qreal nx, qreal ny);

protected:
    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::TouchBegin
            || event->type() == QEvent::TouchUpdate
            || event->type() == QEvent::TouchEnd
            || event->type() == QEvent::TouchCancel) {
            const auto *touch = static_cast<const QTouchEvent *>(event);
            if (touch->points().isEmpty() || event->type() == QEvent::TouchEnd
                || event->type() == QEvent::TouchCancel) {
                reset();
                return true;
            }
            applyPos(touch->points().first().position());
            return true;
        }
        return QWidget::event(event);
    }

    void mousePressEvent(QMouseEvent *event) override { applyPos(event->position()); }
    void mouseMoveEvent(QMouseEvent *event) override { applyPos(event->position()); }
    void mouseReleaseEvent(QMouseEvent *) override { reset(); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF base = rect().adjusted(6, 6, -6, -6);
        painter.setPen(QPen(QColor(126, 203, 255, 140), 2));
        painter.setBrush(QColor(8, 18, 42, 100));
        painter.drawEllipse(base);
        painter.setBrush(QColor(126, 203, 255, pressed ? 200 : 130));
        painter.setPen(QPen(Qt::white, 2));
        const qreal r = base.width() * 0.16;
        painter.drawEllipse(knob, r, r);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        knob = QPointF(width() / 2.0, height() / 2.0);
    }

private:
    void applyPos(const QPointF &pos)
    {
        const QPointF c(width() / 2.0, height() / 2.0);
        QPointF delta = pos - c;
        const qreal maxR = qMin(width(), height()) * 0.32;
        const qreal len = qHypot(delta.x(), delta.y());
        if (len > maxR && len > 0.001)
            delta *= maxR / len;
        knob = c + delta;
        pressed = true;
        emit analogMoved(delta.x() / maxR, delta.y() / maxR);
        update();
    }

    void reset()
    {
        pressed = false;
        knob = QPointF(width() / 2.0, height() / 2.0);
        emit analogMoved(0, 0);
        update();
    }

    QPointF knob;
    bool pressed = false;
};

TouchControls::TouchControls(QWidget *host)
    : QObject(host), host(host)
{
    stick = new JoystickPad(host);
    fireBtn = new QPushButton(QStringLiteral("FIRE"), host);
    missileBtn = new QPushButton(QStringLiteral("MSL"), host);
    pauseBtn = new QPushButton(QStringLiteral("II"), host);
    hint = new QLabel(QStringLiteral("Drag to fly"), host);

    fireBtn->setObjectName(QStringLiteral("touchFire"));
    missileBtn->setObjectName(QStringLiteral("touchMissile"));
    pauseBtn->setObjectName(QStringLiteral("touchPause"));
    for (auto *btn : {fireBtn, missileBtn, pauseBtn}) {
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setAutoRepeat(false);
    }
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet(QStringLiteral(
        "QLabel { color: #ffffff; background: rgba(6, 12, 28, 200);"
        "  border: 2px solid #7ecbff; border-radius: 12px; padding: 10px 14px;"
        "  font-size: 15px; font-weight: 700; }"));
    hint->hide();

    showPads = QSettings().value(QStringLiteral("touch/showPads"), true).toBool();
    mirrored = QSettings().value(QStringLiteral("touch/leftHanded"), false).toBool();

    connect(stick, &JoystickPad::analogMoved, this, &TouchControls::analogMoved);
    connect(fireBtn, &QPushButton::pressed, this, [this]() { emit fireChanged(true); });
    connect(fireBtn, &QPushButton::released, this, [this]() { emit fireChanged(false); });
    connect(missileBtn, &QPushButton::pressed, this, [this]() { emit missileChanged(true); });
    connect(missileBtn, &QPushButton::released, this, [this]() { emit missileChanged(false); });
    connect(pauseBtn, &QPushButton::clicked, this, &TouchControls::pauseClicked);

    applyVisibility();
}

void TouchControls::setActive(bool on)
{
    active = on;
    applyVisibility();
}

void TouchControls::setPadsVisible(bool on)
{
    showPads = on;
    QSettings().setValue(QStringLiteral("touch/showPads"), on);
    applyVisibility();
}

void TouchControls::setLeftHanded(bool on)
{
    mirrored = on;
    QSettings().setValue(QStringLiteral("touch/leftHanded"), on);
    if (lastSize.isValid())
        reposition(lastSize, lastSafe);
}

void TouchControls::applyVisibility()
{
    pauseBtn->setVisible(active);
    missileBtn->setVisible(active);
    stick->setVisible(active && showPads);
    fireBtn->setVisible(active && showPads);
    if (!active)
        hint->hide();
    if (active) {
        pauseBtn->raise();
        missileBtn->raise();
        stick->raise();
        fireBtn->raise();
    }
}

void TouchControls::reposition(const QSize &size, const QMargins &safe)
{
    lastSize = size;
    lastSafe = safe;
    const int w = size.width();
    const int h = size.height();
    constexpr int kSafePad = 8; // breathing room beyond the system inset
    int side = qMax(14, w / 36);
#ifdef Q_OS_IOS
    int top = qMax(48, h / 18);
    int bottom = qMax(24, h / 30);
#else
    int top = qMax(12, h / 30);
    int bottom = qMax(12, h / 40);
#endif
    // Never sit inside the notch / Dynamic Island / home-indicator bands.
    side = qMax(side, qMax(safe.left(), safe.right()) + kSafePad);
    top = qMax(top, safe.top() + kSafePad);
    bottom = qMax(bottom, safe.bottom() + kSafePad);
    const int pad = qBound(88, w / 5, 120);
    const int pause = qBound(40, w / 13, 50);
    const int gap = 10;

    stick->setGeometry(side, h - bottom - pad, pad, pad);
    fireBtn->setGeometry(w - side - pad, h - bottom - pad, pad, pad);
    const int msl = qBound(64, w / 7, 88);
    if (showPads) {
        pauseBtn->setGeometry(side + (pad - pause) / 2, h - bottom - pad - gap - pause, pause, pause);
        missileBtn->setGeometry(w - side - pad + (pad - msl) / 2,
                                h - bottom - pad - gap - msl, msl, msl);
    } else {
        pauseBtn->setGeometry(side, h - bottom - pause, pause, pause);
        missileBtn->setGeometry(w - side - msl, h - bottom - msl, msl, msl);
    }
    hint->setGeometry(side + 8, top, w - side * 2 - 16, 48);

    // Left-handed mode swaps the two thumb zones by mirroring the controls across the screen.
    if (mirrored) {
        for (QWidget *control : {static_cast<QWidget *>(stick), static_cast<QWidget *>(fireBtn),
                                 static_cast<QWidget *>(pauseBtn), static_cast<QWidget *>(missileBtn)}) {
            const QRect g = control->geometry();
            control->setGeometry(w - g.x() - g.width(), g.y(), g.width(), g.height());
        }
    }

    pauseBtn->raise();
    missileBtn->raise();
    stick->raise();
    fireBtn->raise();
}

void TouchControls::showHint()
{
    if (!active)
        return;
    hint->setText(showPads ? QStringLiteral("Drag to fly  •  double-tap for a missile")
                           : QStringLiteral("Drag to fly  •  double-tap for a missile"));
    hint->show();
    hint->raise();
    QTimer::singleShot(3800, hint, &QLabel::hide);
}

#include "touchcontrols.moc"
