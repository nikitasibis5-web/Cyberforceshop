# Changelog

## 0.6.0 - Building multipolygon data

- Added OSM building multipolygon relation queries to the tiled downloader.
- Added endpoint fallback and retry/backoff for transient Overpass failures.
- Added member-way ring stitching for outer and inner relation rings; incomplete rings are skipped.
- Export now preserves Polygon/MultiPolygon rings, inner courtyards, relation IDs, address tags and OSM object type.
- Runtime importer recognizes both Polygon and MultiPolygon building features.
- Runtime geometry remains a simplified bounding-box greybox shell; exact footprint triangulation and courtyard openings are not implemented yet.
- The city extract has not been downloaded in this environment and the Unreal project has not been compiled or run.

## 0.5.0 - Expanded real-city map pipeline

- Replaced the small central-city one-shot Overpass query with a configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added serial request pacing, OSM way de-duplication, resume support and atomic output writes.
- Added address, shop and amenity tags to exported feature properties.
- Documented Overpass fair-use guidance and PBF recommendations.
