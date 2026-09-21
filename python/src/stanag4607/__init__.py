# SPDX-License-Identifier: Apache-2.0
"""STANAG 4607 framing and primitive encoding toolkit."""
from .errors import FormatError, TruncatedDataError
from .model import (
    ExerciseIndicator, Packet, PacketHeader, SecurityClassification,
    SecurityCode, Segment, SegmentHeader, SegmentType, UnknownEnumValue,
)
from .versioning import VersionInfo, identify_version, segment_type_name
from .reader import (
    PACKET_HEADER_SIZE, SEGMENT_HEADER_SIZE, PacketReader,
    parse_packet_header, parse_segment_header, read_packets, walk_segments,
)

__version__ = "1.0.0"

__all__ = [
    "ExerciseIndicator", "FormatError", "PACKET_HEADER_SIZE", "Packet",
    "PacketHeader", "PacketReader", "SEGMENT_HEADER_SIZE",
    "SecurityClassification", "SecurityCode", "Segment", "SegmentHeader",
    "SegmentType", "TruncatedDataError", "UnknownEnumValue",
    "parse_packet_header", "parse_segment_header", "read_packets", "walk_segments",
    "VersionInfo", "identify_version", "segment_type_name", "__version__",
]

from .dwell import DwellSegment, TargetReport, parse_dwell_segment
__all__ += ["DwellSegment", "TargetReport", "parse_dwell_segment"]
from .segments import (MissionSegment, FreeTextSegment, TestStatusSegment, ProcessingHistorySegment, ProcessingRecord, PlatformLocationSegment, JobRequestSegment, JobAcknowledgeSegment, JobDefinitionSegment, HrrSegment, HrrScatterer, MaritimeModeSegment, MaritimeClutterDetection, PacketSecuritySegment, decode_mission, decode_free_text, decode_test_status, decode_processing_history, decode_platform_location, decode_job_request, decode_job_acknowledge, decode_job_definition, decode_hrr, decode_maritime_mode, decode_packet_security, decode_semantic_segment)
__all__ += ["MissionSegment","FreeTextSegment","TestStatusSegment","ProcessingHistorySegment","ProcessingRecord","PlatformLocationSegment","JobRequestSegment","JobAcknowledgeSegment","JobDefinitionSegment","HrrSegment","HrrScatterer","MaritimeModeSegment","MaritimeClutterDetection","PacketSecuritySegment","decode_mission","decode_free_text","decode_test_status","decode_processing_history","decode_platform_location","decode_job_request","decode_job_acknowledge","decode_job_definition","decode_hrr","decode_maritime_mode","decode_packet_security","decode_semantic_segment"]

# Write-side API
from .writer import encode_packet_header, encode_segment_header, encode_segment, encode_packet, encode_packets, encode_dwell, encode_target_report, encode_semantic, legacy_convert_packet
