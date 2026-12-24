#!/usr/bin/env python3
"""Download OpenStreetMap roads and building footprints for a Novosibirsk area.

Usage:
  python Tools/DownloadNovosibirskOSM.py
  python Tools/DownloadNovosibirskOSM.py --bbox 54.96 82.85 55.10 83.02

The output is GeoJSON. Copy it to Content/Data/Novosibirsk.geojson in the UE project.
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
DEFAULT_BBOX = (54.96, 82.85, 55.10, 83.02)  # south, west, north, east; central Novosibirsk

def download(bbox: tuple[float, float, float, float]) -> dict:
    south, west, north, east = bbox
    query = f"""[out:json][timeout:180];
(
  way["highway"]({south},{west},{north},{east});
  way["building"]({south},{west},{north},{east});
);
out tags geom;"""
    body = urllib.parse.urlencode({"data": query}).encode("utf-8")
    last_error = None
    for endpoint in OVERPASS_URLS:
        for attempt in range(3):
            request = urllib.request.Request(
                endpoint, data=body,
                headers={"User-Agent": "NovosibirskOpenWorld/0.2 (OpenStreetMap data importer)"}
            )
            try:
                with urllib.request.urlopen(request, timeout=240) as response:
                    return json.loads(response.read().decode("utf-8"))
            except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as exc:
                last_error = exc
                time.sleep(2 + attempt * 3)
    raise RuntimeError(f"Overpass download failed: {last_error}")

def to_geojson(osm: dict) -> dict:
    features = []
    for element in osm.get("elements", []):
        if element.get("type") != "way":
            continue
        tags = element.get("tags", {})
        points = element.get("geometry", [])
        coords = [[p["lon"], p["lat"]] for p in points if "lon" in p and "lat" in p]
        if len(coords) < 2:
            continue

        is_building = "building" in tags
        if is_building and len(coords) >= 4 and coords[0] == coords[-1]:
            geometry = {"type": "Polygon", "coordinates": [coords]}
            kind = "building"
        elif not is_building and "highway" in tags:
            geometry = {"type": "LineString", "coordinates": coords}
            kind = "road"
        else:
            continue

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
        }
        features.append({"type": "Feature", "properties": props, "geometry": geometry})

    return {
        "type": "FeatureCollection",
        "name": "Novosibirsk Open World OSM extract",
        "attribution": "© OpenStreetMap contributors, ODbL 1.0",
        "bbox_wgs84": osm.get("bbox"),
        "features": features,
    }

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bbox", nargs=4, type=float, metavar=("SOUTH", "WEST", "NORTH", "EAST"),
                        default=DEFAULT_BBOX)
    parser.add_argument("--output", default="Content/Data/Novosibirsk.geojson")
    args = parser.parse_args()
    south, west, north, east = args.bbox
    if not (south < north and west < east):
        parser.error("bbox must be SOUTH WEST NORTH EAST")
    print(f"Downloading OSM ways for bbox {args.bbox} ...")
    osm = download(tuple(args.bbox))
    geojson = to_geojson(osm)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(geojson, ensure_ascii=False), encoding="utf-8")
    roads = sum(f["properties"]["kind"] == "road" for f in geojson["features"])
    buildings = sum(f["properties"]["kind"] == "building" for f in geojson["features"])
    print(f"Saved {output}: {roads} roads, {buildings} building footprints.")
    print("Attribution: © OpenStreetMap contributors, ODbL 1.0.")
    return 0

if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
