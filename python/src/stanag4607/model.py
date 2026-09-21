# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
from dataclasses import dataclass
from enum import IntEnum, IntFlag

class SecurityClassification(IntEnum):
    TOP_SECRET=1; SECRET=2; CONFIDENTIAL=3; RESTRICTED=4; UNCLASSIFIED=5
    @classmethod
    def from_wire(cls,value:int):
        try:return cls(value)
        except ValueError:return UnknownEnumValue(value)

class ExerciseIndicator(IntEnum):
    OPERATION_REAL=0; OPERATION_SIMULATED=1; OPERATION_SYNTHESIZED=2
    EXERCISE_REAL=128; EXERCISE_SIMULATED=129; EXERCISE_SYNTHESIZED=130
    OPERATIONAL=128; EXERCISE=129  # compatibility aliases
    @classmethod
    def from_wire(cls,value:int):
        try:return cls(value)
        except ValueError:return UnknownEnumValue(value)

class SegmentType(IntEnum):
    MISSION=1; DWELL=2; HRR=3; RANGE_DOPPLER=4; JOB_DEFINITION=5; FREE_TEXT=6
    LOW_REFLECTIVITY_INDEX=7; GROUP=8; ATTACHED_TARGET=9; TEST_AND_STATUS=10
    SYSTEM_SPECIFIC=11; PROCESSING_HISTORY=12; PLATFORM_LOCATION=13
    JOB_REQUEST=101; JOB_ACKNOWLEDGE=102; PACKET_SECURITY=103
    @classmethod
    def from_wire(cls,value:int):
        try:return cls(value)
        except ValueError:return UnknownEnumValue(value)

class SecurityCode(IntFlag): NONE=0

@dataclass(frozen=True,slots=True)
class UnknownEnumValue:
    value:int
    def __int__(self):return self.value

@dataclass(frozen=True,slots=True)
class DecodeIssue:
    severity:str
    code:str
    message:str
    offset:int|None=None
    field:str|None=None

@dataclass(frozen=True,slots=True)
class PacketHeader:
    version_id:str; packet_size:int; nationality:str
    security_classification:SecurityClassification|UnknownEnumValue
    security_classification_system:str; security_code:SecurityCode
    exercise_indicator:ExerciseIndicator|UnknownEnumValue; platform_id:str
    mission_id:int; job_id:int; raw:bytes
    framing_family:str="legacy"; header_size:int=32; sync_pattern:str|None=None
    reference_year:int|None=None; reference_month:int|None=None; reference_day:int|None=None
    timestamp_ms:int|None=None; issues:tuple[DecodeIssue,...]=()
    @property
    def security_system(self):return self.security_classification_system
    @property
    def security_classification_value(self):return int(self.security_classification)
    @property
    def exercise_indicator_value(self):return int(self.exercise_indicator)
    @property
    def security_code_value(self):return int(self.security_code)
    @property
    def reference_date(self):
        if None in (self.reference_year,self.reference_month,self.reference_day): return None
        return f"{self.reference_year:04d}-{self.reference_month:02d}-{self.reference_day:02d}"

@dataclass(frozen=True,slots=True)
class SegmentHeader:
    segment_type:SegmentType|UnknownEnumValue; segment_size:int; raw:bytes
    @property
    def segment_type_value(self):return int(self.segment_type)

@dataclass(frozen=True,slots=True)
class Segment:
    header:SegmentHeader; payload:bytes; offset:int; raw:bytes
    @property
    def end_offset(self):return self.offset+self.header.segment_size

@dataclass(frozen=True,slots=True)
class Packet:
    header:PacketHeader; segments:tuple[Segment,...]; offset:int; raw:bytes
    decode_status:str="complete"; issues:tuple[DecodeIssue,...]=()
    @property
    def end_offset(self):return self.offset+self.header.packet_size
