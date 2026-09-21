# SPDX-License-Identifier: Apache-2.0
import io
from stanag4607 import PacketReader, parse_packet_header, parse_dwell_segment
from stanag4607.versioning import SYNC_PATTERN, EDITION_B_HEADER_SIZE, segment_type_name


def header(version=b"51", packet_size=48, platform=b"TEST      ", job=1, timestamp=12345):
    return b"".join([
        SYNC_PATTERN, version, packet_size.to_bytes(4,"big"), b"US", bytes([5]), b"US",
        (0).to_bytes(2,"big"), bytes([129]), platform, (1).to_bytes(4,"big"), job.to_bytes(4,"big"),
        (2026).to_bytes(2,"big"), bytes([8,17]), timestamp.to_bytes(4,"big")
    ])


def test_edition_b_header_and_timestamp():
    raw=header()
    assert len(raw)==EDITION_B_HEADER_SIZE
    h=parse_packet_header(raw)
    assert h.version_id=="51"
    assert h.framing_family=="edition-b"
    assert h.reference_date=="2026-08-17"
    assert h.timestamp_ms==12345
    assert h.header_size==48


def test_bcs_nul_is_tolerated_and_reported():
    h=parse_packet_header(header(platform=b"Test Data\x00"))
    assert h.platform_id=="Test Data"
    assert any(i.code=="ILLEGAL_BCS_NUL" for i in h.issues)


def test_bcs_embedded_nul_preserves_field_position():
    h=parse_packet_header(header(platform=b"A\x00B       "))
    assert h.platform_id=="A B"
    assert any(i.code=="ILLEGAL_BCS_NUL" for i in h.issues)


def test_mixed_legacy_and_edition_b_stream():
    from pathlib import Path
    root=Path(__file__).resolve().parents[2]
    legacy=(root/"test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607").read_bytes()
    first_size=int.from_bytes(legacy[2:6],"big")
    first=legacy[:first_size]
    bpacket=header(packet_size=48)
    packets=tuple(PacketReader(io.BytesIO(first+bpacket)))
    assert [p.header.framing_family for p in packets]==["legacy","edition-b"]
    assert [p.header.version_id for p in packets]==["11","51"]


def test_edition_b_segment_registry():
    assert segment_type_name("51",4,"edition-b")=="MARITIME_MODE"
    assert segment_type_name("51",103,"edition-b")=="PACKET_SECURITY"


def test_edition_b_target_widths():
    # Mandatory D2-D5, D7-D9, D24-D27 plus selected D32.1, D32.6, D32.9, D32.18.
    bits=[63,62,61,60,58,57,56,41,40,39,38,33,28,25,16]
    mask=sum(1<<b for b in bits)
    payload=bytearray(mask.to_bytes(8,"big"))
    payload += (1).to_bytes(2,"big") + (2).to_bytes(2,"big") + b"\x01" + (1).to_bytes(2,"big")
    payload += (0).to_bytes(4,"big",signed=True) + (0).to_bytes(4,"big") + (10000).to_bytes(4,"big",signed=True)
    payload += (0).to_bytes(4,"big",signed=True) + (0).to_bytes(4,"big") + (128).to_bytes(2,"big") + (0).to_bytes(2,"big")
    payload += (7).to_bytes(2,"big")
    payload += (-12345).to_bytes(4,"big",signed=True)   # -123.45 m
    payload += (1234).to_bytes(2,"big",signed=True)    # 12.34 dB
    payload += (-250).to_bytes(2,"big",signed=True)    # -2.50 dBsm
    dwell=parse_dwell_segment(bytes(payload),version_id="51",framing_family="edition-b")
    t=dwell.target_reports[0]
    assert t.geodetic_height_m==-123.45
    assert t.snr_db==12.34
    assert t.radar_cross_section_dbsm==-2.5

def test_unknown_sync_family_version_is_framed_without_assuming_edition_b_semantics():
    raw=header(version=b"61")
    h=parse_packet_header(raw)
    assert h.version_id=="61"
    assert h.framing_family=="sync-unknown"


def test_legacy_minor_version_21_is_supported():
    from stanag4607.versioning import identify_version
    info = identify_version("21", framing_family="legacy")
    assert info.supported
    assert info.edition_number == 2
    assert info.version_number == 1
