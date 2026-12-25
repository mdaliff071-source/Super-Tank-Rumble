# Original Modular Vehicle Workshop

Phone-first 2D vehicle-construction project.

## Godot 3.6.3 project
A separate polygon-only Godot project is now in [godot3/](godot3/). It opens directly in Build Room and includes a canvas, a part catalogue, polygon-based components, socket placement, a Test Room and a simple rigid-body physics demo. No PNG sprite assets are used by this Godot prototype.

## Existing native Android project
- Target: Android 7.0+ (minSdk 24), ARMv7 32-bit (armeabi-v7a)
- C++11 native core, JNI bridge and OpenGL ES 2 starter renderer
- android/: Java wrapper and native GLES2 source
- native/: placement, collision, rotation, joints and build statistics
- tests/: C++ core tests

## Android export note
The Godot project includes an Android ARMv7 export preset. Export templates and Android SDK/JDK configuration are still required to produce an APK. No APK has been built or device-tested by this commit.

## Test native core
Run cmake -S . -B build, cmake --build build, then ctest --test-dir build --output-on-failure.
