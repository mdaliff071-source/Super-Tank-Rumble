# 3D Build Room Renderer Migration

## Decision

The current Android renderer is a 2D OpenGL ES 2 canvas, not a 3D renderer. It draws parts from flat rectangles, lines and circles. Changing its colours or adding more 2D primitives will not make it look like a Unity 3D game.

For the current Android 7 / ARMv7 / 2 GB target, keep the native Android wrapper and C++ build/placement core, but replace the 2D drawing layer with a real low-poly 3D renderer using OpenGL ES 2. Do not add HTML or a browser game. Do not require the user to install a desktop editor on the phone.

## Required renderer work

1. Introduce 3D mesh data (vertices, normals, UVs, indices) and a perspective camera with orbit, pan and pinch zoom.
2. Replace 2D primitive part drawings with separate low-poly 3D meshes: structural frame, armour panels, wheels, track segments, suspension, engine/electrical modules and decorations.
3. Give meshes bevelled edges and readable silhouette; use shared mesh/material buffers to limit draw calls.
4. Add GLES2 lighting: ambient + one directional key light, diffuse/specular response, distance fog and a lightweight fake contact-shadow pass. Avoid expensive real-time shadow maps on the minimum device.
5. Add material presets for painted metal, bare steel, rubber, glass and emissive indicators. Use small texture atlases where useful.
6. Render visible connector sockets as 3D fittings. Keep connector/joint metadata in the existing part catalogue and build core.
7. Keep placement, selection, move, remove and rotation controls; map touch coordinates through the 3D camera ray to the build plane. Use two-finger orbit/zoom and one-finger drag for selected parts.
8. Add quality tiers: Low disables extra effects and limits resolution; Medium enables specular and contact shadows; High enables extra particles and higher render scale. Default to Low on ARMv7 / 2 GB devices.

## Compatibility and performance

- Preserve minSdk 24 and armeabi-v7a.
- Use OpenGL ES 2.0 only; do not require Vulkan or OpenGL ES 3.
- Keep C++11 and avoid large engine/runtime dependencies.
- Cap mesh complexity and batch repeated wheels, bolts and track links.
- Keep the current 2D renderer until the 3D path builds and passes on-device tests; do not delete working build logic as part of the renderer migration.

## Acceptance checks

- A part visibly has front, side and top faces when the camera orbits.
- Lighting changes across face normals; bevels create highlights.
- The build area is finite and has no enclosing outer box.
- Parts can be placed, moved, selected, removed and rotated without the camera gesture accidentally changing the part.
- The APK loads on Android 7 ARMv7 and remains usable with 2 GB RAM.
- Verify a real ARMv7 APK and test touch interactions before calling the migration complete.

## Current status

Planning decision only. The existing source is still 2D GLES2. No 3D renderer, 3D model set or verified APK is claimed by this document.
