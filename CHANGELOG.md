# Changelog

## 0.9.1 - Safer OSM polygon validation

- Rejects a building polygon component when its exterior ring is malformed, degenerate or has invalid coordinates.
- Skips malformed/degenerate courtyard rings without discarding an otherwise valid exterior footprint.
- Normalizes facade winding according to accepted ring order, not original source-ring index.
- Validates Earcut output indices against the flattened vertex array before creating a mesh.
- Static source review only; Unreal Engine compilation and in-editor validation remain outstanding.

## 0.9.0 - Courtyard-aware building geometry

- Added Mapbox Earcut 3.x header-only triangulation dependency and preserved its ISC license.
- Runtime importer now passes exterior and interior OSM rings together to a hole-aware triangulator.
- Courtyard voids are omitted from ground/upper floor slabs and roofs instead of being capped over.
- Building walls are generated for exterior and courtyard ring edges; mapped entrance openings remain restricted to the exterior ring.
- MultiPolygon components continue to generate independent meshes.
- OSM geometry remains best-effort: malformed or self-intersecting polygons may still fail triangulation.
- Unreal Engine compilation and in-editor validation have not been performed.

## 0.8.0 - Mapped building entrances

- OSM downloader requests tagged entrance nodes and exports them as GeoJSON Point features.
- Runtime importer matches entrance points to nearby building footprint edges.
- A doorway opening is cut only on a mapped edge; synthetic arbitrary doors are not created.
- Added an offline test for entrance-node conversion.

## 0.7.0 - Real OSM building footprint meshes

- Replaced axis-aligned rectangular building shells with procedural meshes extruded from each OSM outer footprint ring.
- Added ear-clipping triangulation for footprint floor slabs and roofs.
- Added per-edge facade extrusion, collision, floor slabs and roof geometry.

## 0.6.1 - Geometry test coverage

- Added offline Python unit tests for reversed member-way stitching, courtyard ring preservation and incomplete-ring rejection.

## 0.6.0 - Building multipolygon data

- Added OSM building multipolygon relation queries and stitched outer/inner rings.
- Export preserves Polygon/MultiPolygon rings, relation IDs and address tags.

## 0.5.0 - Expanded real-city map pipeline

- Added configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added serial request pacing, OSM object de-duplication, resume support and atomic output writes.


## City and systems pass
- Added a structured road network with asphalt lanes, sidewalks and dashed lane markings.
- Reworked player movement with acceleration, friction and substep collision resolution.
- Reworked vehicle grip, steering response, braking, handbrake slip, body roll/pitch and collision damage condition.
- Re-aligned story markers with the actual doors used by the prologue.
- Made warehouse, freight-yard and opera scenes require entering their corresponding buildings.
- Updated the prologue continuity document and clarified that the browser city remains a stylized blockout rather than a verified street-accurate Novosibirsk map.

- Added distinct procedural city zones with different building heights, proportions, palettes and local signage.
- Added visible vehicle condition feedback and engine smoke as collision damage accumulates.
