#!/usr/bin/env python3
"""Offline unit tests for the OSM geometry conversion helpers."""
import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).with_name("DownloadNovosibirskOSM.py")
SPEC = importlib.util.spec_from_file_location("novosibirsk_osm", MODULE_PATH)
OSM = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(OSM)

class RingStitchingTests(unittest.TestCase):
    def test_stitches_reversed_member_segments(self):
        members = [
            {"type": "way", "role": "outer", "geometry": [
                {"lon": 0, "lat": 0}, {"lon": 1, "lat": 0}]},
            {"type": "way", "role": "outer", "geometry": [
                {"lon": 0, "lat": 1}, {"lon": 1, "lat": 1}]},
            {"type": "way", "role": "outer", "geometry": [
                {"lon": 1, "lat": 0}, {"lon": 1, "lat": 1}]},
            {"type": "way", "role": "outer", "geometry": [
                {"lon": 0, "lat": 1}, {"lon": 0, "lat": 0}]},
        ]
        rings = OSM.stitch_member_rings(members, "outer")
        self.assertEqual(len(rings), 1)
        self.assertEqual(OSM.point_key(rings[0][0]), OSM.point_key(rings[0][-1]))
        self.assertEqual(len(rings[0]), 5)

    def test_relation_keeps_inner_courtyard(self):
        outer = [
            {"lon": 0, "lat": 0}, {"lon": 4, "lat": 0},
            {"lon": 4, "lat": 4}, {"lon": 0, "lat": 4},
            {"lon": 0, "lat": 0},
        ]
        inner = [
            {"lon": 1, "lat": 1}, {"lon": 2, "lat": 1},
            {"lon": 2, "lat": 2}, {"lon": 1, "lat": 2},
            {"lon": 1, "lat": 1},
        ]
        feature = OSM.relation_multipolygon({
            "id": 77, "tags": {"building": "yes"},
            "members": [
                {"type": "way", "role": "outer", "geometry": outer},
                {"type": "way", "role": "inner", "geometry": inner},
            ],
        })
        self.assertIsNotNone(feature)
        self.assertEqual(feature["geometry"]["type"], "Polygon")
        self.assertEqual(len(feature["geometry"]["coordinates"]), 2)
        self.assertEqual(feature["properties"]["osm_type"], "relation")


    def test_entrance_node_exports_as_point_feature(self):
        feature = OSM.element_to_feature({
            "type": "node", "id": 501, "lat": 55.01, "lon": 82.91,
            "tags": {"entrance": "main", "wheelchair": "yes"},
        })
        self.assertIsNotNone(feature)
        self.assertEqual(feature["properties"]["kind"], "entrance")
        self.assertEqual(feature["properties"]["osm_type"], "node")
        self.assertEqual(feature["geometry"]["type"], "Point")
        self.assertEqual(feature["geometry"]["coordinates"], [82.91, 55.01])

    def test_open_outer_ring_is_skipped(self):
        members = [{"type": "way", "role": "outer", "geometry": [
            {"lon": 0, "lat": 0}, {"lon": 1, "lat": 0},
            {"lon": 1, "lat": 1},
        ]}]
        self.assertEqual(OSM.stitch_member_rings(members, "outer"), [])

if __name__ == "__main__":
    unittest.main()
