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


## Browser prototype — selective rebuild
- Restored the structured road grid with asphalt lanes, sidewalks and dashed lane markings.
- Added distinct procedural city districts with different building heights, proportions, facade palettes and district-specific signage.
- Improved on-foot movement with frame-rate-independent acceleration and braking, small collision substeps, and velocity correction against obstacles.
- Kept the browser map explicitly labelled as a stylized blockout, not a geographically accurate Novosibirsk map.
- Vehicle damage feedback, advanced vehicle handling, and mission-to-interior gating are not included in this selective merge; they remain future work.
- Validation: JavaScript syntax check passed. Browser runtime and mobile performance tests are still required.
