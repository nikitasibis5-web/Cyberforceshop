# Changelog

## 0.8.0 - Mapped building entrances

- OSM downloader now requests tagged entrance nodes in each map tile and exports them as GeoJSON Point features.
- Runtime importer pre-collects entrance points before building generation, so feature ordering does not affect matching.
- Each building searches for the closest footprint edge to an entrance point within 4.5 metres.
- A doorway opening is cut only on a mapped edge; synthetic arbitrary doors are no longer created.
- Added an offline test for entrance-node conversion.
- Inner courtyard rings are still preserved in GeoJSON but not subtracted from the procedural mesh.
- Unreal Engine compilation and in-editor validation have not been performed.

## 0.7.0 - Real OSM building footprint meshes

- Replaced axis-aligned rectangular building shells with procedural meshes extruded from each OSM outer footprint ring.
- Added ear-clipping triangulation for footprint floor slabs and roofs.
- Added per-edge facade extrusion, collision, floor slabs and roof geometry.
- MultiPolygon outer components are emitted as separate building meshes.
- Complex or self-intersecting contours that cannot be triangulated are skipped with a warning.
- Unreal Engine compilation and in-editor validation have not been performed.

## 0.6.1 - Geometry test coverage

- Added offline Python unit tests for reversed member-way stitching, courtyard ring preservation and incomplete-ring rejection.

## 0.6.0 - Building multipolygon data

- Added OSM building multipolygon relation queries and stitched outer/inner rings.
- Export preserves Polygon/MultiPolygon rings, relation IDs and address tags.
- Runtime importer recognizes Polygon and MultiPolygon building features.

## 0.5.0 - Expanded real-city map pipeline

- Added configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added serial request pacing, OSM object de-duplication, resume support and atomic output writes.
