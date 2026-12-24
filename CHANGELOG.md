# Changelog

## 0.5.0 - Expanded real-city map pipeline

- Replaced the small central-city one-shot Overpass query with a configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added a default bbox of 54.75–55.25 N and 82.55–83.35 E.
- Added serial request pacing, HTTP 429/5xx backoff, OSM way de-duplication, resume support and atomic output writes.
- Added address, shop and amenity tags to exported feature properties.
- Updated documentation with Overpass fair-use guidance and PBF recommendations.
- The expanded GeoJSON has not been downloaded in this environment; the tool is committed and ready to run where Python/network access is available.
- Multipolygon relations, full-city streaming and exact building geometry remain future work.

# Changelog

## 0.4.1 - Real Novosibirsk setting

- Fixed the setting to the real city of Novosibirsk, Russia.
- Added a geographic authenticity policy: real street names, districts, intersections, landmarks and road connectivity; no fictional city substitute.
- Updated the prologue mission data to require real, map-verified locations.
- Clarified that interiors without reliable source plans are gameplay reconstructions.
- Updated project documentation. Full city coverage is not yet imported.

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
