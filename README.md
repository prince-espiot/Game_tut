# Star Battle

A vertical space shooter built with Qt 6 (C++17, Widgets). Runs on macOS (universal: Intel + Apple Silicon) and iOS.

## Build

macOS (universal binary by default):

    cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.y/macos -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j8

iPhone (needs Xcode, a signing team and a connected, unlocked device with Developer Mode on):

    ./reinstall_game_iphone.sh        # set QT=/path/to/Qt/6.x.y if it is not auto-detected

Free Apple ID certificates expire after 7 days; re-run the script to refresh the install.

The Qt iOS kit has no arm64 simulator slice, so the app does not run in the iOS Simulator on Apple Silicon.

## Controls

Keyboard on macOS, on-screen touch controls on iOS. The game pauses automatically when the app leaves the foreground.

## Credits and licenses

See `Resources/studio/music/LICENSE.txt` for the music. See `TODO.md` for assets whose licenses still need to be confirmed.
