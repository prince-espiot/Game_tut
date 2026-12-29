#!/bin/bash
# Rebuild Game_tut and reinstall it on the iPhone (free certificates expire after 7 days).
# Plug in and unlock the iPhone first. Run: ~/reinstall_game_iphone.sh
set -euo pipefail

SRC="$HOME/Game_tut"
BUILD="$HOME/.game_tut_ios_build"
# Qt kit folder (the one containing "ios" and "macos"). Override with: QT=/path/to/Qt/6.x.y ./reinstall_game_iphone.sh
# Otherwise the newest kit under ~/Qt or /Users/*/Qt is used.
if [ -z "${QT:-}" ]; then
  QT=$(ls -d "$HOME"/Qt/*/ios /Users/*/Qt/*/ios 2>/dev/null | sort -V | tail -1 | xargs -I{} dirname {} || true)
fi
if [ -z "$QT" ] || [ ! -d "$QT/ios" ] || [ ! -d "$QT/macos" ]; then
  echo "Qt iOS/macOS kits not found. Set QT=/path/to/Qt/<version> and try again." >&2
  exit 1
fi
TEAM="QU2995P2YP"
BUNDLE_ID="com.starbattle.game"

# Find the first connected, physical iPhone at runtime (no device ID stored in the repo).
DEVICE=$(xcrun devicectl list devices 2>/dev/null \
  | grep -E ' connected .*iPhone.*physical' \
  | grep -oE '[0-9A-Fa-f]{8}-[0-9A-Fa-f]{16}' | head -1 || true)
if [ -z "$DEVICE" ]; then
  echo "No connected iPhone found. Plug it in, unlock it, and try again." >&2
  exit 1
fi
echo "Using iPhone $DEVICE"

# Reconfigure if the project is missing or was configured with a different Qt kit.
if [ ! -d "$BUILD/Game_tut.xcodeproj" ] || ! grep -q "$QT/" "$BUILD/CMakeCache.txt" 2>/dev/null; then
  rm -rf "$BUILD"
  mkdir -p "$BUILD"
  cmake -S "$SRC" -B "$BUILD" -G Xcode \
    -DCMAKE_TOOLCHAIN_FILE="$QT/ios/lib/cmake/Qt6/qt.toolchain.cmake" \
    -DQT_HOST_PATH="$QT/macos"
fi

xcodebuild -project "$BUILD/Game_tut.xcodeproj" -scheme Game_tut -configuration Debug \
  -destination "id=$DEVICE" -allowProvisioningUpdates DEVELOPMENT_TEAM="$TEAM" build \
  | grep -E 'error:|BUILD' || true

APP=$(find "$BUILD" -name Game_tut.app -path '*Debug-iphoneos*' | head -1)
[ -n "$APP" ] || { echo "Build failed: no app produced." >&2; exit 1; }

xcrun devicectl device install app --device "$DEVICE" "$APP"
xcrun devicectl device process launch --device "$DEVICE" "$BUNDLE_ID"
echo "Done. The certificate is good for 7 more days."
