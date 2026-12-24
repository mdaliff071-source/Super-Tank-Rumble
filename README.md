# Original Modular Tank Builder — Native Build Room

Phone-first original 2D modular vehicle construction project. Current milestone: Build Room source, part catalogue, placement/rotation/move/remove, boundary socket joints, connected groups, mass balance and Android NDK/JNI/OpenGL ES 2 starter layer.

## Target
- Android 7.0+ (minSdk 24), ARMv7 32-bit (armeabi-v7a)
- C++11 native core and JNI bridge
- OpenGL ES 2 lightweight canvas

## Scope
Build Room only. No multiplayer lobby, server, battle mode or APK release in this milestone. Android Gradle project is source scaffolding and has not yet been built or verified as an APK.

## Layout
- native/: C++ placement, collision, rotation, joints and build statistics.
- assets/part_catalogue.json: all requested part categories and rarity tiers.
- assets/sprites/: generated transparent game-art atlas source.
- android/: Java wrapper and JNI/GLES2 native source.
- tests/: C++ core tests.

## Test
Run cmake -S . -B build, cmake --build build, then ctest --test-dir build --output-on-failure.
