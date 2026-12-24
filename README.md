# Modular Tank Builder

An original, lightweight 2D modular vehicle-building game for Android ARMv7 (armeabi-v7a). This repository currently targets the **Build Room only**.

## Current scope
- Scrollable categorized parts catalogue
- Grid-based placement with drag, move, rotate and delete
- Part connection points and joint validation
- Lightweight mass and balance estimates
- Blueprint save/load foundation

## Explicitly out of scope for this phase
- Multiplayer lobby or rooms
- Online battle system
- APK delivery

## Design principles
- Original code, UI and artwork; no copied game assets.
- Touch-first controls for older Android devices.
- Keep rendering and memory use low for ARMv7 / 2 GB RAM devices.
- Structural, movement, utility and decorative components only in this build-room phase.

See [Build Room specification](docs/BUILD_ROOM.md) and [part catalogue](assets/part_catalogue.json).
