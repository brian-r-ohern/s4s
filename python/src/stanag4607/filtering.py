# SPDX-License-Identifier: Apache-2.0
"""Filtering and controlled editing for STANAG 4607 packet streams.

The filter is intentionally conservative: packet/segment bounds are preserved,
unknown segments are copied verbatim, and cross-family (legacy <-> Edition B)
conversion is rejected unless a dedicated semantic conversion policy exists.
"""
from __future__ import annotations

from dataclasses import dataclass, field, replace
from datetime import datetime, timedelta, timezone
from math import asin, cos, radians, sin, sqrt
from typing import Iterable

from .dwell import DwellSegment, TargetReport, parse_dwell_segment
from .model import Packet, PacketHeader, SecurityClassification, SecurityCode, SegmentType
from .segments import (decode_mission, decode_job_definition, decode_packet_security, decode_hrr, decode_free_text,
    decode_test_status, decode_processing_history, decode_platform_location,
    MissionSegment, PacketSecuritySegment)
from .writer import encode_dwell, encode_packet, encode_segment_header, encode_semantic

EARTH_RADIUS_M = 6371008.8


@dataclass(slots=True)
class FilterOptions:
    platform_id: str | None = None
    mission_id: int | None = None
    job_id: int | None = None
    start_time: datetime | None = None
    end_time: datetime | None = None
    point: tuple[float, float] | None = None
    radius_m: float | None = None
    upper_left: tuple[float, float] | None = None
    lower_right: tuple[float, float] | None = None
    snr_min: float | None = None
    snr_max: float | None = None
    rdot_min: float | None = None
    rdot_max: float | None = None
    no_empty_dwells: bool = False

    set_platform_id: str | None = None
    set_mission_id: int | None = None
    set_mission_plan: str | None = None
    set_nationality: str | None = None
    set_classification: int | None = None
    set_text_classification: str | None = None
    set_security_syntax: int | None = None
    set_packet_security_text: str | None = None
    set_job_id: int | None = None
    set_version: str | None = None


@dataclass(slots=True)
class FilterStats:
    input_packets: int = 0
    output_packets: int = 0
    input_dwells: int = 0
    output_dwells: int = 0
    input_targets: int = 0
    output_targets: int = 0
    packet_header_filtered: int = 0
    time_filtered_dwells: int = 0
    spatial_filtered_targets: int = 0
    snr_filtered_targets: int = 0
    rdot_filtered_targets: int = 0
    empty_dwells_removed: int = 0
    dropped_range_packets: int = 0
    timestamp_from_dwell: int = 0
    timestamp_from_test_status: int = 0
    timestamp_from_platform_location: int = 0
    timestamp_inherited_context: int = 0
    timestamp_unresolved_default: int = 0
    timestamp_conflicting_segments: int = 0
    warnings: list[str] = field(default_factory=list)


def parse_iso8601(value: str) -> datetime:
    text=value.strip()
    if text.endswith('Z'): text=text[:-1]+'+00:00'
    dt=datetime.fromisoformat(text)
    if dt.tzinfo is None: dt=dt.replace(tzinfo=timezone.utc)
    return dt.astimezone(timezone.utc)


def parse_latlon(value: str) -> tuple[float,float]:
    parts=[x.strip() for x in value.split(',')]
    if len(parts)!=2: raise ValueError('coordinate must be LAT,LON')
    lat,lon=map(float,parts)
    if not -90<=lat<=90 or not -180<=lon<=180: raise ValueError('coordinate outside valid latitude/longitude range')
    return lat,lon


def _haversine_m(a:tuple[float,float], b:tuple[float,float])->float:
    lat1,lon1=map(radians,a); lat2,lon2=map(radians,b)
    dlat=lat2-lat1; dlon=lon2-lon1
    h=sin(dlat/2)**2+cos(lat1)*cos(lat2)*sin(dlon/2)**2
    return 2*EARTH_RADIUS_M*asin(min(1.0,sqrt(h)))


def _inside_box(pt:tuple[float,float], ul:tuple[float,float], lr:tuple[float,float])->bool:
    lat,lon=pt; north=max(ul[0],lr[0]); south=min(ul[0],lr[0])
    if not south<=lat<=north:return False
    # Handle rectangles that cross the anti-meridian.
    west=ul[1]; east=lr[1]
    if west<=east:return west<=lon<=east
    return lon>=west or lon<=east


def _target_position(t:TargetReport,d:DwellSegment)->tuple[float,float]|None:
    if t.latitude_deg is not None and t.longitude_deg is not None:
        return t.latitude_deg,t.longitude_deg
    if None not in (t.delta_latitude,t.delta_longitude,d.latitude_scale_deg,d.longitude_scale_deg,
                    d.dwell_area_center_latitude_deg,d.dwell_area_center_longitude_deg):
        return (
            d.dwell_area_center_latitude_deg + t.delta_latitude*d.latitude_scale_deg,
            d.dwell_area_center_longitude_deg + t.delta_longitude*d.longitude_scale_deg,
        )
    return None


def _target_passes(t:TargetReport,d:DwellSegment,o:FilterOptions,s:FilterStats)->bool:
    if o.snr_min is not None and (t.snr_db is None or t.snr_db<o.snr_min): s.snr_filtered_targets+=1; return False
    if o.snr_max is not None and (t.snr_db is None or t.snr_db>o.snr_max): s.snr_filtered_targets+=1; return False
    if o.rdot_min is not None and (t.line_of_sight_velocity_mps is None or t.line_of_sight_velocity_mps<o.rdot_min): s.rdot_filtered_targets+=1; return False
    if o.rdot_max is not None and (t.line_of_sight_velocity_mps is None or t.line_of_sight_velocity_mps>o.rdot_max): s.rdot_filtered_targets+=1; return False
    if o.point is not None or o.upper_left is not None:
        pos=_target_position(t,d)
        if pos is None: s.spatial_filtered_targets+=1; return False
        if o.point is not None and _haversine_m(o.point,pos)>(o.radius_m or 0): s.spatial_filtered_targets+=1; return False
        if o.upper_left is not None and not _inside_box(pos,o.upper_left,o.lower_right): s.spatial_filtered_targets+=1; return False
    return True


def _dwell_time(packet:Packet,d:DwellSegment,base:datetime|None)->datetime|None:
    h=packet.header
    if h.framing_family=='edition-b' and None not in (h.reference_year,h.reference_month,h.reference_day):
        base=datetime(h.reference_year,h.reference_month,h.reference_day,tzinfo=timezone.utc)
        ms=d.dwell_time_ms if d.dwell_time_ms is not None else h.timestamp_ms
        return base+timedelta(milliseconds=ms or 0)
    if base is not None and d.dwell_time_ms is not None:return base+timedelta(milliseconds=d.dwell_time_ms)
    return None


def _packet_header_matches(h:PacketHeader,o:FilterOptions)->bool:
    return ((o.platform_id is None or h.platform_id==o.platform_id) and
            (o.mission_id is None or h.mission_id==o.mission_id) and
            (o.job_id is None or h.job_id==o.job_id))


def _classification_value(value:int)->SecurityClassification|object:
    return SecurityClassification.from_wire(value)


def _edit_job_definition_payload(payload:bytes, version:str, job_id:int)->bytes:
    # J1 is the first four payload bytes in legacy editions. Edition B places
    # J1 immediately after its 4-byte existence mask when mask bit 31 is set.
    if version.startswith('5'):
        if len(payload)<8:return payload
        mask=int.from_bytes(payload[:4],'big')
        if not (mask & (1<<31)):return payload
        return payload[:4]+job_id.to_bytes(4,'big')+payload[8:]
    if len(payload)<4:return payload
    return job_id.to_bytes(4,'big')+payload[4:]


def _resolved_reference_dates(packets:tuple[Packet,...])->tuple[datetime|None,...]:
    known:dict[tuple[str,int],set[datetime]]={}
    mission_dates:list[datetime|None]=[]
    for p in packets:
        value=None
        if p.header.framing_family=='legacy':
            for seg in p.segments:
                if seg.header.segment_type_value!=1:continue
                try:
                    m=decode_mission(seg.payload,edition_b=False,strict=False)
                    if None not in (m.reference_year,m.reference_month,m.reference_day):
                        value=datetime(m.reference_year,m.reference_month,m.reference_day,tzinfo=timezone.utc)
                        break
                except Exception:pass
        mission_dates.append(value)
        if value is not None:known.setdefault((p.header.platform_id,p.header.mission_id),set()).add(value)
    active:dict[tuple[str,int],datetime]={};resolved:list[datetime|None]=[]
    for p,value in zip(packets,mission_dates):
        if p.header.framing_family=='edition-b':
            if None not in (p.header.reference_year,p.header.reference_month,p.header.reference_day):
                resolved.append(datetime(p.header.reference_year,p.header.reference_month,p.header.reference_day,tzinfo=timezone.utc))
            else:resolved.append(None)
            continue
        key=(p.header.platform_id,p.header.mission_id)
        if value is not None:active[key]=value;resolved.append(value)
        else:resolved.append(active.get(key))
    for i,(p,value) in enumerate(zip(packets,resolved)):
        if value is not None or p.header.framing_family!='legacy':continue
        candidates=known.get((p.header.platform_id,p.header.mission_id),set())
        if len(candidates)==1:resolved[i]=next(iter(candidates))
    return tuple(resolved)


def _legacy_direct_time(packet:Packet)->tuple[int|None,str|None,bool]:
    found:list[tuple[int,str]]=[]
    for seg in packet.segments:
        try:
            st=seg.header.segment_type_value
            if st==2:
                value=parse_dwell_segment(seg.payload,version_id=packet.header.version_id,framing_family='legacy',strict=False).dwell_time_ms
                if value is not None:found.append((value,'dwell'))
            elif st==10:
                value=decode_test_status(seg.payload,edition_b=False,strict=False).dwell_time_ms
                if value is not None:found.append((value,'test-status'))
            elif st==13:
                value=decode_platform_location(seg.payload,edition_b=False,strict=False).location_time_ms
                if value is not None:found.append((value,'platform-location'))
        except Exception:pass
    if not found:return None,None,False
    value,source=min(found,key=lambda item:item[0])
    return value,source,len({item[0] for item in found})>1


def _derived_edition_b_times(packets:tuple[Packet,...],dates:tuple[datetime|None,...],stats:FilterStats)->tuple[int,...]:
    values=[0]*len(packets);sources:list[str|None]=[None]*len(packets);anchors:dict[tuple, list[tuple[int,int]]]={}
    for i,(p,date) in enumerate(zip(packets,dates)):
        if p.header.framing_family=='edition-b':
            if p.header.timestamp_ms is not None:values[i]=p.header.timestamp_ms;sources[i]='explicit-header'
            continue
        value,source,conflict=_legacy_direct_time(p)
        if conflict:stats.timestamp_conflicting_segments+=1
        if value is None or date is None:continue
        values[i]=value;sources[i]=source
        if source=='dwell':stats.timestamp_from_dwell+=1
        elif source=='test-status':stats.timestamp_from_test_status+=1
        elif source=='platform-location':stats.timestamp_from_platform_location+=1
        key=(p.header.framing_family,p.header.platform_id,p.header.mission_id,p.header.job_id,date)
        anchors.setdefault(key,[]).append((i,value))
    for i,(p,date) in enumerate(zip(packets,dates)):
        if sources[i] is not None or p.header.framing_family!='legacy':continue
        if date is None:stats.timestamp_unresolved_default+=1;continue
        candidates=anchors.get((p.header.framing_family,p.header.platform_id,p.header.mission_id,p.header.job_id,date),[])
        if not candidates:stats.timestamp_unresolved_default+=1;continue
        _,values[i]=min(candidates,key=lambda item:(abs(item[0]-i),item[0]))
        sources[i]='inherited-context';stats.timestamp_inherited_context+=1
    return tuple(values)


def filter_packets(packets:Iterable[Packet], options:FilterOptions)->tuple[bytes,FilterStats]:
    packets=tuple(packets); s=FilterStats(input_packets=len(packets)); out=[]
    target_filter_active=any(x is not None for x in (options.point,options.upper_left,options.snr_min,options.snr_max,options.rdot_min,options.rdot_max))
    time_filter_active=options.start_time is not None or options.end_time is not None

    if (options.point is None)!=(options.radius_m is None): raise ValueError('--point and --radius-m must be used together')
    if (options.upper_left is None)!=(options.lower_right is None): raise ValueError('--upper-left and --lower-right must be used together')
    if options.point is not None and options.upper_left is not None: raise ValueError('point/radius and rectangle spatial filters are mutually exclusive')
    if options.start_time and options.end_time and options.start_time>options.end_time: raise ValueError('--start-time is after --end-time')
    if options.set_text_classification is not None and options.set_packet_security_text is not None:
        raise ValueError('use only one of --set-text-classification or --set-packet-security-text')
    security_text=options.set_packet_security_text if options.set_packet_security_text is not None else options.set_text_classification

    resolved_dates=_resolved_reference_dates(packets)
    derived_times=_derived_edition_b_times(packets,resolved_dates,s)

    for packet_index,p in enumerate(packets):
        h=p.header
        if not _packet_header_matches(h,options): s.packet_header_filtered+=1; continue

        output_dwells_before=s.output_dwells
        output_targets_before=s.output_targets
        packet_range_error=None
        target_version=options.set_version or h.version_id
        source_b=h.framing_family=='edition-b'; target_b=target_version.startswith('5')
        if source_b and not target_b:
            raise ValueError(f'Edition B down-conversion {h.version_id} -> {target_version} is not performed by this filter; use stanag4607-downconvert for conservative V40 conversion')
        up_to_b=(not source_b) and target_b
        if security_text is not None and not target_b:
            raise ValueError('Packet Security text is an Edition B feature; use --set-version 5x only with Edition B input')

        # Legacy -> Edition B uses a packet-specific Mission epoch and the
        # conservative direct/context timestamp policy calculated above.
        ref=resolved_dates[packet_index]
        packet_time_ms=derived_times[packet_index]
        if up_to_b:
            if ref is None:
                raise ValueError(f'cannot up-convert packet at offset {p.offset}: no legacy Mission reference date known for platform={h.platform_id!r} mission={h.mission_id}')
        nh=replace(h,
            platform_id=options.set_platform_id if options.set_platform_id is not None else h.platform_id,
            mission_id=options.set_mission_id if options.set_mission_id is not None else h.mission_id,
            nationality=options.set_nationality if options.set_nationality is not None else h.nationality,
            security_classification=_classification_value(options.set_classification) if options.set_classification is not None else h.security_classification,
            job_id=options.set_job_id if options.set_job_id is not None else h.job_id,
            framing_family='edition-b' if target_b else h.framing_family,
            header_size=48 if target_b else h.header_size,
            sync_pattern='NATO4607' if target_b else h.sync_pattern,
            reference_year=ref.year if up_to_b else h.reference_year,
            reference_month=ref.month if up_to_b else h.reference_month,
            reference_day=ref.day if up_to_b else h.reference_day,
            timestamp_ms=packet_time_ms if up_to_b else h.timestamp_ms,
            raw=b'')
        if security_text is not None:
            nh=replace(nh,security_code=SecurityCode(int(nh.security_code)|0x8000))

        new_segments=[]; had_dwell=False; kept_dwell=False; had_packet_security=False
        for seg in p.segments:
            st=seg.header.segment_type_value
            # Edition B renumbers Test/Status, Processing History, and Platform Location.
            mapped_st={10:7,12:8,13:9}.get(st,st) if up_to_b else st
            if st==2:
                had_dwell=True
                try:d=parse_dwell_segment(seg.payload,version_id=h.version_id,framing_family=h.framing_family,strict=False)
                except Exception:
                    # Unknown/non-profile dwell: preserve unless filtering requires semantic target/time access.
                    if target_filter_active or time_filter_active or options.no_empty_dwells: continue
                    new_segments.append(seg.raw); continue
                s.input_dwells+=1; s.input_targets+=len(d.target_reports)
                dt=_dwell_time(p,d,resolved_dates[packet_index])
                if options.start_time is not None and (dt is None or dt<options.start_time): s.time_filtered_dwells+=1; continue
                if options.end_time is not None and (dt is None or dt>options.end_time): s.time_filtered_dwells+=1; continue
                reports=tuple(t for t in d.target_reports if _target_passes(t,d,options,s)) if target_filter_active else d.target_reports
                if options.no_empty_dwells and not reports: s.empty_dwells_removed+=1; continue
                nd=replace(d,target_report_count=len(reports),target_reports=reports,raw=b'')
                try:
                    body=encode_dwell(nd,version_id=target_version,preserve_raw=False)
                except OverflowError as exc:
                    packet_range_error=f'packet offset={p.offset} platform={h.platform_id!r} mission={h.mission_id} job={h.job_id}: {exc}'
                    break
                new_segments.append(encode_segment_header(2,len(body)+5)+body)
                s.output_dwells+=1; s.output_targets+=len(reports); kept_dwell=True
            elif st==1:
                m=decode_mission(seg.payload,edition_b=source_b,strict=False)
                if options.set_mission_plan is not None:m=replace(m,mission_plan=options.set_mission_plan)
                m=replace(m,raw=b'')
                try:
                    body=encode_semantic(m,version_id=target_version)
                except OverflowError as exc:
                    packet_range_error=f'packet offset={p.offset} platform={h.platform_id!r} mission={h.mission_id} job={h.job_id}: mission: {exc}'
                    break
                new_segments.append(encode_segment_header(1,len(body)+5)+body)
            elif st==6:
                f=replace(decode_free_text(seg.payload,strict=False),raw=b'')
                body=encode_semantic(f,version_id=target_version)
                new_segments.append(encode_segment_header(6,len(body)+5)+body)
            elif st==5 and up_to_b:
                j=decode_job_definition(seg.payload,edition_b=False,strict=False)
                if options.set_job_id is not None:j=replace(j,job_id=options.set_job_id)
                j=replace(j,raw=b'')
                try:
                    body=encode_semantic(j,version_id=target_version)
                except OverflowError as exc:
                    packet_range_error=f'packet offset={p.offset} platform={h.platform_id!r} mission={h.mission_id} job={h.job_id}: job_definition: {exc}'
                    break
                new_segments.append(encode_segment_header(5,len(body)+5)+body)
            elif st==5 and options.set_job_id is not None:
                body=_edit_job_definition_payload(seg.payload,target_version,options.set_job_id)
                new_segments.append(encode_segment_header(st,len(body)+5)+body)
            elif up_to_b and st in (10,12,13):
                # Payload layouts are compatible for these legacy records; preserve payload
                # while changing the Edition B segment identifier.
                new_segments.append(encode_segment_header(mapped_st,len(seg.payload)+5)+seg.payload)
            elif st==103 and target_b:
                had_packet_security=True
                if security_text is not None:
                    syntax=options.set_security_syntax if options.set_security_syntax is not None else -1
                    if syntax == -1: syntax = 2 if nh.security_classification_system.strip() == 'US' else 3
                    raw_security=security_text.encode('utf-8')
                    if not 1 <= len(raw_security) <= 2048: raise ValueError('Packet Security text must encode to 1..2048 UTF-8 bytes')
                    ps=PacketSecuritySegment(syntax,security_text,raw_security,True,b'')
                    body=encode_semantic(ps,version_id=target_version)
                    new_segments.append(encode_segment_header(103,len(body)+5)+body)
                else:
                    if up_to_b:new_segments.append(encode_segment_header(mapped_st,len(seg.payload)+5)+seg.payload)
                    else:new_segments.append(seg.raw)
            else:
                if up_to_b:new_segments.append(encode_segment_header(mapped_st,len(seg.payload)+5)+seg.payload)
                else:new_segments.append(seg.raw)

        if packet_range_error is not None:
            s.output_dwells=output_dwells_before
            s.output_targets=output_targets_before
            s.dropped_range_packets+=1
            s.warnings.append(packet_range_error)
            continue

        # When content filters are active, packets containing only rejected Dwells are removed;
        # metadata-only packets (Mission/Job) remain so filtered output retains context.
        if had_dwell and not kept_dwell and (target_filter_active or time_filter_active or options.no_empty_dwells):
            continue
        if security_text is not None and target_b and not had_packet_security:
            syntax=options.set_security_syntax if options.set_security_syntax is not None else -1
            if syntax == -1: syntax = 2 if nh.security_classification_system.strip() == 'US' else 3
            raw_security=security_text.encode('utf-8')
            if not 1 <= len(raw_security) <= 2048: raise ValueError('Packet Security text must encode to 1..2048 UTF-8 bytes')
            ps=PacketSecuritySegment(syntax,security_text,raw_security,True,b'')
            body=encode_semantic(ps,version_id=target_version)
            new_segments.append(encode_segment_header(103,len(body)+5)+body)

        np=replace(p,header=nh,raw=b'')
        try:
            encoded_packet=encode_packet(np,segments=new_segments,version_id=target_version)
        except OverflowError as exc:
            s.output_dwells=output_dwells_before
            s.output_targets=output_targets_before
            s.dropped_range_packets+=1
            s.warnings.append(f'packet offset={p.offset} platform={h.platform_id!r} mission={h.mission_id} job={h.job_id}: packet_header: {exc}')
            continue
        out.append(encoded_packet)
        s.output_packets+=1
    return b''.join(out),s
