# Polygon Vehicle Workshop — Godot 3.6.3

A lightweight original 2D vehicle-construction prototype drawn with Polygon2D and Line2D. It uses no PNG sprite assets.

## Open
Import this folder's project.godot in Godot 3.6.3 and press Run. The project opens directly in Build Room.

## Included
- Polygon-only frame, armour panel, engine module, wheel, spring, track, battery and light/decor parts.
- Tap catalogue items to add them; drag to move; rotate with the button or two-finger gesture.
- Socket dots snap together and show a joint marker.
- Test Room uses RigidBody2D, CollisionPolygon2D, StaticBody2D and PinJoint2D for a small rolling chassis demo.
- Landscape 960×540 and GLES2 renderer for low-memory Android devices.

## Android
An Android ARMv7 export preset is included. APK export still requires Godot 3.6.3 export templates and a configured Android SDK/JDK. This commit does not contain a built APK, and Android 7 / 2GB RAM device testing is still required.

This prototype is limited to harmless structural/mechanical vehicle parts, joints and physics; it contains no weapon or firing systems.
