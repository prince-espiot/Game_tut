# Star Battle: modernisation to-do list

Priority: **P0** blocks shipping, **P1** expected by players or App Review, **P2** polish, **P3** nice to have.

## Done
- [x] Universal macOS build (x86_64 + arm64) by default; standalone app via `macdeployqt`
- [x] iPhone reinstall script (`reinstall_game_iphone.sh`), Qt kit auto-detected, phone found at run time
- [x] Auto-pause when the app loses the foreground; music pauses with it
- [x] Replaced the commercial track with CC0 "Space Battle" by MintoDog
- [x] Removed unused third-party images with unknown licenses from the working tree; `CREDITS.md` added
- [x] Privacy manifest (`ios/PrivacyInfo.xcprivacy`): no tracking, no data collected
- [x] Safe areas: HUD and touch controls respect notch, Dynamic Island and home indicator
- [x] Frame-rate independent movement and countdowns (`Game::frameScale()` / `frameMs()`)
- [x] Haptics (hit, block, pickup, boss, level clear, game over) with an on/off switch
- [x] Accessibility: reduce-motion switch (no shake, no damage flash)
- [x] Settings in the pause menu: separate music and effects volume, left-handed controls, haptics, reduce motion
- [x] Unit tests (`-DBUILD_TESTING=ON`, `ctest`): high scores, daily rotation, medals, settings
- [x] GitHub Actions CI (macOS universal build + tests + artifact; Linux/Windows experimental). **Unverified until it runs on GitHub**
- [x] `-Wall -Wextra` on and the tree is warning-free; `.clang-format` added
- [x] Stale local databases removed from git, README added

## Needs a decision or money from the owner (not done on purpose)
- [ ] **Purge the old commercial mp3 from git history** (`git filter-repo` + force push). Rewrites public history; only do it if you do not hold the rights
- [ ] **Pick a LICENSE for the code** (MIT, GPL, proprietary...). This is your choice, not mine
- [ ] **Confirm provenance of `Resources/studio/*`** (sprites, sfx, font) and record it in `CREDITS.md`, or replace
- [ ] **Qt licensing for the App Store**: Qt is linked statically on iOS; check the LGPL obligations or buy a commercial licence
- [ ] **Release signing**: paid Apple Developer Program (Developer ID + notarization for macOS; TestFlight / App Store for iOS) so installs do not expire in 7 days
- [ ] Orientation and iPad: decide the supported layouts (the scene is a fixed 600x800 design size)

## Not done yet: real work, larger than one pass
- [ ] 120 Hz ProMotion: tick at the display refresh rate and set `CADisableMinimumFrameDurationOnPhone`; needs checking on a device
- [ ] Save and resume the run if iOS kills the app in the background
- [ ] Branded launch screen
- [ ] Colour-blind-safe bullet colours, larger touch targets, VoiceOver labels
- [ ] Break up `game.cpp` (1,700+ lines) into spawner, collision, score and level systems, then test the rules directly
- [ ] Localisation: wrap strings in `tr()` (none today) and add translations
- [ ] Difficulty levels and an endless mode
- [ ] More enemy types, boss phases, power-ups
- [ ] Local leaderboard screen with names; optional Game Center
- [ ] Gamepad support (GameController framework)
- [ ] Android build (the Qt Android kits are installed)
- [ ] Verified Windows and Linux builds (the CI jobs exist but have never run)
- [ ] Achievements, daily challenge, replay
