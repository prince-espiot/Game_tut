#include "haptics.h"

#import <UIKit/UIKit.h>

#include <QElapsedTimer>
#include <QSettings>

namespace Haptics {
namespace {

// Taps closer together than this feel like one buzz; drop the extras.
constexpr qint64 kMinGapMs = 45;

bool gEnabled = true;
bool gLoaded = false;

UIImpactFeedbackGenerator *gHeavy = nil;
UIImpactFeedbackGenerator *gMedium = nil;
UIImpactFeedbackGenerator *gLight = nil;
UINotificationFeedbackGenerator *gNotify = nil;

bool ready()
{
    if (!gLoaded) {
        gLoaded = true;
        gEnabled = QSettings().value(QStringLiteral("haptics/enabled"), true).toBool();
        gHeavy = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleHeavy];
        gMedium = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
        gLight = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
        gNotify = [[UINotificationFeedbackGenerator alloc] init];
        [gHeavy prepare];
        [gMedium prepare];
        [gLight prepare];
        [gNotify prepare];
    }
    return gEnabled;
}

bool throttled()
{
    static QElapsedTimer clock;
    if (clock.isValid() && clock.elapsed() < kMinGapMs)
        return true;
    clock.restart();
    return false;
}

} // namespace

void hit()
{
    if (!ready() || throttled())
        return;
    [gHeavy impactOccurred];
    [gHeavy prepare];
}

void blocked()
{
    if (!ready() || throttled())
        return;
    [gMedium impactOccurred];
    [gMedium prepare];
}

void pickup()
{
    if (!ready() || throttled())
        return;
    [gLight impactOccurred];
    [gLight prepare];
}

void bossDown()
{
    if (!ready())
        return;
    [gNotify notificationOccurred:UINotificationFeedbackTypeSuccess];
    [gNotify prepare];
}

void levelUp()
{
    if (!ready())
        return;
    [gNotify notificationOccurred:UINotificationFeedbackTypeSuccess];
    [gNotify prepare];
}

void gameOver()
{
    if (!ready())
        return;
    [gNotify notificationOccurred:UINotificationFeedbackTypeError];
    [gNotify prepare];
}

bool enabled()
{
    ready();
    return gEnabled;
}

void setEnabled(bool on)
{
    ready();
    gEnabled = on;
    QSettings().setValue(QStringLiteral("haptics/enabled"), on);
}

} // namespace Haptics
