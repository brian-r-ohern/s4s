# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
from dataclasses import dataclass, field
from typing import Any
from .primitives import decode_uint, decode_int, decode_ascii, get_bit, decode_unsigned_binary_angle, decode_signed_binary_angle

class Cursor:
    def __init__(self,data:bytes): self.data=data; self.pos=0
    def take(self,n:int)->bytes:
        if self.pos+n>len(self.data): raise ValueError(f'truncated segment field at {self.pos}; need {n} bytes')
        b=self.data[self.pos:self.pos+n]; self.pos+=n; return b
    def u(self,n:int)->int:return decode_uint(self.take(n),n)
    def s(self,n:int)->int:return decode_int(self.take(n),n)
    def a(self,n:int)->str:return self.take(n).replace(b'\x00',b' ').rstrip(b' ').decode('ascii',errors='replace')

def _ba16(v:int)->float:return decode_unsigned_binary_angle(v,16)
def _ba32(v:int)->float:return decode_unsigned_binary_angle(v,32)
def _sa32(v:int)->float:return decode_signed_binary_angle(v,32)/2.0
def _b16(v:int)->float:return v/128.0
def _b32(v:int)->float:return v/16777216.0
def _h32(v:int)->float:
    sign=-1.0 if (v & 0x80000000) else 1.0
    return sign*((v & 0x7fffffff)/65536.0)

def _present(mask:int,bit:int)->bool:return get_bit(mask,bit)

@dataclass(slots=True)
class JobDefinitionSegment:
    existence_mask:int|None=None; job_id:int|None=None; sensor_type:int|None=None; sensor_model:str|None=None
    target_filtering_flag:int|None=None; priority:int|None=None; bounding_area:list[tuple[float,float]]=field(default_factory=list)
    radar_mode:int|None=None; nominal_revisit_interval_ds:int|None=None
    position_uncertainty_along_track_m:float|None=None; position_uncertainty_cross_track_m:float|None=None
    position_uncertainty_altitude_m:float|None=None; track_heading_uncertainty_deg:int|None=None
    sensor_speed_uncertainty_mps:float|None=None; slant_range_stddev_m:float|None=None
    cross_range_stddev_deg:float|None=None; target_velocity_los_stddev_mps:float|None=None
    minimum_detectable_velocity_mps:float|None=None; detection_probability_pct:int|None=None
    false_alarm_density_db:int|None=None; terrain_elevation_model:int|None=None; geoid_model:int|None=None
    raw:bytes=b''

@dataclass(slots=True)
class HrrScatterer:
    magnitude_raw:int; magnitude_db:float; phase_raw:int|None=None; phase_deg:float|None=None
    range_index:int|None=None; doppler_index:int|None=None

@dataclass(slots=True)
class HrrSegment:
    existence_mask:int; revisit_index:int|None=None; dwell_index:int|None=None; last_dwell_of_revisit:bool|None=None
    mti_report_index:int|None=None; number_target_scatterers:int|None=None; number_range_samples:int|None=None
    number_doppler_samples:int|None=None; mean_clutter_power_db:float|None=None; detection_threshold_db:float|None=None
    range_resolution_cm:float|None=None; range_bin_spacing_cm:float|None=None; doppler_resolution_hz:float|None=None
    doppler_bin_spacing_hz:float|None=None; center_frequency_ghz:float|None=None; compression_type:int|None=None
    range_weighting_type:int|None=None; doppler_weighting_type:int|None=None; maximum_pixel_power_db:float|None=None
    maximum_rcs_dbsm:float|None=None; range_of_origin_m:int|None=None; doppler_of_origin_hz:float|None=None
    hrr_type:int|None=None; processing_mask:int|None=None; magnitude_bytes:int|None=None; phase_bytes:int|None=None
    range_extent_pixels:int|None=None; range_to_nearest_edge_cm:int|None=None; zero_velocity_bin_index:int|None=None
    target_radial_electrical_length_m:float|None=None; electrical_length_uncertainty_m:float|None=None
    packet_index:int|None=None; total_packets:int|None=None; scatterers:list[HrrScatterer]=field(default_factory=list); raw:bytes=b''

@dataclass(slots=True)
class MaritimeClutterDetection:
    report_index:int; range_batch_size_dm:int; notch_half_width_dmps:int; radial_velocity_dmps:int

@dataclass(slots=True)
class MaritimeModeSegment:
    existence_mask:int; revisit_index:int|None=None; dwell_index:int|None=None; mti_report_index:int|None=None
    dwell_time_ms:int|None=None; target_length_m:int|None=None; target_width_m:int|None=None; ship_type:int|None=None
    ship_type_probability_pct:int|None=None; location_type:int|None=None; shoreline_database:int|None=None
    crv_screening_enabled:bool|None=None; crv_range_batches:int|None=None; average_crv_mps:float|None=None
    sea_state:int|None=None; wind_direction_deg:float|None=None; wind_speed_code:int|None=None
    wave_direction_deg:float|None=None; wave_height_m:float|None=None; wave_velocity_mps:int|None=None
    extension_flag:bool|None=None; clutter_detections:list[MaritimeClutterDetection]=field(default_factory=list); raw:bytes=b''

@dataclass(slots=True)
class PacketSecuritySegment:
    syntax:int; text:str; raw_text:bytes; utf8_valid:bool; raw:bytes


def decode_job_definition(payload:bytes, *, edition_b:bool=False, strict:bool=True)->JobDefinitionSegment:
    c=Cursor(payload); j=JobDefinitionSegment(raw=bytes(payload))
    if edition_b:
        j.existence_mask=c.u(4); m=j.existence_mask
        if strict and (m & 0x7) != 0: raise ValueError('Job Definition spare mask bits must be zero')
        p=lambda bit:_present(m,bit)
        if p(31):j.job_id=c.u(4)
        if p(30):j.sensor_type=c.u(1)
        if p(29):j.sensor_model=c.a(6)
        if p(28):j.target_filtering_flag=c.u(1)
        if p(27):j.priority=c.u(1)
        coords=[]
        for latbit,lonbit in ((26,25),(24,23),(22,21),(20,19)):
            lat=_sa32(c.s(4)) if p(latbit) else None; lon=_ba32(c.u(4)) if p(lonbit) else None
            if lat is not None and lon is not None:coords.append((lat,lon))
        j.bounding_area=coords
        if p(18):j.radar_mode=c.u(1)
        if p(17):j.nominal_revisit_interval_ds=c.u(2)
        if p(16):j.position_uncertainty_along_track_m=c.u(2)/10.0
        if p(15):j.position_uncertainty_cross_track_m=c.u(2)/10.0
        if p(14):j.position_uncertainty_altitude_m=c.u(2)/10.0
        if p(13):j.track_heading_uncertainty_deg=c.u(1)
        if p(12):j.sensor_speed_uncertainty_mps=c.u(2)/1000.0
        if p(11):j.slant_range_stddev_m=c.u(2)/100.0
        if p(10):j.cross_range_stddev_deg=_ba16(c.u(2))
        if p(9):j.target_velocity_los_stddev_mps=c.u(2)/100.0
        if p(8):j.minimum_detectable_velocity_mps=c.u(1)/10.0
        if p(7):j.detection_probability_pct=c.u(1)
        if p(6):j.false_alarm_density_db=c.u(1)
        if p(5):j.terrain_elevation_model=c.u(1)
        if p(4):j.geoid_model=c.u(1)
    else:
        # Legacy Editions 1-A fixed 68-byte Job Definition payload.
        j.job_id=c.u(4); j.sensor_type=c.u(1); j.sensor_model=c.a(6); j.target_filtering_flag=c.u(1); j.priority=c.u(1)
        j.bounding_area=[(_sa32(c.s(4)),_ba32(c.u(4))) for _ in range(4)]
        j.radar_mode=c.u(1); j.nominal_revisit_interval_ds=c.u(2)
        j.position_uncertainty_along_track_m=c.u(2)/10.0; j.position_uncertainty_cross_track_m=c.u(2)/10.0
        j.position_uncertainty_altitude_m=c.u(2)/10.0; j.track_heading_uncertainty_deg=c.u(1)
        j.sensor_speed_uncertainty_mps=c.u(2)/1000.0; j.slant_range_stddev_m=c.u(2)/100.0
        j.cross_range_stddev_deg=_ba16(c.u(2)); j.target_velocity_los_stddev_mps=c.u(2)/100.0
        j.minimum_detectable_velocity_mps=c.u(1)/10.0; j.detection_probability_pct=c.u(1); j.false_alarm_density_db=c.u(1)
        j.terrain_elevation_model=c.u(1); j.geoid_model=c.u(1)
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Job Definition bytes: {len(payload)-c.pos}')
    return j

def decode_hrr(payload:bytes, *, strict:bool=True, edition_b:bool=True)->HrrSegment:
    c=Cursor(payload); m=c.u(5); h=HrrSegment(m,raw=bytes(payload)); p=lambda bit:_present(m,bit)
    if strict and (m & (0x0f if edition_b else 0x3f))!=0: raise ValueError('HRR spare mask bits must be zero')
    if p(39):h.revisit_index=c.u(2)
    if p(38):h.dwell_index=c.u(2)
    if p(37):h.last_dwell_of_revisit=bool(c.u(1))
    if p(36):h.mti_report_index=c.u(2)
    if p(35):h.number_target_scatterers=c.u(4 if edition_b else 2)
    if p(34):h.number_range_samples=c.u(2)
    if p(33):h.number_doppler_samples=c.u(2)
    if p(32):h.mean_clutter_power_db=c.u(1)/4.0
    if p(31):h.detection_threshold_db=-c.u(1)/4.0
    if p(30):h.range_resolution_cm=_b16(c.u(2))
    if p(29):h.range_bin_spacing_cm=_b16(c.u(2))
    if p(28):h.doppler_resolution_hz=_h32(c.u(4))
    if p(27):h.doppler_bin_spacing_hz=_h32(c.u(4))
    if p(26):h.center_frequency_ghz=_b32(c.u(4))
    if p(25):h.compression_type=c.u(1)
    if p(24):h.range_weighting_type=c.u(1)
    if p(23):h.doppler_weighting_type=c.u(1)
    if p(22):h.maximum_pixel_power_db=_b16(c.u(2))
    if p(21):h.maximum_rcs_dbsm=c.s(1)/2.0
    if p(20):h.range_of_origin_m=c.s(2)
    if p(19):h.doppler_of_origin_hz=_h32(c.u(4))
    if p(18):h.hrr_type=c.u(1)
    if p(17):h.processing_mask=c.u(1)
    if p(16):h.magnitude_bytes=c.u(1)
    if p(15):h.phase_bytes=c.u(1)
    if p(14):h.range_extent_pixels=c.u(1)
    if p(13):h.range_to_nearest_edge_cm=c.u(4)
    if p(12):h.zero_velocity_bin_index=c.u(1)
    if p(11):h.target_radial_electrical_length_m=_b32(c.u(4))
    if p(10):h.electrical_length_uncertainty_m=_b32(c.u(4))
    if edition_b and p(5):h.packet_index=c.u(2)
    if edition_b and p(4):h.total_packets=c.u(2)
    mag=h.magnitude_bytes or 1; phase=h.phase_bytes or 0
    sparse=(h.hrr_type==3)
    count=h.number_target_scatterers if h.number_target_scatterers is not None else h.number_range_samples
    if count is None: count=0
    # For complete chips, count may be range*doppler samples.
    if not sparse and h.number_range_samples is not None and h.number_doppler_samples is not None:
        count=h.number_range_samples*h.number_doppler_samples
    for _ in range(count):
        if c.pos>=len(payload): break
        mr=c.u(mag); pr=c.u(phase) if phase and p(8) else None; ri=c.u(2) if p(7) else None; di=c.u(2) if p(6) else None
        h.scatterers.append(HrrScatterer(mr,-mr/4.0,pr,(pr*(360.0/(256 if phase==1 else 65536))) if pr is not None else None,ri,di))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed HRR bytes: {len(payload)-c.pos}')
    return h

def decode_maritime_mode(payload:bytes, *, strict:bool=True)->MaritimeModeSegment:
    c=Cursor(payload); m=c.u(4); x=MaritimeModeSegment(m,raw=bytes(payload)); p=lambda bit:_present(m,bit)
    if strict and (m & 0xff)!=0: raise ValueError('Maritime Mode spare mask bits must be zero')
    if p(31):x.revisit_index=c.u(2)
    if p(30):x.dwell_index=c.u(2)
    if p(29):x.mti_report_index=c.u(2)
    if p(28):x.dwell_time_ms=c.u(4)
    if p(27):x.target_length_m=c.u(2)
    if p(26):x.target_width_m=c.u(1)
    if p(25):x.ship_type=c.u(1)
    if p(24):x.ship_type_probability_pct=c.u(1)
    if p(23):x.location_type=c.u(1)
    if p(22):x.shoreline_database=c.u(1)
    if p(21):x.crv_screening_enabled=bool(c.u(1))
    if p(20):x.crv_range_batches=c.u(2)
    if p(19):x.average_crv_mps=c.s(2)/10.0
    if p(18):x.sea_state=c.u(1)
    if p(17):x.wind_direction_deg=_ba16(c.u(2))
    if p(16):x.wind_speed_code=c.u(1)
    if p(15):x.wave_direction_deg=_ba16(c.u(2))
    if p(14):x.wave_height_m=c.u(1)/2.0
    if p(13):x.wave_velocity_mps=c.u(1)
    if p(12):x.extension_flag=bool(c.u(1))
    clutter_present=all(p(b) for b in (11,10,9,8))
    if clutter_present:
        record_size=8
        while c.pos+record_size<=len(payload):
            x.clutter_detections.append(MaritimeClutterDetection(c.u(2),c.s(2),c.s(2),c.s(2)))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Maritime Mode bytes: {len(payload)-c.pos}')
    return x

def decode_packet_security(payload:bytes, *, strict:bool=True)->PacketSecuritySegment:
    if not payload: raise ValueError('Packet Security payload requires PS1')
    syntax=payload[0]; raw_text=payload[1:]
    try:text=raw_text.decode('utf-8'); valid=True
    except UnicodeDecodeError:
        if strict: raise ValueError('Packet Security PS2 is not valid UTF-8')
        text=raw_text.decode('utf-8',errors='replace'); valid=False
    return PacketSecuritySegment(syntax,text,bytes(raw_text),valid,bytes(payload))


@dataclass(slots=True)
class MissionSegment:
    mission_plan:str; flight_plan:str; platform_type:int; platform_configuration:str
    reference_year:int|None=None; reference_month:int|None=None; reference_day:int|None=None; raw:bytes=b''
@dataclass(slots=True)
class FreeTextSegment:
    originator_id:str; recipient_id:str; text:str; raw:bytes=b''
@dataclass(slots=True)
class TestStatusSegment:
    job_id:int; revisit_index:int; dwell_index:int; dwell_time_ms:int|None; hardware_status:int; mode_status:int; raw:bytes=b''
@dataclass(slots=True)
class ProcessingRecord:
    sequence:int; nationality:str; platform_id:str; mission_id:int; job_id:int; processing_performed:int
@dataclass(slots=True)
class ProcessingHistorySegment:
    count:int; based_on_nationality:str; based_on_platform_id:str; based_on_mission_id:int; based_on_job_id:int
    records:list[ProcessingRecord]=field(default_factory=list); raw:bytes=b''
@dataclass(slots=True)
class PlatformLocationSegment:
    location_time_ms:int|None; latitude_deg:float; longitude_deg:float; altitude_m:float; track_deg:float; speed_mps:float; vertical_velocity_mps:float; raw:bytes=b''
@dataclass(slots=True)
class JobRequestSegment:
    requestor_id:str; requestor_task_id:str; priority:int; bounding_area:list[tuple[float,float]]; radar_mode:int
    range_resolution_cm:int; cross_range_resolution_dm:int; start_year:int; start_month:int; start_day:int; start_hour:int; start_minute:int; start_second:int
    allowed_delay_s:int; duration_s:int; revisit_interval_ds:int; sensor_type:int; sensor_model:str; request_type:int; raw:bytes=b''
@dataclass(slots=True)
class JobAcknowledgeSegment:
    job_id:int; requestor_id:str; requestor_task_id:str; sensor_type:int; sensor_model:str; priority:int; bounding_area:list[tuple[float,float]]
    radar_mode:int; duration_s:int; revisit_interval_ds:int; request_status:int; start_year:int; start_month:int; start_day:int; start_hour:int; start_minute:int; start_second:int
    requestor_nationality:str; raw:bytes=b''

def decode_mission(payload:bytes, *, edition_b:bool=False, strict:bool=True)->MissionSegment:
    c=Cursor(payload); m=MissionSegment(c.a(12),c.a(12),c.u(1),c.a(10),raw=bytes(payload))
    if not edition_b:
        m.reference_year=c.u(2); m.reference_month=c.u(1); m.reference_day=c.u(1)
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Mission bytes: {len(payload)-c.pos}')
    return m

def decode_free_text(payload:bytes, *, strict:bool=True)->FreeTextSegment:
    if len(payload)<20: raise ValueError('Free Text payload requires F1 and F2')
    c=Cursor(payload); origin=c.a(10); recipient=c.a(10); raw_text=c.take(len(payload)-20)
    try:text=raw_text.replace(b'\x00',b' ').rstrip(b' ').decode('ascii')
    except UnicodeDecodeError:
        if strict: raise ValueError('Free Text contains non-BCS bytes')
        text=raw_text.replace(b'\x00',b' ').rstrip(b' ').decode('ascii',errors='replace')
    return FreeTextSegment(origin,recipient,text,bytes(payload))

def decode_test_status(payload:bytes, *, edition_b:bool=False, strict:bool=True)->TestStatusSegment:
    c=Cursor(payload); job=c.u(4); rev=c.u(2); dwell=c.u(2)
    # Legacy T4 is mandatory. Edition B draft makes T4 optional; segment size disambiguates.
    time=None
    if not edition_b or len(payload)>=14: time=c.u(4)
    hw=c.u(1); mode=c.u(1)
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Test/Status bytes: {len(payload)-c.pos}')
    return TestStatusSegment(job,rev,dwell,time,hw,mode,bytes(payload))

def decode_processing_history(payload:bytes, *, strict:bool=True)->ProcessingHistorySegment:
    c=Cursor(payload); count=c.u(1); x=ProcessingHistorySegment(count,c.a(2),c.a(10),c.u(4),c.u(4),raw=bytes(payload))
    for _ in range(count): x.records.append(ProcessingRecord(c.u(1),c.a(2),c.a(10),c.u(4),c.u(4),c.u(2)))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Processing History bytes: {len(payload)-c.pos}')
    return x

def decode_platform_location(payload:bytes, *, edition_b:bool=False, strict:bool=True)->PlatformLocationSegment:
    c=Cursor(payload); time=None
    # Legacy is 23 bytes. Edition B may omit L1, yielding 19 bytes.
    if not edition_b or len(payload)>=23: time=c.u(4)
    x=PlatformLocationSegment(time,_sa32(c.s(4)),_ba32(c.u(4)),c.s(4)/100.0,_ba16(c.u(2)),c.u(4)/1000.0,c.s(1)/10.0,bytes(payload))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Platform Location bytes: {len(payload)-c.pos}')
    return x

def _four_points(c:Cursor)->list[tuple[float,float]]: return [(_sa32(c.s(4)),_ba32(c.u(4))) for _ in range(4)]
def decode_job_request(payload:bytes, *, strict:bool=True)->JobRequestSegment:
    c=Cursor(payload); rid=c.a(10); task=c.a(10); pri=c.u(1); pts=_four_points(c); radar=c.u(1); rr=c.u(2); cr=c.u(2)
    vals=[c.u(2),c.u(1),c.u(1),c.u(1),c.u(1),c.u(1),c.u(2),c.u(2),c.u(2),c.u(1)]; model=c.a(6); req=c.u(1)
    x=JobRequestSegment(rid,task,pri,pts,radar,rr,cr,*vals,model,req,raw=bytes(payload))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Job Request bytes: {len(payload)-c.pos}')
    return x

def decode_job_acknowledge(payload:bytes, *, strict:bool=True)->JobAcknowledgeSegment:
    c=Cursor(payload); job=c.u(4); rid=c.a(10); task=c.a(10); st=c.u(1); model=c.a(6); pri=c.u(1); pts=_four_points(c); radar=c.u(1); dur=c.u(2); rev=c.u(2); status=c.u(1)
    y=c.u(2); mo=c.u(1); d=c.u(1); h=c.u(1); mi=c.u(1); sec=c.u(1); nat=c.a(2)
    x=JobAcknowledgeSegment(job,rid,task,st,model,pri,pts,radar,dur,rev,status,y,mo,d,h,mi,sec,nat,bytes(payload))
    if strict and c.pos!=len(payload): raise ValueError(f'unconsumed Job Acknowledge bytes: {len(payload)-c.pos}')
    return x

def decode_semantic_segment(segment_type:int,payload:bytes,*,version_id:str='',framing_family:str='legacy',strict:bool=True)->Any|None:
    edb=framing_family=='edition-b' or version_id.startswith('5')
    if segment_type==1:return decode_mission(payload,edition_b=edb,strict=strict)
    if segment_type==3:return decode_hrr(payload,strict=strict,edition_b=edb)
    if segment_type==4 and edb:return decode_maritime_mode(payload,strict=strict)
    if segment_type==5:return decode_job_definition(payload,edition_b=edb,strict=strict)
    if segment_type==6:return decode_free_text(payload,strict=strict)
    if (segment_type==7 and edb) or (segment_type==10 and not edb):return decode_test_status(payload,edition_b=edb,strict=strict)
    if (segment_type==8 and edb) or (segment_type==12 and not edb):return decode_processing_history(payload,strict=strict)
    if (segment_type==9 and edb) or (segment_type==13 and not edb):return decode_platform_location(payload,edition_b=edb,strict=strict)
    if segment_type==101:return decode_job_request(payload,strict=strict)
    if segment_type==102:return decode_job_acknowledge(payload,strict=strict)
    if segment_type==103 and edb:return decode_packet_security(payload,strict=strict)
    return None
