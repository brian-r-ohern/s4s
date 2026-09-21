# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
from pathlib import Path
from typing import BinaryIO, Iterator

from .errors import FormatError, TruncatedDataError
from .model import DecodeIssue, ExerciseIndicator, Packet, PacketHeader, SecurityClassification, SecurityCode, Segment, SegmentHeader, SegmentType
from .primitives import decode_ascii, decode_uint
from .versioning import EDITION_B_HEADER_SIZE, LEGACY_HEADER_SIZE, SYNC_PATTERN

PACKET_HEADER_SIZE=LEGACY_HEADER_SIZE
SEGMENT_HEADER_SIZE=5


def _bcs(raw:bytes, field:str, offset:int, issues:list[DecodeIssue])->str:
    if b"\x00" in raw:
        issues.append(DecodeIssue("warning","ILLEGAL_BCS_NUL",f"{field} contains NUL; fixed-width BCS fields should be space padded",offset,field))
    normalized=raw.replace(b"\x00",b" ")
    try:
        return decode_ascii(normalized,len(normalized))
    except FormatError:
        issues.append(DecodeIssue("warning","INVALID_BCS",f"{field} contains non-ASCII/BCS bytes",offset,field))
        return normalized.rstrip(b" ").decode("ascii",errors="replace")


def parse_packet_header(raw:bytes)->PacketHeader:
    """Decode either the legacy 32-byte header or Edition-B-family 48-byte header."""
    if raw.startswith(SYNC_PATTERN):
        if len(raw)!=EDITION_B_HEADER_SIZE: raise TruncatedDataError(f"Edition B packet header requires {EDITION_B_HEADER_SIZE} bytes")
        issues:list[DecodeIssue]=[]
        packet_size=decode_uint(raw[10:14],4)
        if packet_size<EDITION_B_HEADER_SIZE: raise FormatError(f"invalid Edition B packet size {packet_size}")
        return PacketHeader(
            version_id=_bcs(raw[8:10],"version_id",8,issues),packet_size=packet_size,
            nationality=_bcs(raw[14:16],"nationality",14,issues),security_classification=SecurityClassification.from_wire(raw[16]),
            security_classification_system=_bcs(raw[17:19],"security_classification_system",17,issues),
            security_code=SecurityCode(decode_uint(raw[19:21],2)),exercise_indicator=ExerciseIndicator.from_wire(raw[21]),
            platform_id=_bcs(raw[22:32],"platform_id",22,issues),mission_id=decode_uint(raw[32:36],4),job_id=decode_uint(raw[36:40],4),
            reference_year=decode_uint(raw[40:42],2),reference_month=raw[42],reference_day=raw[43],timestamp_ms=decode_uint(raw[44:48],4),
            framing_family=("edition-b" if raw[8:9] == b"5" else "sync-unknown"),header_size=EDITION_B_HEADER_SIZE,sync_pattern="NATO4607",raw=bytes(raw),issues=tuple(issues))
    if len(raw)!=LEGACY_HEADER_SIZE: raise TruncatedDataError(f"packet header requires {LEGACY_HEADER_SIZE} bytes")
    issues=[]; packet_size=decode_uint(raw[2:6],4)
    if packet_size<LEGACY_HEADER_SIZE: raise FormatError(f"invalid packet size {packet_size}")
    return PacketHeader(version_id=_bcs(raw[0:2],"version_id",0,issues),packet_size=packet_size,nationality=_bcs(raw[6:8],"nationality",6,issues),
        security_classification=SecurityClassification.from_wire(raw[8]),security_classification_system=_bcs(raw[9:11],"security_classification_system",9,issues),
        security_code=SecurityCode(decode_uint(raw[11:13],2)),exercise_indicator=ExerciseIndicator.from_wire(raw[13]),platform_id=_bcs(raw[14:24],"platform_id",14,issues),
        mission_id=decode_uint(raw[24:28],4),job_id=decode_uint(raw[28:32],4),raw=bytes(raw),issues=tuple(issues))

_parse_packet_header=parse_packet_header


def parse_segment_header(raw:bytes)->SegmentHeader:
    if len(raw)!=5: raise TruncatedDataError("segment header requires 5 bytes")
    size=decode_uint(raw[1:5],4)
    if size<5: raise FormatError(f"invalid segment size {size}")
    return SegmentHeader(SegmentType.from_wire(raw[0]),size,bytes(raw))


def walk_segments(body:bytes,*,packet_offset:int=0,header_size:int=LEGACY_HEADER_SIZE)->tuple[Segment,...]:
    segments=[]; cursor=0; body_base=packet_offset+header_size
    while cursor<len(body):
        absolute=body_base+cursor; remaining=len(body)-cursor
        if remaining<5: raise TruncatedDataError(f"{remaining} trailing byte(s) cannot form a segment header at offset {absolute}")
        header=parse_segment_header(body[cursor:cursor+5]); end=cursor+header.segment_size
        if end>len(body): raise TruncatedDataError(f"segment at offset {absolute} declares {header.segment_size} bytes; only {remaining} remain in packet")
        raw=bytes(body[cursor:end]); segments.append(Segment(header,raw[5:],absolute,raw)); cursor=end
    return tuple(segments)


def _find_next_sync(data:bytes,start:int)->int|None:
    pos=data.find(SYNC_PATTERN,start)
    return pos if pos>=0 else None

class PacketReader:
    """Version-aware packet reader. Framing is selected independently for every packet."""
    def __init__(self,stream:BinaryIO,*,recovery:str="strict"):
        if recovery not in {"strict","sync"}: raise ValueError("recovery must be 'strict' or 'sync'")
        self.stream=stream; self.recovery=recovery
    def __iter__(self)->Iterator[Packet]:
        data=self.stream.read(); offset=0
        while offset<len(data):
            try:
                if data.startswith(SYNC_PATTERN,offset):
                    header_size=EDITION_B_HEADER_SIZE
                else:
                    header_size=LEGACY_HEADER_SIZE
                if len(data)-offset<header_size: raise TruncatedDataError(f"truncated packet header at offset {offset}")
                header=parse_packet_header(data[offset:offset+header_size])
                if header.packet_size>len(data)-offset: raise TruncatedDataError(f"packet at offset {offset} declares {header.packet_size} bytes; only {len(data)-offset} available")
                raw=bytes(data[offset:offset+header.packet_size]); body=raw[header_size:]
                segments=walk_segments(body,packet_offset=offset,header_size=header_size)
                issues=list(header.issues)
                yield Packet(header,segments,offset,raw,"complete" if not issues else "complete_with_issues",tuple(issues))
                offset+=header.packet_size
            except (FormatError,TruncatedDataError) as exc:
                if self.recovery!="sync": raise
                next_sync=_find_next_sync(data,offset+1)
                if next_sync is None: raise
                skipped=next_sync-offset
                issue=DecodeIssue("error","RESYNCHRONIZED",f"skipped {skipped} byte(s) after framing failure: {exc}",offset)
                # Surface recovery as a synthetic unknown packet only when bytes were skipped.
                header=PacketHeader("??",skipped,"",SecurityClassification.from_wire(0),"",SecurityCode.NONE,ExerciseIndicator.from_wire(0),"",0,0,bytes(data[offset:next_sync]),
                    framing_family="unknown",header_size=0,issues=(issue,))
                yield Packet(header,(),offset,bytes(data[offset:next_sync]),"failed_recovered",(issue,))
                offset=next_sync


def read_packets(source:str|Path|BinaryIO,*,recovery:str="strict")->tuple[Packet,...]:
    if hasattr(source,"read"): return tuple(PacketReader(source,recovery=recovery))
    with Path(source).open("rb") as stream:return tuple(PacketReader(stream,recovery=recovery))
