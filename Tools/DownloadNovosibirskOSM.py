#!/usr/bin/env python3
"""Download tiled OpenStreetMap roads and building footprints for Novosibirsk.

Usage:
  python Tools/DownloadNovosibirskOSM.py
  python Tools/DownloadNovosibirskOSM.py --bbox 54.75 82.55 55.25 83.35
  python Tools/DownloadNovosibirskOSM.py --tile-degrees 0.08 --pause 3
  python Tools/DownloadNovosibirskOSM.py --resume

Public Overpass is community infrastructure. Requests are serial and paced.
For frequent/large production extracts, use a regional PBF and process locally.
Data © OpenStreetMap contributors, ODbL 1.0.
"""
from __future__ import annotations

import argparse
import json
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

OVERPASS_URLS = [
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
]
DEFAULT_BBOX = (54.75, 82.55, 55.25, 83.35)
USER_AGENT = "SevernyKontur-NovosibirskMapImporter/0.6 (+https://github.com/nikitasibis5-web/Cyberforceshop)"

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
  relation["building"]["type"="multipolygon"]({south},{west},{north},{east});
  node["entrance"]({south},{west},{north},{east});
);
out tags geom;"""
    body = urllib.parse.urlencode({"data": query}).encode("utf-8")
    last_error = None
    for endpoint in OVERPASS_URLS:
        for attempt in range(3):
            request = urllib.request.Request(
                endpoint, data=body,
                headers={"User-Agent": USER_AGENT, "Accept": "application/json"},
            )
            try:
                with urllib.request.urlopen(request, timeout=240) as response:
                    return json.loads(response.read().decode("utf-8"))
            except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as exc:
                last_error = exc
                time.sleep(3 + attempt * 5)
    raise RuntimeError(f"Overpass endpoints failed: {last_error}")

def point_key(point: list[float]) -> tuple[float, float]:
    return (round(point[0], 7), round(point[1], 7))

def stitch_member_rings(members: list[dict], role: str) -> list[list[list[float]]]:
    """Join fragmented relation member ways into closed rings by shared endpoints."""
    pending = []
    for member in members:
        if member.get("type") != "way" or member.get("role", "") != role:
            continue
        coords = [[p["lon"], p["lat"]] for p in member.get("geometry", [])
                  if "lon" in p and "lat" in p]
        if len(coords) >= 2:
            pending.append(coords)

    rings = []
    while pending:
        ring = pending.pop(0)
        changed = True
        while changed and point_key(ring[0]) != point_key(ring[-1]):
            changed = False
            for index, part in enumerate(pending):
                if point_key(ring[-1]) == point_key(part[0]):
                    ring.extend(part[1:])
                elif point_key(ring[-1]) == point_key(part[-1]):
                    ring.extend(reversed(part[:-1]))
                elif point_key(ring[0]) == point_key(part[-1]):
                    ring = part[:-1] + ring
                elif point_key(ring[0]) == point_key(part[0]):
                    ring = list(reversed(part[1:])) + ring
                else:
                    continue
                pending.pop(index)
                changed = True
                break
        if len(ring) >= 4 and point_key(ring[0]) == point_key(ring[-1]):
            rings.append(ring)
    return rings

def point_in_ring(point: list[float], ring: list[list[float]]) -> bool:
    x, y = point
    inside = False
    for i in range(len(ring) - 1):
        x1, y1 = ring[i]
        x2, y2 = ring[i + 1]
        if (y1 > y) != (y2 > y):
            cross = (x2 - x1) * (y - y1) / ((y2 - y1) or 1e-30) + x1
            if x < cross:
                inside = not inside
    return inside

def relation_multipolygon(element: dict) -> dict | None:
    tags = element.get("tags", {})
    members = element.get("members", [])
    outers = stitch_member_rings(members, "outer")
    inners = stitch_member_rings(members, "inner")
    if not outers:
        return None
    polygons = [[outer] for outer in outers]
    for inner in inners:
        owner = next((polygon for polygon in polygons if point_in_ring(inner[0], polygon[0])), None)
        if owner is not None:
            owner.append(inner)
    props = {
        "osm_id": element.get("id"), "osm_type": "relation", "kind": "building",
        "name": tags.get("name") or tags.get("name:ru") or "",
        "highway": "", "building": tags.get("building", "yes"),
        "height": tags.get("height", ""), "building_levels": tags.get("building:levels", ""),
        "width": "", "surface": "", "oneway": "",
        "addr_housenumber": tags.get("addr:housenumber", ""),
        "addr_street": tags.get("addr:street", ""), "addr_city": tags.get("addr:city", ""),
        "shop": tags.get("shop", ""), "amenity": tags.get("amenity", ""),
    }
    geometry = {"type": "MultiPolygon", "coordinates": polygons}
    if len(polygons) == 1:
        geometry = {"type": "Polygon", "coordinates": polygons[0]}
    return {"type": "Feature", "properties": props, "geometry": geometry}

def element_to_feature(element: dict) -> dict | None:
    element_type = element.get("type")
    tags = element.get("tags", {})
    if element_type == "relation":
        if tags.get("type") == "multipolygon" and "building" in tags:
            return relation_multipolygon(element)
        return None
    if element_type == "node":
        if "entrance" not in tags:
            return None
        props = {
            "osm_id": element.get("id"), "osm_type": "node", "kind": "entrance",
            "name": tags.get("name", ""), "entrance": tags.get("entrance", ""),
            "access": tags.get("access", ""), "wheelchair": tags.get("wheelchair", ""),
        }
        return {
            "type": "Feature", "properties": props,
            "geometry": {"type": "Point", "coordinates": [element["lon"], element["lat"]]},
        }
    if element_type != "way":
        return None
    points = element.get("geometry", [])
    coords = [[p["lon"], p["lat"]] for p in points if "lon" in p and "lat" in p]
    if len(coords) < 2:
        return None
    is_building = "building" in tags
    if is_building and len(coords) >= 4 and point_key(coords[0]) == point_key(coords[-1]):
        geometry = {"type": "Polygon", "coordinates": [coords]}
        kind = "building"
    elif not is_building and "highway" in tags:
        geometry = {"type": "LineString", "coordinates": coords}
        kind = "road"
    else:
        return None
    props = {
        "osm_id": element.get("id"), "osm_type": "way", "kind": kind,
        "name": tags.get("name") or tags.get("name:ru") or "",
        "highway": tags.get("highway", ""), "building": tags.get("building", ""),
        "height": tags.get("height", ""), "building_levels": tags.get("building:levels", ""),
        "width": tags.get("width", ""), "surface": tags.get("surface", ""),
        "oneway": tags.get("oneway", ""),
        "addr_housenumber": tags.get("addr:housenumber", ""),
        "addr_street": tags.get("addr:street", ""), "addr_city": tags.get("addr:city", ""),
        "shop": tags.get("shop", ""), "amenity": tags.get("amenity", ""),
    }
    return {"type": "Feature", "properties": props, "geometry": geometry}

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bbox", nargs=4, type=float,
                        metavar=("SOUTH", "WEST", "NORTH", "EAST"), default=DEFAULT_BBOX)
    parser.add_argument("--tile-degrees", type=float, default=0.10)
    parser.add_argument("--pause", type=float, default=2.5)
    parser.add_argument("--output", default="Content/Data/Novosibirsk.geojson")
    parser.add_argument("--resume", action="store_true")
    args = parser.parse_args()
    south, west, north, east = args.bbox
    if not (south < north and west < east):
        parser.error("bbox must be SOUTH WEST NORTH EAST")
    if not (0.02 <= args.tile_degrees <= 0.25):
        parser.error("--tile-degrees must be between 0.02 and 0.25")
    if args.pause < 1.0:
        parser.error("--pause must be at least 1 second")

    output = Path(args.output)
    existing: dict[str, dict] = {}
    if args.resume and output.exists():
        old = json.loads(output.read_text(encoding="utf-8"))
        for feature in old.get("features", []):
            props = feature.get("properties", {})
            key = f'{props.get("osm_type", "way")}:{props.get("osm_id")}'
            if props.get("osm_id") is not None:
                existing[key] = feature
        print(f"Resume: {len(existing)} unique OSM objects loaded.")

    tiles = list(iter_tiles(tuple(args.bbox), args.tile_degrees))
    print(f"Downloading {len(tiles)} serial tiles for bbox {args.bbox}.")
    for index, tile in enumerate(tiles, 1):
        try:
            data = query_tile(tile)
        except urllib.error.HTTPError as exc:
            if exc.code not in (429, 502, 503, 504):
                raise
            delay = 45 if exc.code == 429 else 25
            print(f"HTTP {exc.code}; waiting {delay}s before retry.", file=sys.stderr)
            time.sleep(delay)
            data = query_tile(tile)
        for element in data.get("elements", []):
            feature = element_to_feature(element)
            if feature:
                props = feature["properties"]
                existing[f'{props["osm_type"]}:{props["osm_id"]}'] = feature
        print(f"Tile {index}/{len(tiles)}; {len(existing)} unique ways/relations.")
        if index < len(tiles):
            time.sleep(args.pause)

    features = sorted(existing.values(), key=lambda f: (
        f["properties"]["kind"], f["properties"]["osm_type"], int(f["properties"]["osm_id"])))
    roads = sum(f["properties"]["kind"] == "road" for f in features)
    buildings = len(features) - roads
    geojson = {
        "type": "FeatureCollection", "name": "Novosibirsk OSM urban-area extract",
        "attribution": "© OpenStreetMap contributors, ODbL 1.0",
        "source": "OpenStreetMap Overpass API",
        "bbox_wgs84": [west, south, east, north], "tile_count": len(tiles),
        "features": features,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix(output.suffix + ".tmp")
    temporary.write_text(json.dumps(geojson, ensure_ascii=False), encoding="utf-8")
    temporary.replace(output)
    entrances = sum(f["properties"]["kind"] == "entrance" for f in features)
    print(f"Saved {output}: {roads} road ways, {buildings} building features, {entrances} entrance nodes.")
    print("Multipolygon relation rings are stitched from their member ways; incomplete rings are skipped.")
    print("Attribution: © OpenStreetMap contributors, ODbL 1.0.")
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
