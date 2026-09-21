# SPDX-License-Identifier: Apache-2.0
"""Filtered GeoJSON projection for the supported STANAG 4607 spatial records."""
from __future__ import annotations

from collections import defaultdict
from datetime import datetime, timedelta, timezone
from math import asin, atan2, cos, degrees, radians, sin
from pathlib import Path
from typing import Iterable

from .dwell import DwellSegment, TargetReport, parse_dwell_segment
from .model import Packet
from .segments import decode_job_definition, decode_mission, decode_platform_location

EARTH_RADIUS_M = 6371008.8


def _iso(dt: datetime | None) -> str | None:
    if dt is None:
        return None
    return dt.astimezone(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z")


def _norm_lon(lon: float) -> float:
    value = (lon + 180.0) % 360.0 - 180.0
    return 180.0 if value == -180.0 and lon > 0 else value


def _point(longitude: float, latitude: float) -> list[float]:
    """Return stable RFC 7946 coordinate order and precision."""
    return [round(_norm_lon(longitude), 10), round(latitude, 10)]


def _target_position(t: TargetReport, d: DwellSegment) -> tuple[float, float] | None:
    if t.latitude_deg is not None and t.longitude_deg is not None:
        return t.latitude_deg, _norm_lon(t.longitude_deg)
    values = (t.delta_latitude, t.delta_longitude, d.latitude_scale_deg, d.longitude_scale_deg,
              d.dwell_area_center_latitude_deg, d.dwell_area_center_longitude_deg)
    if None in values:
        return None
    return (d.dwell_area_center_latitude_deg + t.delta_latitude * d.latitude_scale_deg,
            _norm_lon(d.dwell_area_center_longitude_deg + t.delta_longitude * d.longitude_scale_deg))


def _bearing_and_distance(a: tuple[float, float], b: tuple[float, float]) -> tuple[float, float]:
    p1, p2 = radians(a[0]), radians(b[0]); dl = radians(b[1] - a[1])
    y = sin(dl) * cos(p2); x = cos(p1) * sin(p2) - sin(p1) * cos(p2) * cos(dl)
    bearing = (degrees(atan2(y, x)) + 360.0) % 360.0
    h = sin((p2-p1)/2)**2 + cos(p1)*cos(p2)*sin(dl/2)**2
    distance = 2 * EARTH_RADIUS_M * asin(min(1.0, h**0.5))
    return bearing, distance


def _destination(origin: tuple[float, float], bearing_deg: float, distance_m: float) -> list[float]:
    p1, l1, b, ad = radians(origin[0]), radians(origin[1]), radians(bearing_deg), distance_m/EARTH_RADIUS_M
    p2 = asin(sin(p1)*cos(ad) + cos(p1)*sin(ad)*cos(b))
    l2 = l1 + atan2(sin(b)*sin(ad)*cos(p1), cos(ad)-sin(p1)*sin(p2))
    return _point(degrees(l2), degrees(p2))


def _dwell_wedge(d: DwellSegment) -> list[list[float]] | None:
    required = (d.sensor_latitude_deg, d.sensor_longitude_deg,
                d.dwell_area_center_latitude_deg, d.dwell_area_center_longitude_deg,
                d.dwell_area_range_half_extent_km, d.dwell_area_angle_half_extent_deg)
    if None in required:
        return None
    sensor = (d.sensor_latitude_deg, _norm_lon(d.sensor_longitude_deg))
    center = (d.dwell_area_center_latitude_deg, _norm_lon(d.dwell_area_center_longitude_deg))
    bearing, center_range = _bearing_and_distance(sensor, center)
    half_range = max(0.0, d.dwell_area_range_half_extent_km * 1000.0)
    near = max(0.0, center_range-half_range); far = center_range+half_range
    half_angle = max(0.0, d.dwell_area_angle_half_extent_deg)
    ring = [_destination(sensor,bearing-half_angle,near), _destination(sensor,bearing-half_angle,far),
            _destination(sensor,bearing+half_angle,far), _destination(sensor,bearing+half_angle,near)]
    ring.append(ring[0])
    return ring


def _reference_dates(packets: Iterable[Packet]) -> dict[tuple[str, int], datetime]:
    result = {}
    for p in packets:
        if p.header.framing_family != "legacy":
            continue
        for seg in p.segments:
            if seg.header.segment_type_value != 1:
                continue
            try:
                m = decode_mission(seg.payload, edition_b=False, strict=False)
                if None not in (m.reference_year, m.reference_month, m.reference_day):
                    result[(p.header.platform_id,p.header.mission_id)] = datetime(m.reference_year,m.reference_month,m.reference_day,tzinfo=timezone.utc)
            except Exception:
                pass
    return result


def _time(packet: Packet, milliseconds: int | None, refs: dict[tuple[str,int],datetime]) -> datetime | None:
    h = packet.header
    if h.framing_family == "edition-b" and None not in (h.reference_year,h.reference_month,h.reference_day):
        base = datetime(h.reference_year,h.reference_month,h.reference_day,tzinfo=timezone.utc)
        return base + timedelta(milliseconds=milliseconds if milliseconds is not None else (h.timestamp_ms or 0))
    base = refs.get((h.platform_id,h.mission_id))
    return base + timedelta(milliseconds=milliseconds) if base is not None and milliseconds is not None else None


def feature_collection(packets: Iterable[Packet], input_filename: str,
                       start_time: datetime | None = None, end_time: datetime | None = None) -> tuple[dict, dict[str,int]]:
    packets = tuple(packets); refs = _reference_dates(packets); filename = Path(input_filename).name
    jobs = {}; nav = defaultdict(list); dwells = []; detections = []; active_jobs = set(); times = []
    omitted = 0; nav_points = 0
    for p in packets:
        h = p.header; edb = h.framing_family == "edition-b" or h.version_id.startswith("5")
        for seg in p.segments:
            st = seg.header.segment_type_value
            try:
                if st == 5:
                    j = decode_job_definition(seg.payload, edition_b=edb, strict=False)
                    if len(j.bounding_area) >= 3:
                        ring = [_point(lon, lat) for lat,lon in j.bounding_area]
                        ring.append(ring[0]); job_id=int(j.job_id if j.job_id is not None else h.job_id); jobs[(job_id,tuple(tuple(x) for x in ring))]=(job_id,ring)
                    else: omitted += 1
                elif (st == 9 and edb) or (st == 13 and not edb):
                    loc = decode_platform_location(seg.payload, edition_b=edb, strict=False)
                    ts = _time(p,loc.location_time_ms,refs)
                    if (start_time is not None and (ts is None or ts < start_time)) or (end_time is not None and (ts is None or ts > end_time)):
                        continue
                    if not (-90 <= loc.latitude_deg <= 90): omitted += 1; continue
                    key = (h.platform_id,int(h.mission_id)); nav[key].append((ts,_point(loc.longitude_deg, loc.latitude_deg))); nav_points += 1
                    active_jobs.add(int(h.job_id));
                    if ts is not None: times.append(ts)
                elif st == 2:
                    d = parse_dwell_segment(seg.payload,version_id=h.version_id,framing_family=h.framing_family,strict=False)
                    ts = _time(p,d.dwell_time_ms,refs)
                    if (start_time is not None and (ts is None or ts < start_time)) or (end_time is not None and (ts is None or ts > end_time)):
                        continue
                    wedge = _dwell_wedge(d)
                    if wedge is None: omitted += 1
                    else: dwells.append((ts,wedge))
                    active_jobs.add(int(h.job_id));
                    if ts is not None: times.append(ts)
                    for target in d.target_reports:
                        pos = _target_position(target,d)
                        if pos is None or not (-90 <= pos[0] <= 90): omitted += 1; continue
                        detections.append((ts,_point(pos[1], pos[0])))
            except Exception:
                omitted += 1
    file_start = min(times) if times else None; file_stop = max(times) if times else None
    features = []
    for job_id,ring in sorted(jobs.values(),key=lambda x:(x[0],x[1])):
        if active_jobs and job_id not in active_jobs: continue
        features.append({"type":"Feature","properties":{"feature_type":"job","filename":filename,"start_time":_iso(file_start),"stop_time":_iso(file_stop),"job_id":job_id},"geometry":{"type":"Polygon","coordinates":[ring]}})
    for (platform,mission),points in sorted(nav.items()):
        points.sort(key=lambda x:((x[0] or datetime.min.replace(tzinfo=timezone.utc)),x[1]))
        if len(points) < 2: omitted += len(points); continue
        features.append({"type":"Feature","properties":{"feature_type":"nav","platform_id":platform,"mission_id":mission,"start_time":_iso(points[0][0]),"stop_time":_iso(points[-1][0])},"geometry":{"type":"LineString","coordinates":[x[1] for x in points]}})
    for ts,ring in dwells:
        features.append({"type":"Feature","properties":{"feature_type":"dwell","filename":filename,"timestamp":_iso(ts)},"geometry":{"type":"Polygon","coordinates":[ring]}})
    for ts,point in detections:
        features.append({"type":"Feature","properties":{"feature_type":"detection","filename":filename,"timestamp":_iso(ts)},"geometry":{"type":"Point","coordinates":point}})
    counts = {"jobs":sum(f["properties"]["feature_type"]=="job" for f in features),"nav_tracks":sum(f["properties"]["feature_type"]=="nav" for f in features),"nav_points":nav_points,"dwells":len(dwells),"detections":len(detections),"omitted_missing_geometry":omitted}
    return {"type":"FeatureCollection","features":features},counts
