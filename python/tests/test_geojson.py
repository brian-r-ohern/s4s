# SPDX-License-Identifier: Apache-2.0
from datetime import datetime, timezone
from pathlib import Path

from stanag4607.geojson import feature_collection
from stanag4607.model import (ExerciseIndicator, Packet, PacketHeader, SecurityClassification,
                              SecurityCode, Segment, SegmentHeader, SegmentType)
from stanag4607.reader import read_packets
from stanag4607.segments import PlatformLocationSegment
from stanag4607.writer import encode_semantic


SAMPLE = Path(__file__).parents[2] / "test-data" / "4607" / "Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607"


def test_public_sample_geojson_geometry_and_metadata():
    data, counts = feature_collection(read_packets(SAMPLE), str(SAMPLE))
    assert data["type"] == "FeatureCollection"
    assert counts == {
        "jobs": 1,
        "nav_tracks": 0,
        "nav_points": 0,
        "dwells": 154,
        "detections": 218,
        "omitted_missing_geometry": 0,
    }
    features = data["features"]
    assert {f["properties"]["feature_type"] for f in features} == {"job", "dwell", "detection"}
    job = next(f for f in features if f["properties"]["feature_type"] == "job")
    assert job["geometry"]["type"] == "Polygon"
    assert job["properties"]["filename"] == SAMPLE.name
    assert job["geometry"]["coordinates"][0][0] == job["geometry"]["coordinates"][0][-1]
    dwell = next(f for f in features if f["properties"]["feature_type"] == "dwell")
    assert dwell["geometry"]["type"] == "Polygon"
    assert len(dwell["geometry"]["coordinates"][0]) == 5
    assert dwell["geometry"]["coordinates"][0][0] == dwell["geometry"]["coordinates"][0][-1]
    detection = next(f for f in features if f["properties"]["feature_type"] == "detection")
    lon, lat = detection["geometry"]["coordinates"]
    assert -180 <= lon <= 180
    assert -90 <= lat <= 90


def test_geojson_time_window_is_inclusive():
    packets = read_packets(SAMPLE)
    full, _ = feature_collection(packets, str(SAMPLE))
    timestamps = sorted({f["properties"]["timestamp"] for f in full["features"]
                         if f["properties"]["feature_type"] == "dwell"})
    selected = timestamps[len(timestamps) // 2]
    instant = datetime.fromisoformat(selected.replace("Z", "+00:00")).astimezone(timezone.utc)
    windowed, counts = feature_collection(packets, str(SAMPLE), instant, instant)
    assert counts["dwells"] >= 1
    for feature in windowed["features"]:
        if "timestamp" in feature["properties"]:
            assert feature["properties"]["timestamp"] == selected


def test_platform_locations_form_nav_line_and_obey_time_window():
    header = PacketHeader("50", 0, "XN", SecurityClassification.UNCLASSIFIED, "NS",
                          SecurityCode.NONE, ExerciseIndicator.OPERATION_REAL, "PLATFORM", 17, 9, b"",
                          framing_family="edition-b", header_size=48,
                          reference_year=2026, reference_month=8, reference_day=20, timestamp_ms=0)
    def nav_segment(ms, lat, lon):
        payload = encode_semantic(PlatformLocationSegment(ms, lat, lon, 1000, 90, 100, 0), version_id="50")
        return Segment(SegmentHeader(SegmentType.ATTACHED_TARGET, len(payload)+5, b""), payload, 0, b"")
    packet = Packet(header, (nav_segment(1000, 40, -75), nav_segment(2000, 40.1, -74.9),
                             nav_segment(3000, 40.2, -74.8)), 0, b"")
    start = datetime(2026, 8, 20, 0, 0, 1, tzinfo=timezone.utc)
    stop = datetime(2026, 8, 20, 0, 0, 2, tzinfo=timezone.utc)
    data, counts = feature_collection((packet,), "nav.4607", start, stop)
    assert counts["nav_tracks"] == 1
    assert counts["nav_points"] == 2
    nav = data["features"][0]
    assert nav["properties"] == {"feature_type": "nav", "platform_id": "PLATFORM", "mission_id": 17,
                                  "start_time": "2026-08-20T00:00:01.000Z", "stop_time": "2026-08-20T00:00:02.000Z"}
    assert nav["geometry"]["type"] == "LineString"
    assert len(nav["geometry"]["coordinates"]) == 2
