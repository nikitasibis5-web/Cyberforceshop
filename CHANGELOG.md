# Changelog

## 0.7.0 - Real OSM building footprint meshes

- Replaced axis-aligned rectangular building shells with procedural meshes extruded from each OSM outer footprint ring.
- Added ear-clipping triangulation for footprint floor slabs and roofs.
- Added per-edge facade extrusion, collision, floor slabs and roof geometry.
- Added a provisional doorway opening on one facade edge; its placement is not yet driven by surveyed OSM entrance nodes.
- MultiPolygon outer components are emitted as separate building meshes.
- Inner courtyard rings remain in source GeoJSON but are not yet subtracted from the generated mesh.
- Complex or self-intersecting contours that cannot be triangulated are skipped with a warning.
- Unreal Engine compilation and in-editor validation have not been performed in this environment.

## 0.6.1 - Geometry test coverage

- Added offline Python unit tests for reversed member-way stitching, courtyard ring preservation and incomplete-ring rejection.
- Added the test command to the README.

## 0.6.0 - Building multipolygon data

- Added OSM building multipolygon relation queries to the tiled downloader.
- Added endpoint fallback and retry/backoff for transient Overpass failures.
- Added member-way ring stitching for outer and inner relation rings; incomplete rings are skipped.
- Export preserves Polygon/MultiPolygon rings, inner courtyards, relation IDs, address tags and OSM object type.
- Runtime importer recognizes Polygon and MultiPolygon building features.
- The city extract has not been downloaded in this environment and the Unreal project has not been compiled or run.

## 0.5.0 - Expanded real-city map pipeline

- Added configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added serial request pacing, OSM object de-duplication, resume support and atomic output writes.
- Added address, shop and amenity tags and documented Overpass fair-use guidance.
