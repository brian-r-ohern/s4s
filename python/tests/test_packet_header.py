# SPDX-License-Identifier: Apache-2.0
from pathlib import Path
import pytest

from stanag4607 import (
    ExerciseIndicator, FormatError, SecurityClassification, SecurityCode,
    TruncatedDataError, UnknownEnumValue, parse_packet_header,
)

ROOT = Path(__file__).resolve().parents[2]
SAMPLES = sorted((ROOT / "test-data/4607").glob("*.4607"))


@pytest.mark.parametrize("sample", SAMPLES, ids=lambda p: str(p.relative_to(ROOT)))
def test_decodes_all_sample_header_fields_and_retains_raw(sample: Path):
    raw = sample.read_bytes()[:32]
    header = parse_packet_header(raw)
    assert header.raw == raw
    assert header.version_id in {"11", "20", "30", "40"}
    assert header.packet_size == 127
    assert header.nationality == "US"
    assert header.security_classification is SecurityClassification.UNCLASSIFIED
    assert header.security_classification_system == "US"
    assert header.security_system == "US"
    assert header.security_code is SecurityCode.NONE
    assert header.exercise_indicator is ExerciseIndicator.EXERCISE
    assert header.platform_id == "Test Data"
    assert header.mission_id == 1
    assert header.job_id == (0 if header.version_id == "40" else 1)


def test_unknown_enum_values_are_preserved():
    raw = bytearray(SAMPLES[0].read_bytes()[:32])
    raw[8] = 250
    raw[13] = 7
    header = parse_packet_header(bytes(raw))
    assert header.security_classification == UnknownEnumValue(250)
    assert header.exercise_indicator == UnknownEnumValue(7)
    assert header.raw == bytes(raw)


def test_nonzero_security_flags_are_preserved():
    raw = bytearray(SAMPLES[0].read_bytes()[:32])
    raw[11:13] = b"\x12\x34"
    header = parse_packet_header(bytes(raw))
    assert header.security_code_value == 0x1234


def test_header_length_is_strict():
    with pytest.raises(TruncatedDataError):
        parse_packet_header(b"\x00" * 31)


def test_packet_size_is_validated():
    raw = bytearray(SAMPLES[0].read_bytes()[:32])
    raw[2:6] = (31).to_bytes(4, "big")
    with pytest.raises(FormatError):
        parse_packet_header(bytes(raw))
