#!/usr/bin/env python3
"""Download a bounded Novosibirsk OSM extract as GeoJSON.

The default extent covers the continuous urban area and nearby districts, not the
entire Novosibirsk metropolitan region. Requests are serial and rate-limited.
For larger production datasets, prefer a licensed regional PBF extract and
process it locally with osmium rather than stressing public Overpass instances.

Usage:
  python Tools/DownloadNovosibirskOSM.py
  python Tools/DownloadNovosibirskOSM.py --bbox 54.75 82.55 55.25 83.35
  python Tools/DownloadNovosibirskOSM.py --tile-degrees 0.08 --pause 3
"""
from __future__ import annotations

import argparse
import json
import math
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

OVERPASS_URL = "https://overpass-api.de/api/interpreter"
# Broad city extent: southwest to northeast. It is an initial urban-area envelope,
# not a claim that every suburb or satellite settlement is included.
DEFAULT_BBOX = (54.75, 82.55, 55.25, 83.35)
USER_AGENT = "SevernyKontur-NovosibirskMapImporter/0.5 (+https://github.com/nikitasibis5-web/Cyberforceshop)"

def iter_tiles(bbox: tuple[float, float, float, float], step: float):
    south, west, north, east = bbox
    lat = south
    while lat < north - 1e-9:
        tile_north = min(lat + step, north)
        lon = west
        while lon < east - 1e-9:
            tile_east = min(lon + step, east)
            yield (lat, lon, tile_north, tile_east)
            lon = tile_east
        lat = tile_north

def query_tile(bbox: tuple[float, float, float, float]) -> dict:
    south, west, north, east = bbox
    query = f"""[out:json][timeout:180][maxsize:536870912];
(
  way["highway"]({south},{west},{north},{east});
  way["building"]({south},{west},{north},{east});
);
out tags geom;"""
    body = urllib.parse.urlencode({"data": query}).encode("utf-8")
    request = urllib.request.Request(
        OVERPASS_URL,
        data=body,
        headers={"User-Agent": USER_AGENT, "Accept": "application/json"},
    )
    with urllib.request.urlopen(request, timeout=240) as response:
        return json.loads(response.read().decode("utf-8"))

def element_to_feature(element: dict) -> dict | None:
    if element.get("type") != "way":
        return None
    tags = element.get("tags", {})
    points = element.get("geometry", [])
    coords = [[p["lon"], p["lat"]] for p in points if "lon" in p and "lat" in p]
    if len(coords) < 2:
        return None

    is_building = "building" in tags
    if is_building and len(coords) >= 4 and coords[0] == coords[-1]:
        geometry = {"type": "Polygon", "coordinates": [coords]}
        kind = "building"
    elif not is_building and "highway" in tags:
        geometry = {"type": "LineString", "coordinates": coords}
        kind = "road"
    else:
        return None

    props = {
        "osm_id": element.get("id"),
        "kind": kind,
        "name": tags.get("name") or tags.get("name:ru") or "",
        "highway": tags.get("highway", ""),
        "building": tags.get("building", ""),
        "height": tags.get("height", ""),
        "building_levels": tags.get("building:levels", ""),
        "width": tags.get("width", ""),
        "surface": tags.get("surface", ""),
        "oneway": tags.get("oneway", ""),
        "addr_housenumber": tags.get("addr:housenumber", ""),
        "addr_street": tags.get("addr:street", ""),
        "addr_city": tags.get("addr:city", ""),
        "shop": tags.get("shop", ""),
        "amenity": tags.get("amenity", ""),
    }
    return {"type": "Feature", "properties": props, "geometry": geometry}

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bbox", nargs=4, type=float,
                        metavar=("SOUTH", "WEST", "NORTH", "EAST"),
                        default=DEFAULT_BBOX)
    parser.add_argument("--tile-degrees", type=float, default=0.10,
                        help="tile edge in degrees; smaller tiles are safer but need more requests")
    parser.add_argument("--pause", type=float, default=2.5,
                        help="seconds between successful tile requests (default: 2.5)")
    parser.add_argument("--output", default="Content/Data/Novosibirsk.geojson")
    parser.add_argument("--resume", action="store_true",
                        help="reuse existing output and replace features by OSM way ID as tiles are downloaded")
    args = parser.parse_args()

    south, west, north, east = args.bbox
    if not (south < north and west < east):
        parser.error("bbox must be SOUTH WEST NORTH EAST")
    if not (0.02 <= args.tile_degrees <= 0.25):
        parser.error("--tile-degrees must be between 0.02 and 0.25")
    if args.pause < 1.0:
        parser.error("--pause must be at least 1 second to avoid hammering public service")

    output = Path(args.output)
    existing: dict[str, dict] = {}
    if args.resume and output.exists():
        try:
            old = json.loads(output.read_text(encoding="utf-8"))
            for feature in old.get("features", []):
                osm_id = feature.get("properties", {}).get("osm_id")
                if osm_id is not None:
                    existing[str(osm_id)] = feature
            print(f"Resume: loaded {len(existing)} existing OSM ways.")
        except (OSError, json.JSONDecodeError) as exc:
            raise RuntimeError(f"Cannot resume from {output}: {exc}") from exc

    tiles = list(iter_tiles(tuple(args.bbox), args.tile_degrees))
    print(f"Novosibirsk extent: {args.bbox}; {len(tiles)} serial tiles.")
    print("Public Overpass is community infrastructure: requests will not run in parallel.")
    for index, tile in enumerate(tiles, 1):
        try:
            data = query_tile(tile)
        except urllib.error.HTTPError as exc:
            if exc.code in (429, 502, 503, 504):
                wait = 30 if exc.code == 429 else 20
                print(f"Tile {index}/{len(tiles)} returned HTTP {exc.code}; waiting {wait}s.", file=sys.stderr)
                time.sleep(wait)
                try:
                    data = query_tile(tile)
                except Exception as retry_exc:
                    raise RuntimeError(f"Tile {index}/{len(tiles)} failed after retry: {retry_exc}") from retry_exc
            else:
                raise
        for element in data.get("elements", []):
            feature = element_to_feature(element)
            if feature:
                existing[str(element["id"])] = feature

        roads = sum(f["properties"]["kind"] == "road" for f in existing.values())
        buildings = len(existing) - roads
        print(f"Tile {index}/{len(tiles)} complete; unique ways: {len(existing)} (roads {roads}, buildings {buildings}).")
        if index < len(tiles):
            time.sleep(args.pause)

    features = list(existing.values())
    features.sort(key=lambda f: (f["properties"]["kind"], int(f["properties"]["osm_id"])))
    geojson = {
        "type": "FeatureCollection",
        "name": "Novosibirsk city OSM extract",
        "attribution": "© OpenStreetMap contributors, ODbL 1.0",
        "source": "OpenStreetMap Overpass API",
        "bbox_wgs84": [west, south, east, north],
        "tile_count": len(tiles),
        "features": features,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix(output.suffix + ".tmp")
    temporary.write_text(json.dumps(geojson, ensure_ascii=False), encoding="utf-8")
    temporary.replace(output)

    roads = sum(f["properties"]["kind"] == "road" for f in features)
    buildings = len(features) - roads
    print(f"Saved {output}: {roads} road ways, {buildings} building ways.")
    print("Attribution: © OpenStreetMap contributors, ODbL 1.0.")
    print("Note: this export currently includes OSM ways; multipolygon relations and full 3D building detail are not yet imported.")
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
