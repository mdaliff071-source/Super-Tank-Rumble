# Build Room specification

## Workspace
- 2D pannable and zoomable grid; grid coordinates are the source of truth.
- Parts are selected from a vertically scrollable, category-filtered catalogue.
- Drag a catalogue item onto any valid grid location.
- Tap a placed part to select it; drag to move; rotate control rotates in 90-degree steps; delete removes it.
- A multi-part connected structure moves as a group when the user selects the group-move mode.
- Show a ghost preview before placement and reject overlapping or out-of-bounds placements.

## Connection model
Each part defines local connection sockets. Rotation transforms socket coordinates and directions. Two sockets connect only when their world positions match and their directions face each other. Connections form a graph. Removing a part recalculates connected components; disconnected pieces remain visible and can be reconnected.

## Build feedback
Show part count, estimated mass, centre of mass, footprint and connection warnings. These are editor estimates, not a full battle physics simulation. Movement components can have a simple visual preview later.

## Catalogue groups
Frame, Movement, Armour, Engine & Power, Utility, and Decoration. Catalogue entries are data-driven so additional safe structural parts can be added without changing UI code.

## Performance
Use compact data structures, a capped visible-item list, texture atlases where appropriate, and avoid per-frame allocation. Target ARMv7 / armeabi-v7a and low-memory Android devices.

## Phase boundary
No lobby, multiplayer networking, battle mode, or APK delivery in this phase.
