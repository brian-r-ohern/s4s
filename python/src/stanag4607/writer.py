# SPDX-License-Identifier: Apache-2.0
"""STANAG 4607 binary writers.

The packet/segment writers always
recalculate declared lengths.  ``preserve_raw=True`` is intended for lossless
rewrite/sort use-cases; semantic payload writers are used when callers build or
modify typed objects.
"""
from __future__ import annotations
from dataclasses import replace
from datetime import date, timedelta
from typing import Iterable, Any

from .model import Packet, PacketHeader, Segment, SegmentHeader
from .primitives import (
    encode_ascii, encode_int, encode_mask, encode_signed_binary_angle,
    encode_uint, encode_unsigned_binary_angle,
)
from .dwell import DwellSegment, TargetReport, DWELL_MASK_BITS, TARGET_MASK_BITS
from .segments import (
    MissionSegment, FreeTextSegment, TestStatusSegment, ProcessingHistorySegment,
    PlatformLocationSegment, JobRequestSegment, JobAcknowledgeSegment,
    JobDefinitionSegment, HrrSegment, MaritimeModeSegment, PacketSecuritySegment,
)
from .versioning import SYNC_PATTERN


def _u(v:int,n:int,field:str|None=None)->bytes:
    iv=int(v)
    try:return encode_uint(iv,n)
    except OverflowError as exc:
        if field is None: raise
        maximum=(1<<(8*n))-1
        raise OverflowError(f'{field} value={iv} out of range for U{8*n} (0..{maximum})') from exc
def _s(v:int,n:int,field:str|None=None)->bytes:
    iv=int(v)
    try:return encode_int(iv,n)
    except OverflowError as exc:
        if field is None: raise
        bits=8*n; minimum=-(1<<(bits-1)); maximum=(1<<(bits-1))-1
        raise OverflowError(f'{field} value={iv} out of range for I{bits} ({minimum}..{maximum})') from exc
def _round(v:float)->int:return int(round(v))
def _ba(v:float,bits:int)->int:return encode_unsigned_binary_angle(v%360.0,bits)
def _sa(v:float,bits:int)->int:return encode_signed_binary_angle(v,bits)
def _sa_lat(v:float,bits:int)->int:
    # 4607 latitude encodings use half of the generic SA full circle range.
    return _sa(v*2.0,bits)

def _b16(v:float)->int:return _round(v*128.0)
def _b32(v:float)->int:return _round(v*(1<<24))
def _h32(v:float)->int:
    sign=1 if v<0 else 0; x=abs(v); integer=int(x); frac=_round((x-integer)*65536.0)&0xffff
    return (sign<<31)|((integer&0x7fff)<<16)|frac

def encode_packet_header(header:PacketHeader, *, packet_size:int|None=None, version_id:str|None=None)->bytes:
    version=version_id or header.version_id
    size=header.packet_size if packet_size is None else packet_size
    cls=header.security_classification_value; ex=header.exercise_indicator_value
    edb=header.framing_family in {"edition-b","sync-unknown"} or version.startswith("5")
    if edb:
        if None in (header.reference_year,header.reference_month,header.reference_day,header.timestamp_ms):
            raise ValueError("Edition B packet headers require reference date and timestamp")
        return b''.join((SYNC_PATTERN,encode_ascii(version,2),_u(size,4),encode_ascii(header.nationality,2),_u(cls,1),
            encode_ascii(header.security_classification_system,2),_u(header.security_code_value,2),_u(ex,1),encode_ascii(header.platform_id,10),
            _u(header.mission_id,4),_u(header.job_id,4),_u(header.reference_year,2),_u(header.reference_month,1),_u(header.reference_day,1),_u(header.timestamp_ms,4)))
    return b''.join((encode_ascii(version,2),_u(size,4),encode_ascii(header.nationality,2),_u(cls,1),
        encode_ascii(header.security_classification_system,2),_u(header.security_code_value,2),_u(ex,1),encode_ascii(header.platform_id,10),
        _u(header.mission_id,4),_u(header.job_id,4)))


def encode_segment_header(segment_type:int, segment_size:int)->bytes:
    return _u(segment_type,1)+_u(segment_size,4)


def _present(mask:int,name:str,mapping:dict[str,int])->bool:return bool(mask&(1<<mapping[name]))

def encode_dwell(d:DwellSegment, *, version_id:str="41", preserve_raw:bool=False)->bytes:
    if preserve_raw and d.raw:return bytes(d.raw)
    m=d.existence_mask; edb=version_id.startswith('5'); out=bytearray(encode_mask(m,8))
    def p(n):return _present(m,n,DWELL_MASK_BITS)
    if p('revisit_index'):out+=_u(d.revisit_index or 0,2)
    if p('dwell_index'):out+=_u(d.dwell_index or 0,2)
    if p('last_dwell_of_revisit'):out+=_u(1 if d.last_dwell_of_revisit else 0,1)
    if p('target_report_count'):out+=_u(d.target_report_count if d.target_report_count is not None else len(d.target_reports),2)
    if p('dwell_time_ms'):out+=_u(d.dwell_time_ms or 0,4)
    if p('sensor_latitude_deg'):out+=_s(_sa_lat(d.sensor_latitude_deg or 0,32),4)
    if p('sensor_longitude_deg'):out+=_u(_ba(d.sensor_longitude_deg or 0,32),4)
    if p('sensor_altitude_m'):out+=_s(_round((d.sensor_altitude_m or 0)*100),4)
    if p('latitude_scale_deg'):out+=_s(_sa_lat(d.latitude_scale_deg or 0,32),4)
    if p('longitude_scale_deg'):out+=_u(_ba(d.longitude_scale_deg or 0,32),4)
    for name,scale,width,signed in (
        ('sensor_position_uncertainty_along_track_m',100,4,False),('sensor_position_uncertainty_cross_track_m',100,4,False),
        ('sensor_position_uncertainty_altitude_m',10,2,False)):
        if p(name):out+=( _s if signed else _u)(_round((getattr(d,name) or 0)*scale),width)
    if p('sensor_track_deg'):out+=_u(_ba(d.sensor_track_deg or 0,16),2)
    if p('sensor_speed_mps'):out+=_u(_round((d.sensor_speed_mps or 0)*1000),4)
    if p('sensor_vertical_velocity_mps'):out+=_s(_round((d.sensor_vertical_velocity_mps or 0)*10),1)
    if p('sensor_track_uncertainty_deg'):out+=_u(d.sensor_track_uncertainty_deg or 0,1)
    if p('sensor_speed_uncertainty_mps'):out+=_u(_round((d.sensor_speed_uncertainty_mps or 0)*1000),2)
    if p('sensor_vertical_velocity_uncertainty_mps'):out+=_u(_round((d.sensor_vertical_velocity_uncertainty_mps or 0)*100),2)
    if p('platform_heading_deg'):out+=_u(_ba(d.platform_heading_deg or 0,16),2)
    if p('platform_pitch_deg'):out+=_s(_sa(d.platform_pitch_deg or 0,16),2)
    if p('platform_roll_deg'):out+=_s(_sa(d.platform_roll_deg or 0,16),2)
    if p('dwell_area_center_latitude_deg'):out+=_s(_sa_lat(d.dwell_area_center_latitude_deg or 0,32),4)
    if p('dwell_area_center_longitude_deg'):out+=_u(_ba(d.dwell_area_center_longitude_deg or 0,32),4)
    if p('dwell_area_range_half_extent_km'):out+=_u(_b16(d.dwell_area_range_half_extent_km or 0),2)
    if p('dwell_area_angle_half_extent_deg'):out+=_u(_ba(d.dwell_area_angle_half_extent_deg or 0,16),2)
    if p('sensor_orientation_heading_deg'):out+=_u(_ba(d.sensor_orientation_heading_deg or 0,16),2)
    if p('sensor_orientation_pitch_deg'):out+=_s(_sa(d.sensor_orientation_pitch_deg or 0,16),2)
    if p('sensor_orientation_roll_deg'):out+=_s(_sa(d.sensor_orientation_roll_deg or 0,16),2)
    if p('minimum_detectable_velocity_mps'):out+=_u(_round((d.minimum_detectable_velocity_mps or 0)*10),1)
    if (d.target_report_count or len(d.target_reports)):
        for i,t in enumerate(d.target_reports):
            try: out+=encode_target_report(t,m,version_id=version_id,preserve_raw=preserve_raw)
            except OverflowError as exc: raise OverflowError(f'target[{i}].{exc}') from exc
    return bytes(out)


def encode_target_report(t:TargetReport, mask:int, *, version_id:str="41", preserve_raw:bool=False)->bytes:
    if preserve_raw and t.raw:return bytes(t.raw)
    edb=version_id.startswith('5'); out=bytearray(); p=lambda n:_present(mask,n,TARGET_MASK_BITS)
    if p('mti_report_index'):out+=_u(t.mti_report_index or 0,2,'mti_report_index')
    if p('latitude_deg'):out+=_s(_sa_lat(t.latitude_deg or 0,32),4,'latitude_deg')
    if p('longitude_deg'):out+=_u(_ba(t.longitude_deg or 0,32),4,'longitude_deg')
    if p('delta_latitude'):out+=_s(t.delta_latitude or 0,2,'delta_latitude')
    if p('delta_longitude'):out+=_s(t.delta_longitude or 0,2,'delta_longitude')
    if p('geodetic_height_m'):out+=_s(_round((t.geodetic_height_m or 0)*(100 if edb else 1)),4 if edb else 2,'geodetic_height_m')
    if p('line_of_sight_velocity_mps'):out+=_s(_round((t.line_of_sight_velocity_mps or 0)*100),2,'line_of_sight_velocity_mps')
    if p('wrap_velocity_mps'):out+=_u(_round((t.wrap_velocity_mps or 0)*100),2,'wrap_velocity_mps')
    if p('snr_db'):out+=_s(_round((t.snr_db or 0)*(100 if edb else 1)),2 if edb else 1,'snr_db')
    if p('classification'):out+=_u(t.classification or 0,1,'classification')
    if p('classification_probability_pct'):out+=_u(t.classification_probability_pct or 0,1,'classification_probability_pct')
    if p('slant_range_uncertainty_m'):out+=_u(_round((t.slant_range_uncertainty_m or 0)*100),2,'slant_range_uncertainty_m')
    if p('cross_range_uncertainty_m'):out+=_u(_round((t.cross_range_uncertainty_m or 0)*10),2,'cross_range_uncertainty_m')
    if p('height_uncertainty_m'):out+=_u(t.height_uncertainty_m or 0,1,'height_uncertainty_m')
    if p('radial_velocity_uncertainty_mps'):out+=_u(_round((t.radial_velocity_uncertainty_mps or 0)*100),2,'radial_velocity_uncertainty_mps')
    if p('truth_tag_application'):out+=_u(t.truth_tag_application or 0,1,'truth_tag_application')
    if p('truth_tag_entity'):out+=_u(t.truth_tag_entity or 0,4,'truth_tag_entity')
    if p('radar_cross_section_dbsm'):out+=_s(_round((t.radar_cross_section_dbsm or 0)*(100 if edb else 2)),2 if edb else 1,'radar_cross_section_dbsm')
    return bytes(out)


def encode_semantic(obj:Any, *, version_id:str='41', preserve_raw:bool=False)->bytes:
    edb=version_id.startswith('5')
    if preserve_raw and getattr(obj,'raw',b''): return bytes(obj.raw)
    if isinstance(obj,DwellSegment):return encode_dwell(obj,version_id=version_id,preserve_raw=preserve_raw)
    if isinstance(obj,MissionSegment):
        b=encode_ascii(obj.mission_plan,12)+encode_ascii(obj.flight_plan,12)+_u(obj.platform_type,1)+encode_ascii(obj.platform_configuration,10)
        if not edb:b+=_u(obj.reference_year or 0,2)+_u(obj.reference_month or 0,1)+_u(obj.reference_day or 0,1)
        return b
    if isinstance(obj,FreeTextSegment):return encode_ascii(obj.originator_id,10)+encode_ascii(obj.recipient_id,10)+obj.text.encode('ascii')
    if isinstance(obj,TestStatusSegment):
        b=_u(obj.job_id,4)+_u(obj.revisit_index,2)+_u(obj.dwell_index,2)
        if obj.dwell_time_ms is not None:b+=_u(obj.dwell_time_ms,4)
        return b+_u(obj.hardware_status,1)+_u(obj.mode_status,1)
    if isinstance(obj,ProcessingHistorySegment):
        recs=obj.records; b=_u(len(recs),1)+encode_ascii(obj.based_on_nationality,2)+encode_ascii(obj.based_on_platform_id,10)+_u(obj.based_on_mission_id,4)+_u(obj.based_on_job_id,4)
        for r in recs:b+=_u(r.sequence,1)+encode_ascii(r.nationality,2)+encode_ascii(r.platform_id,10)+_u(r.mission_id,4)+_u(r.job_id,4)+_u(r.processing_performed,2)
        return b
    if isinstance(obj,PlatformLocationSegment):
        b=b'' if obj.location_time_ms is None else _u(obj.location_time_ms,4)
        return b+_s(_sa_lat(obj.latitude_deg,32),4)+_u(_ba(obj.longitude_deg,32),4)+_s(_round(obj.altitude_m*100),4)+_u(_ba(obj.track_deg,16),2)+_u(_round(obj.speed_mps*1000),4)+_s(_round(obj.vertical_velocity_mps*10),1)
    if isinstance(obj,JobDefinitionSegment):
        if not edb:
            # Legacy fixed 68-byte layout.
            b=_u(obj.job_id or 0,4)+_u(obj.sensor_type or 0,1)+encode_ascii(obj.sensor_model or '',6)+_u(obj.target_filtering_flag or 0,1)+_u(obj.priority or 0,1)
            pts=list(obj.bounding_area)[:4]
            while len(pts)<4: pts.append((0.0,0.0))
            for latv,lonv in pts:b+=_s(_sa_lat(latv,32),4)+_u(_ba(lonv,32),4)
            b+=_u(obj.radar_mode or 0,1)+_u(obj.nominal_revisit_interval_ds or 0,2)
            b+=_u(_round((obj.position_uncertainty_along_track_m or 0)*10),2)+_u(_round((obj.position_uncertainty_cross_track_m or 0)*10),2)+_u(_round((obj.position_uncertainty_altitude_m or 0)*10),2)
            b+=_u(obj.track_heading_uncertainty_deg or 0,1)+_u(_round((obj.sensor_speed_uncertainty_mps or 0)*1000),2)+_u(_round((obj.slant_range_stddev_m or 0)*100),2)
            b+=_u(_ba(obj.cross_range_stddev_deg or 0,16),2)+_u(_round((obj.target_velocity_los_stddev_mps or 0)*100),2)+_u(_round((obj.minimum_detectable_velocity_mps or 0)*10),1)
            b+=_u(obj.detection_probability_pct or 0,1)+_u(obj.false_alarm_density_db or 0,1)+_u(obj.terrain_elevation_model or 0,1)+_u(obj.geoid_model or 0,1)
            return b
        # Edition B uses a mandatory 32-bit existence mask. For legacy->B conversion,
        # emit every field represented by the canonical model.
        mask=0
        vals=[]
        def present(bit, value):
            nonlocal mask
            if value is not None: mask|=1<<bit
        present(31,obj.job_id);present(30,obj.sensor_type);present(29,obj.sensor_model);present(28,obj.target_filtering_flag);present(27,obj.priority)
        pts=list(obj.bounding_area)[:4]
        for i,pt in enumerate(pts):
            present(26-i*2,pt[0]);present(25-i*2,pt[1])
        present(18,obj.radar_mode);present(17,obj.nominal_revisit_interval_ds);present(16,obj.position_uncertainty_along_track_m);present(15,obj.position_uncertainty_cross_track_m);present(14,obj.position_uncertainty_altitude_m)
        present(13,obj.track_heading_uncertainty_deg);present(12,obj.sensor_speed_uncertainty_mps);present(11,obj.slant_range_stddev_m);present(10,obj.cross_range_stddev_deg);present(9,obj.target_velocity_los_stddev_mps);present(8,obj.minimum_detectable_velocity_mps)
        present(7,obj.detection_probability_pct);present(6,obj.false_alarm_density_db);present(5,obj.terrain_elevation_model);present(4,obj.geoid_model)
        b=_u(mask,4)
        if mask&(1<<31):b+=_u(obj.job_id or 0,4)
        if mask&(1<<30):b+=_u(obj.sensor_type or 0,1)
        if mask&(1<<29):b+=encode_ascii(obj.sensor_model or '',6)
        if mask&(1<<28):b+=_u(obj.target_filtering_flag or 0,1)
        if mask&(1<<27):b+=_u(obj.priority or 0,1)
        for i,pt in enumerate(pts):
            if mask&(1<<(26-i*2)):b+=_s(_sa_lat(pt[0],32),4)
            if mask&(1<<(25-i*2)):b+=_u(_ba(pt[1],32),4)
        if mask&(1<<18):b+=_u(obj.radar_mode or 0,1)
        if mask&(1<<17):b+=_u(obj.nominal_revisit_interval_ds or 0,2)
        if mask&(1<<16):b+=_u(_round((obj.position_uncertainty_along_track_m or 0)*10),2)
        if mask&(1<<15):b+=_u(_round((obj.position_uncertainty_cross_track_m or 0)*10),2)
        if mask&(1<<14):b+=_u(_round((obj.position_uncertainty_altitude_m or 0)*10),2)
        if mask&(1<<13):b+=_u(obj.track_heading_uncertainty_deg or 0,1)
        if mask&(1<<12):b+=_u(_round((obj.sensor_speed_uncertainty_mps or 0)*1000),2)
        if mask&(1<<11):b+=_u(_round((obj.slant_range_stddev_m or 0)*100),2)
        if mask&(1<<10):b+=_u(_ba(obj.cross_range_stddev_deg or 0,16),2)
        if mask&(1<<9):b+=_u(_round((obj.target_velocity_los_stddev_mps or 0)*100),2)
        if mask&(1<<8):b+=_u(_round((obj.minimum_detectable_velocity_mps or 0)*10),1)
        if mask&(1<<7):b+=_u(obj.detection_probability_pct or 0,1)
        if mask&(1<<6):b+=_u(obj.false_alarm_density_db or 0,1)
        if mask&(1<<5):b+=_u(obj.terrain_elevation_model or 0,1)
        if mask&(1<<4):b+=_u(obj.geoid_model or 0,1)
        return b
    if isinstance(obj,HrrSegment):
        # Preserve all fields carried by the canonical HRR model; Edition B widens H6.
        m=obj.existence_mask; b=_u(m,5); p=lambda bit: bool(m&(1<<bit))
        if p(39):b+=_u(obj.revisit_index or 0,2)
        if p(38):b+=_u(obj.dwell_index or 0,2)
        if p(37):b+=_u(1 if obj.last_dwell_of_revisit else 0,1)
        if p(36):b+=_u(obj.mti_report_index or 0,2)
        if p(35):b+=_u(obj.number_target_scatterers or 0,4 if edb else 2)
        if p(34):b+=_u(obj.number_range_samples or 0,2)
        if p(33):b+=_u(obj.number_doppler_samples or 0,2)
        if p(32):b+=_u(_round((obj.mean_clutter_power_db or 0)*4),1)
        if p(31):b+=_u(_round(-(obj.detection_threshold_db or 0)*4),1)
        if p(30):b+=_u(_round((obj.range_resolution_cm or 0)*128),2)
        if p(29):b+=_u(_round((obj.range_bin_spacing_cm or 0)*128),2)
        # The less common floating binary HRR forms are preserved from raw during
        # conversion if present; constructed canonical HRR is not guessed.
        if any(p(x) for x in range(10,29)):
            if obj.raw: return obj.raw
            raise ValueError('canonical HRR encoding for floating-binary fields requires raw source')
        if edb and p(5):b+=_u(obj.packet_index or 0,2)
        if edb and p(4):b+=_u(obj.total_packets or 0,2)
        return b
    if isinstance(obj,PacketSecuritySegment):return _u(obj.syntax,1)+obj.text.encode('utf-8')
    if isinstance(obj,JobRequestSegment):
        b=encode_ascii(obj.requestor_id,10)+encode_ascii(obj.requestor_task_id,10)+_u(obj.priority,1)
        for lat,lon in obj.bounding_area:b+=_s(_sa_lat(lat,32),4)+_u(_ba(lon,32),4)
        return b+_u(obj.radar_mode,1)+_u(obj.range_resolution_cm,2)+_u(obj.cross_range_resolution_dm,2)+_u(obj.start_year,2)+_u(obj.start_month,1)+_u(obj.start_day,1)+_u(obj.start_hour,1)+_u(obj.start_minute,1)+_u(obj.start_second,1)+_u(obj.allowed_delay_s,2)+_u(obj.duration_s,2)+_u(obj.revisit_interval_ds,2)+_u(obj.sensor_type,1)+encode_ascii(obj.sensor_model,6)+_u(obj.request_type,1)
    if isinstance(obj,JobAcknowledgeSegment):
        b=_u(obj.job_id,4)+encode_ascii(obj.requestor_id,10)+encode_ascii(obj.requestor_task_id,10)+_u(obj.sensor_type,1)+encode_ascii(obj.sensor_model,6)+_u(obj.priority,1)
        for lat,lon in obj.bounding_area:b+=_s(_sa_lat(lat,32),4)+_u(_ba(lon,32),4)
        return b+_u(obj.radar_mode,1)+_u(obj.duration_s,2)+_u(obj.revisit_interval_ds,2)+_u(obj.request_status,1)+_u(obj.start_year,2)+_u(obj.start_month,1)+_u(obj.start_day,1)+_u(obj.start_hour,1)+_u(obj.start_minute,1)+_u(obj.start_second,1)+encode_ascii(obj.requestor_nationality,2)
    # Complex mask-driven semantic objects are losslessly writable immediately after decode.
    # A constructed object without raw bytes requires its dedicated encoder to avoid guessing masks.
    if isinstance(obj,MaritimeModeSegment):
        if getattr(obj,'raw',b''):return bytes(obj.raw)
        raise ValueError(f'{type(obj).__name__} constructed-object canonical encoding requires an explicit existence mask/profile')
    raise TypeError(f'unsupported semantic object {type(obj).__name__}')


def encode_segment(segment:Segment, *, payload:bytes|None=None)->bytes:
    body=segment.payload if payload is None else bytes(payload)
    return encode_segment_header(segment.header.segment_type_value,len(body)+5)+body


def encode_packet(packet:Packet, *, segments:Iterable[bytes]|None=None, version_id:str|None=None, preserve_raw:bool=False)->bytes:
    if preserve_raw and segments is None and version_id is None and packet.raw:return bytes(packet.raw)
    segs=list(segments) if segments is not None else [encode_segment(s) for s in packet.segments]
    size=packet.header.header_size+sum(map(len,segs))
    return encode_packet_header(packet.header,packet_size=size,version_id=version_id)+b''.join(segs)


def encode_packets(packets:Iterable[Packet], *, preserve_raw:bool=False)->bytes:
    return b''.join(encode_packet(p,preserve_raw=preserve_raw) for p in packets)


def legacy_convert_packet(packet:Packet,target_version:str)->bytes:
    """Convert among wire-compatible legacy editions by rewriting P1 and sizes.

    Semantic cross-family conversion to Edition B is deliberately rejected because
    Edition B changes header time context and some field widths.
    """
    if packet.header.framing_family!='legacy' or target_version.startswith('5'):
        raise ValueError('legacy_convert_packet only supports legacy 1x/2x/3x/4x targets')
    return encode_packet(packet,version_id=target_version)
