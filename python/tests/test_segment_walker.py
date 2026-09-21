# SPDX-License-Identifier: Apache-2.0
import io
from pathlib import Path
import pytest
from stanag4607 import (
    FormatError, PacketReader, SegmentType, TruncatedDataError,
    UnknownEnumValue, parse_segment_header, walk_segments,
)

ROOT = Path(__file__).resolve().parents[2]
SAMPLES = sorted((ROOT / "test-data/4607").glob("*.4607"))


def seg(t: int, payload: bytes) -> bytes:
    size = 5 + len(payload)
    return bytes([t]) + size.to_bytes(4, "big") + payload


def test_segment_header_is_typed_and_preserves_raw():
    raw = bytes([1, 0, 0, 0, 9])
    h = parse_segment_header(raw)
    assert h.segment_type is SegmentType.MISSION
    assert h.segment_type_value == 1
    assert h.segment_size == 9
    assert h.raw == raw


def test_unknown_segment_type_is_preserved():
    h = parse_segment_header(bytes([250, 0, 0, 0, 5]))
    assert isinstance(h.segment_type, UnknownEnumValue)
    assert h.segment_type_value == 250


def test_walk_uses_declared_sizes_and_preserves_raw():
    body = seg(1, b"abcd") + seg(250, b"xyz") + seg(6, b"")
    walked = walk_segments(body, packet_offset=100)
    assert [s.header.segment_size for s in walked] == [9, 8, 5]
    assert [s.offset for s in walked] == [132, 141, 149]
    assert b"".join(s.raw for s in walked) == body
    assert walked[1].payload == b"xyz"
    assert walked[-1].end_offset == 154


def test_invalid_short_segment_size_is_rejected():
    with pytest.raises(FormatError):
        walk_segments(bytes([1, 0, 0, 0, 4]))


def test_segment_crossing_packet_boundary_is_rejected():
    with pytest.raises(TruncatedDataError):
        walk_segments(bytes([1, 0, 0, 0, 10]) + b"abc")


def test_trailing_bytes_are_rejected():
    with pytest.raises(TruncatedDataError):
        walk_segments(seg(1, b"") + b"xx")


@pytest.mark.parametrize("sample", SAMPLES, ids=lambda p: str(p.relative_to(ROOT)))
def test_all_sample_packets_are_exactly_partitioned(sample: Path):
    packets = tuple(PacketReader(io.BytesIO(sample.read_bytes())))
    assert packets
    for packet in packets:
        assert packet.raw[:32] == packet.header.raw
        assert sum(s.header.segment_size for s in packet.segments) == packet.header.packet_size - 32
        assert b"".join(s.raw for s in packet.segments) == packet.raw[32:]
        for segment in packet.segments:
            assert segment.raw[:5] == segment.header.raw
            assert len(segment.raw) == segment.header.segment_size
