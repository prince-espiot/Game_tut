#ifndef TOUCHCONTROLS_H
#define TOUCHCONTROLS_H

#include <QObject>
#include <QSize>

class QWidget;
class QPushButton;
class QLabel;
class JoystickPad;

class TouchControls : public QObject
{
    Q_OBJECT
public:
    explicit TouchControls(QWidget *host);

    void setActive(bool on);
    bool isActive() const { return active; }
    void setPadsVisible(bool on);
    bool padsVisible() const { return showPads; }
    void reposition(const QSize &size, const QMargins &safe = QMargins());
    void showHint();

signals:
    void analogMoved(qreal nx, qreal ny);
    void fireChanged(bool pressed);
    void missileChanged(bool pressed);
    void pauseClicked();

private:
    void applyVisibility();

    QWidget *host = nullptr;
    JoystickPad *stick = nullptr;
    QPushButton *fireBtn = nullptr;
    QPushButton *missileBtn = nullptr;
    QPushButton *pauseBtn = nullptr;
    QLabel *hint = nullptr;
    bool active = false;
    bool showPads = true;
};

#endif
