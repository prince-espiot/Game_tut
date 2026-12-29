#ifndef ACCESSIBILITY_H
#define ACCESSIBILITY_H

#include <QSettings>

// Player-facing accessibility switches, persisted in QSettings and cached so hot paths can read them.
namespace Access {

inline bool &reduceMotionRef()
{
    static bool value = QSettings().value(QStringLiteral("access/reduceMotion"), false).toBool();
    return value;
}

// When on: no screen shake and no full-screen damage flash.
inline bool reduceMotion() { return reduceMotionRef(); }

inline void setReduceMotion(bool on)
{
    reduceMotionRef() = on;
    QSettings().setValue(QStringLiteral("access/reduceMotion"), on);
}

} // namespace Access

#endif
