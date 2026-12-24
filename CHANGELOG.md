# Changelog

## 0.6.1 - Geometry test coverage

- Added offline Python unit tests for reversed member-way stitching, courtyard ring preservation and incomplete-ring rejection.
- Added the test command to the README.
- Tests are committed but have not been executed in this environment.

## 0.6.0 - Building multipolygon data

- Added OSM building multipolygon relation queries to the tiled downloader.
- Added endpoint fallback and retry/backoff for transient Overpass failures.
- Added member-way ring stitching for outer and inner relation rings; incomplete rings are skipped.
- Export preserves Polygon/MultiPolygon rings, inner courtyards, relation IDs, address tags and OSM object type.
- Runtime importer recognizes Polygon and MultiPolygon building features.
- Runtime geometry remains a simplified bounding-box greybox shell; exact footprint triangulation and courtyard openings are not implemented yet.
- The city extract has not been downloaded in this environment and the Unreal project has not been compiled or run.

## 0.5.0 - Expanded real-city map pipeline

- Added configurable, sequential tiled downloader for a broad Novosibirsk urban-area extent.
- Added serial request pacing, OSM object de-duplication, resume support and atomic output writes.
- Added address, shop and amenity tags and documented Overpass fair-use guidance.
