#ifndef TOUCHCONTROLS_H
#define TOUCHCONTROLS_H

#include <QObject>
#include <QSize>

class QWidget;
class QPushButton;

class TouchControls : public QObject
{
    Q_OBJECT
public:
    explicit TouchControls(QWidget *host);
    void setMovementVisible(bool visible);
    void reposition(const QSize &size);

signals:
    void moveLeftChanged(bool pressed);
    void moveRightChanged(bool pressed);
    void fireChanged(bool pressed);
    void pauseClicked();

private:
    QWidget *host = nullptr;
    QPushButton *leftBtn = nullptr;
    QPushButton *rightBtn = nullptr;
    QPushButton *fireBtn = nullptr;
    QPushButton *pauseBtn = nullptr;
    bool movementVisible = false;
};

#endif
