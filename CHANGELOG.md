# Changelog

## 0.4.0 - Original game identity and mission framework

- Established the original game identity: СЕВЕРНЫЙ КОНТУР.
- Added a game design document defining the fictional setting, premise, gameplay loop and production principles.
- Added a data-driven Unreal GameInstance mission subsystem with objective progress and Blueprint event notifications.
- Added a first prologue mission concept as structured JSON.
- Updated the README to distinguish the original game from its city-map technology prototype.
- The mission framework and project have not yet been compiled in Unreal Engine.

# Changelog

## 0.3.0 - Enterable building greyboxes

- Replaced solid building proxy cubes with wall-based shells and street-level entrance openings.
- Added collidable interior floor slabs for each generated level.
- Added simple walkable stair flights between levels in sufficiently large buildings.
- Updated documentation to clarify the current interior and footprint limitations.

## 0.2.0 - OpenStreetMap foundation

- Added an Overpass downloader for Novosibirsk road and building ways.
- Added a GeoJSON runtime importer for WGS84 map coordinates.
- Added generated road surfaces with collision and a large ground collider.
- Added building-volume proxies using OSM height and level tags.
- The game mode now prefers imported OSM data and falls back to the procedural placeholder city.
- Enabled Unreal Engine's ProceduralMeshComponent plugin and JSON module dependencies.

## 0.1.0 - Initial UE5 foundation

- Created the Unreal Engine 5.6 C++ project structure.
- Added third-person movement, camera, sprint and jump.
- Added a deterministic procedural city block-out.
