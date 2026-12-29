# Credits and asset licenses

## Code
Star Battle source code: the project owner. (No code license has been chosen yet; see `TODO.md`.)

## Music
- **Space Battle** by MintoDog, CC0 1.0. https://opengameart.org/content/space-battle
- **8-bit Epic Space Shooter Music** by HydroGene, CC0 1.0. https://opengameart.org/content/8-bit-epic-space-shooter-music

Details are in `Resources/studio/music/LICENSE.txt`.

## Frameworks
- Qt 6 (LGPLv3 / commercial). The iOS build links Qt statically, so shipping to the App Store needs either a commercial Qt license or an LGPL-compliant way to relink; check this before release.
- FFmpeg libraries bundled by Qt's multimedia backend on macOS (LGPL).

## Art, sound effects and fonts in `Resources/studio/`
Provenance has **not** been recorded for these files and must be confirmed by the author before a public release:
- `Resources/studio/*.png`, `effects/`, `ui/` (sprites and backgrounds)
- `Resources/studio/sfx/*.wav` (sound effects)
- `Resources/studio/fonts/kenvector_future.ttf`: the name matches Kenney's "Kenvector Future" font (CC0), but the source was not recorded.

For each asset, add the author, source URL and license here, or replace it with an asset whose license is known.

## Removed
Third-party images with unknown licenses that the game never loaded (`pngfind.com-*`, flag images, an Unsplash photo and others) were removed from the working tree. They remain in git history.
