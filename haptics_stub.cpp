#include "haptics.h"

#include <QSettings>

// Desktop builds have no haptic hardware API we rely on: every call is a no-op.
namespace Haptics {

void hit() {}
void blocked() {}
void pickup() {}
void bossDown() {}
void levelUp() {}
void gameOver() {}

bool enabled()
{
    return QSettings().value(QStringLiteral("haptics/enabled"), true).toBool();
}

void setEnabled(bool on)
{
    QSettings().setValue(QStringLiteral("haptics/enabled"), on);
}

} // namespace Haptics
