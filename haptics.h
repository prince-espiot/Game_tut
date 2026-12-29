#ifndef HAPTICS_H
#define HAPTICS_H

// Tactile feedback. Real taps on iOS (UIFeedbackGenerator); silent no-ops everywhere else.
// Player can switch it off with the QSettings key "haptics/enabled" (default on).
namespace Haptics {

void hit();       // hull damage: strongest tap
void blocked();   // shield or escort absorbed a hit: medium tap
void pickup();    // power-up collected: light tap
void bossDown();  // boss destroyed: heavy tap
void levelUp();   // success pattern
void gameOver();  // error pattern

bool enabled();
void setEnabled(bool on);

} // namespace Haptics

#endif
