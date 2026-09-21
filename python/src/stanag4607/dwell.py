# SPDX-License-Identifier: Apache-2.0
"""Dwell Segment and Target Report decoder for STANAG 4607 profiles."""
from __future__ import annotations
from dataclasses import dataclass, fields
from typing import Any

from .errors import FormatError, TruncatedDataError
from .primitives import (
    decode_int, decode_mask, decode_signed_binary_angle,
    decode_uint, decode_unsigned_binary_angle, get_bit,
)

DWELL_MASK_BITS = {
    "revisit_index": 63, "dwell_index": 62, "last_dwell_of_revisit": 61,
    "target_report_count": 60, "dwell_time_ms": 59,
    "sensor_latitude_deg": 58, "sensor_longitude_deg": 57,
    "sensor_altitude_m": 56, "latitude_scale_deg": 55,
    "longitude_scale_deg": 54, "sensor_position_uncertainty_along_track_m": 53,
    "sensor_position_uncertainty_cross_track_m": 52,
    "sensor_position_uncertainty_altitude_m": 51, "sensor_track_deg": 50,
    "sensor_speed_mps": 49, "sensor_vertical_velocity_mps": 48,
    "sensor_track_uncertainty_deg": 47, "sensor_speed_uncertainty_mps": 46,
    "sensor_vertical_velocity_uncertainty_mps": 45,
    "platform_heading_deg": 44, "platform_pitch_deg": 43,
    "platform_roll_deg": 42, "dwell_area_center_latitude_deg": 41,
    "dwell_area_center_longitude_deg": 40, "dwell_area_range_half_extent_km": 39,
    "dwell_area_angle_half_extent_deg": 38, "sensor_orientation_heading_deg": 37,
    "sensor_orientation_pitch_deg": 36, "sensor_orientation_roll_deg": 35,
    "minimum_detectable_velocity_mps": 34,
}
TARGET_MASK_BITS = {
    "mti_report_index": 33, "latitude_deg": 32, "longitude_deg": 31,
    "delta_latitude": 30, "delta_longitude": 29, "geodetic_height_m": 28,
    "line_of_sight_velocity_mps": 27, "wrap_velocity_mps": 26,
    "snr_db": 25, "classification": 24, "classification_probability_pct": 23,
    "slant_range_uncertainty_m": 22, "cross_range_uncertainty_m": 21,
    "height_uncertainty_m": 20, "radial_velocity_uncertainty_mps": 19,
    "truth_tag_application": 18, "truth_tag_entity": 17, "radar_cross_section_dbsm": 16,
}

@dataclass(frozen=True, slots=True)
class TargetReport:
    mti_report_index: int | None = None
    latitude_deg: float | None = None
    longitude_deg: float | None = None
    delta_latitude: int | None = None
    delta_longitude: int | None = None
    geodetic_height_m: float | None = None
    line_of_sight_velocity_mps: float | None = None
    wrap_velocity_mps: float | None = None
    snr_db: float | None = None
    classification: int | None = None
    classification_probability_pct: int | None = None
    slant_range_uncertainty_m: float | None = None
    cross_range_uncertainty_m: float | None = None
    height_uncertainty_m: int | None = None
    radial_velocity_uncertainty_mps: float | None = None
    truth_tag_application: int | None = None
    truth_tag_entity: int | None = None
    radar_cross_section_dbsm: float | None = None
    raw: bytes = b""

@dataclass(frozen=True, slots=True)
class DwellSegment:
    existence_mask: int
    revisit_index: int | None = None
    dwell_index: int | None = None
    last_dwell_of_revisit: bool | None = None
    target_report_count: int | None = None
    dwell_time_ms: int | None = None
    sensor_latitude_deg: float | None = None
    sensor_longitude_deg: float | None = None
    sensor_altitude_m: float | None = None
    latitude_scale_deg: float | None = None
    longitude_scale_deg: float | None = None
    sensor_position_uncertainty_along_track_m: float | None = None
    sensor_position_uncertainty_cross_track_m: float | None = None
    sensor_position_uncertainty_altitude_m: float | None = None
    sensor_track_deg: float | None = None
    sensor_speed_mps: float | None = None
    sensor_vertical_velocity_mps: float | None = None
    sensor_track_uncertainty_deg: int | None = None
    sensor_speed_uncertainty_mps: float | None = None
    sensor_vertical_velocity_uncertainty_mps: float | None = None
    platform_heading_deg: float | None = None
    platform_pitch_deg: float | None = None
    platform_roll_deg: float | None = None
    dwell_area_center_latitude_deg: float | None = None
    dwell_area_center_longitude_deg: float | None = None
    dwell_area_range_half_extent_km: float | None = None
    dwell_area_angle_half_extent_deg: float | None = None
    sensor_orientation_heading_deg: float | None = None
    sensor_orientation_pitch_deg: float | None = None
    sensor_orientation_roll_deg: float | None = None
    minimum_detectable_velocity_mps: float | None = None
    target_reports: tuple[TargetReport, ...] = ()
    raw: bytes = b""

class _Cursor:
    def __init__(self, data: bytes): self.data=data; self.pos=0
    def take(self, n:int)->bytes:
        if self.pos+n>len(self.data):
            raise TruncatedDataError(f"dwell field needs {n} byte(s) at payload offset {self.pos}; only {len(self.data)-self.pos} remain")
        out=self.data[self.pos:self.pos+n]; self.pos+=n; return out
    def u(self,n:int)->int: return decode_uint(self.take(n),n)
    def s(self,n:int)->int: return decode_int(self.take(n),n)


def _present(mask:int, name:str, mapping:dict[str,int])->bool:
    return get_bit(mask, mapping[name])


def parse_dwell_segment(payload: bytes, *, strict: bool = True, version_id: str | None = None, framing_family: str | None = None) -> DwellSegment:
    """Decode a Dwell Segment payload, including repeated Target Reports.

    The decoder follows the 64-bit existence mask and therefore also supports
    reduced-bandwidth target locations when their scale factors are present.
    """
    cursor=_Cursor(payload)
    edition_b = (version_id is not None and version_id.startswith("5")) or (version_id is None and framing_family == "edition-b")
    if len(payload)<8: raise TruncatedDataError("dwell payload requires an eight-byte existence mask")
    mask=decode_mask(cursor.take(8),8)
    if strict and (mask & 0xFFFF): raise FormatError("dwell existence-mask spare bits must be zero")
    values: dict[str, Any] = {"existence_mask": mask, "raw": bytes(payload)}
    def p(name:str)->bool: return _present(mask,name,DWELL_MASK_BITS)
    if p("revisit_index"): values["revisit_index"]=cursor.u(2)
    if p("dwell_index"): values["dwell_index"]=cursor.u(2)
    if p("last_dwell_of_revisit"):
        raw=cursor.u(1)
        if strict and raw not in (0,1): raise FormatError(f"invalid last-dwell flag {raw}")
        values["last_dwell_of_revisit"]=bool(raw)
    if p("target_report_count"): values["target_report_count"]=cursor.u(2)
    if p("dwell_time_ms"): values["dwell_time_ms"]=cursor.u(4)
    if p("sensor_latitude_deg"): values["sensor_latitude_deg"]=decode_signed_binary_angle(cursor.s(4),32) / 2.0
    if p("sensor_longitude_deg"): values["sensor_longitude_deg"]=decode_unsigned_binary_angle(cursor.u(4),32)
    if p("sensor_altitude_m"): values["sensor_altitude_m"]=cursor.s(4)/100.0
    if p("latitude_scale_deg"): values["latitude_scale_deg"]=decode_signed_binary_angle(cursor.s(4),32) / 2.0
    if p("longitude_scale_deg"): values["longitude_scale_deg"]=decode_unsigned_binary_angle(cursor.u(4),32)
    if p("sensor_position_uncertainty_along_track_m"): values["sensor_position_uncertainty_along_track_m"]=cursor.u(4)/100.0
    if p("sensor_position_uncertainty_cross_track_m"): values["sensor_position_uncertainty_cross_track_m"]=cursor.u(4)/100.0
    if p("sensor_position_uncertainty_altitude_m"): values["sensor_position_uncertainty_altitude_m"]=cursor.u(2)/10.0
    if p("sensor_track_deg"): values["sensor_track_deg"]=decode_unsigned_binary_angle(cursor.u(2),16)
    if p("sensor_speed_mps"): values["sensor_speed_mps"]=cursor.u(4)/1000.0
    if p("sensor_vertical_velocity_mps"): values["sensor_vertical_velocity_mps"]=cursor.s(1)/10.0
    if p("sensor_track_uncertainty_deg"): values["sensor_track_uncertainty_deg"]=cursor.u(1)
    if p("sensor_speed_uncertainty_mps"): values["sensor_speed_uncertainty_mps"]=cursor.u(2)/1000.0
    if p("sensor_vertical_velocity_uncertainty_mps"): values["sensor_vertical_velocity_uncertainty_mps"]=cursor.u(2)/100.0
    if p("platform_heading_deg"): values["platform_heading_deg"]=decode_unsigned_binary_angle(cursor.u(2),16)
    if p("platform_pitch_deg"): values["platform_pitch_deg"]=decode_signed_binary_angle(cursor.s(2),16) / 2.0
    if p("platform_roll_deg"): values["platform_roll_deg"]=decode_signed_binary_angle(cursor.s(2),16) / 2.0
    if p("dwell_area_center_latitude_deg"): values["dwell_area_center_latitude_deg"]=decode_signed_binary_angle(cursor.s(4),32) / 2.0
    if p("dwell_area_center_longitude_deg"): values["dwell_area_center_longitude_deg"]=decode_unsigned_binary_angle(cursor.u(4),32)
    if p("dwell_area_range_half_extent_km"): values["dwell_area_range_half_extent_km"]=cursor.u(2)/128.0
    if p("dwell_area_angle_half_extent_deg"): values["dwell_area_angle_half_extent_deg"]=decode_unsigned_binary_angle(cursor.u(2),16)
    if p("sensor_orientation_heading_deg"): values["sensor_orientation_heading_deg"]=decode_unsigned_binary_angle(cursor.u(2),16)
    if p("sensor_orientation_pitch_deg"): values["sensor_orientation_pitch_deg"]=decode_signed_binary_angle(cursor.s(2),16) / 2.0
    if p("sensor_orientation_roll_deg"): values["sensor_orientation_roll_deg"]=decode_signed_binary_angle(cursor.s(2),16) / 2.0
    if p("minimum_detectable_velocity_mps"): values["minimum_detectable_velocity_mps"]=cursor.u(1)/10.0

    count=values.get("target_report_count",0) or 0
    reports=[]
    for _ in range(count):
        start=cursor.pos; tv:dict[str,Any]={}
        def t(name:str)->bool: return _present(mask,name,TARGET_MASK_BITS)
        if t("mti_report_index"): tv["mti_report_index"]=cursor.u(2)
        if t("latitude_deg"): tv["latitude_deg"]=decode_signed_binary_angle(cursor.s(4),32) / 2.0
        if t("longitude_deg"): tv["longitude_deg"]=decode_unsigned_binary_angle(cursor.u(4),32)
        if t("delta_latitude"): tv["delta_latitude"]=cursor.s(2)
        if t("delta_longitude"): tv["delta_longitude"]=cursor.s(2)
        if t("geodetic_height_m"): tv["geodetic_height_m"]=(cursor.s(4)/100.0 if edition_b else float(cursor.s(2)))
        if t("line_of_sight_velocity_mps"): tv["line_of_sight_velocity_mps"]=cursor.s(2)/100.0
        if t("wrap_velocity_mps"): tv["wrap_velocity_mps"]=cursor.u(2)/100.0
        if t("snr_db"): tv["snr_db"]=(cursor.s(2)/100.0 if edition_b else float(cursor.s(1)))
        if t("classification"): tv["classification"]=cursor.u(1)
        if t("classification_probability_pct"): tv["classification_probability_pct"]=cursor.u(1)
        if t("slant_range_uncertainty_m"): tv["slant_range_uncertainty_m"]=cursor.u(2)/100.0
        if t("cross_range_uncertainty_m"): tv["cross_range_uncertainty_m"]=cursor.u(2)/10.0
        if t("height_uncertainty_m"): tv["height_uncertainty_m"]=cursor.u(1)
        if t("radial_velocity_uncertainty_mps"): tv["radial_velocity_uncertainty_mps"]=cursor.u(2)/100.0
        if t("truth_tag_application"): tv["truth_tag_application"]=cursor.u(1)
        if t("truth_tag_entity"): tv["truth_tag_entity"]=cursor.u(4)
        if t("radar_cross_section_dbsm"): tv["radar_cross_section_dbsm"]=(cursor.s(2)/100.0 if edition_b else cursor.s(1)/2.0)
        tv["raw"]=bytes(payload[start:cursor.pos])
        # Recover absolute low-resolution coordinates when scale factors exist.
        if tv.get("latitude_deg") is None and tv.get("delta_latitude") is not None and values.get("latitude_scale_deg") is not None and values.get("dwell_area_center_latitude_deg") is not None:
            tv["latitude_deg"]=values["dwell_area_center_latitude_deg"] + tv["delta_latitude"]*values["latitude_scale_deg"]
        if tv.get("longitude_deg") is None and tv.get("delta_longitude") is not None and values.get("longitude_scale_deg") is not None and values.get("dwell_area_center_longitude_deg") is not None:
            tv["longitude_deg"]=(values["dwell_area_center_longitude_deg"] + tv["delta_longitude"]*values["longitude_scale_deg"]) % 360.0
        reports.append(TargetReport(**tv))
    if strict and cursor.pos != len(payload):
        raise FormatError(f"{len(payload)-cursor.pos} unconsumed byte(s) remain in Dwell Segment payload")
    values["target_reports"]=tuple(reports)
    return DwellSegment(**values)
