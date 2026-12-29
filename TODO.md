# Star Battle: modernisation to-do list

Priority: **P0** blocks shipping, **P1** expected by players or App Review, **P2** polish, **P3** nice to have.

## Done
- [x] Universal macOS build (x86_64 + arm64) by default
- [x] iPhone reinstall script, Qt kit auto-detected
- [x] Auto-pause when the app loses the foreground
- [x] Stale local databases removed from git, README added

## P0: legal and release blockers
- [ ] **Replace "Shatta Wale - Kakai.mp3"** (commercial track, used via `resources.qrc` / `audiomanager.cpp`) with CC0 or licensed music, and remove it from git history if it is not yours (`git filter-repo`)
- [ ] Audit the remaining art in `Resources/` (`pngfind.com-*`, flags, `joe-mcdaniel-…unsplash.jpg`, `jetenemy.png`): record source and license for each in a `CREDITS.md`, or replace
- [ ] Add a LICENSE for the code itself
- [ ] Privacy: the app collects nothing today; keep it that way or add a privacy manifest (`PrivacyInfo.xcprivacy`) listing any API use

## P1: expected on modern iOS
- [ ] **Safe areas**: lay the HUD and touch controls out inside `safeAreaInsets` (notch, Dynamic Island, home indicator)
- [ ] **Frame-rate independence**: the game steps once per 16 ms timer tick (`GameConst::TickMs`), so speed depends on timer accuracy. Use a fixed-timestep accumulator driven by elapsed time, and render at 60/120 Hz (ProMotion)
- [ ] **Haptics** on hit, pickup, boss (needs a small Objective-C++ shim: `UIImpactFeedbackGenerator`)
- [ ] Pause audio on background and resume on return; handle audio-session interruptions
- [ ] Save and resume the run if the OS kills the app in the background
- [ ] Orientation and iPad: decide supported layouts; the scene is a fixed 600x800 design size
- [ ] Replace the launch screen with a real branded one
- [ ] Accessibility: reduce-motion setting (screen shake, flashes), colour-blind-safe bullet colours, larger touch targets, VoiceOver labels for menus

## P1: engineering
- [ ] Unit tests (Qt Test + `ctest`) for score, combo, spawn and power-up logic; split game rules away from `QGraphicsScene` code
- [ ] Break up `game.cpp` (1,700+ lines) into spawner, collision, score, and level systems
- [ ] CI (GitHub Actions): configure and build macOS universal on every push; upload the app as an artifact
- [ ] Use QStandardPaths consistently and migrate existing `gamedb` scores if the format changes
- [ ] Enable `-Wall -Wextra` and fix warnings; add `clang-format`
- [ ] Release signing: Developer ID plus notarization (macOS), paid team and TestFlight (iOS) so installs do not expire in 7 days

## P2: gameplay and polish
- [ ] Settings screen: music and SFX volumes, controls layout, left-handed mode
- [ ] Difficulty levels and an endless mode with scaling
- [ ] More enemy types and boss phases, new power-ups
- [ ] Local leaderboard screen with names; optional Game Center
- [ ] Gamepad support (`QGamepad` / GameController framework)
- [ ] Localisation: wrap strings in `tr()` (none today) and add translations

## P3
- [ ] Android build (the Qt Android kits are installed)
- [ ] Windows and Linux amd64 builds via CI
- [ ] Achievements, daily challenge, replay
