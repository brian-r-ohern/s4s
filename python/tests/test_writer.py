# SPDX-License-Identifier: Apache-2.0
from pathlib import Path
from stanag4607.reader import read_packets
from stanag4607.writer import encode_packets, encode_packet, encode_dwell, encode_semantic
from stanag4607.dwell import parse_dwell_segment, DwellSegment, TargetReport
from stanag4607.segments import decode_semantic_segment

ROOT=Path(__file__).resolve().parents[2]

def test_byte_for_byte_regeneration_all_samples():
    for path in sorted((ROOT/'test-data').rglob('*.4607')):
        original=path.read_bytes(); packets=read_packets(path)
        assert encode_packets(packets,preserve_raw=True)==original
        canonical=encode_packets(packets,preserve_raw=False)
        reparsed=read_packets(__import__('io').BytesIO(canonical))
        assert len(reparsed)==len(packets)
        assert sum(len(p.segments) for p in reparsed)==sum(len(p.segments) for p in packets)

def test_dwell_decode_encode_decode_semantic_round_trip():
    path=ROOT/'test-data/4607/Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607'
    packets=read_packets(path)
    seg=next(s for p in packets for s in p.segments if s.header.segment_type_value==2)
    d=parse_dwell_segment(seg.payload,version_id='20')
    wire=encode_dwell(d,version_id='20')
    d2=parse_dwell_segment(wire,version_id='20')
    assert d2.existence_mask==d.existence_mask
    assert d2.target_report_count==d.target_report_count
    assert len(d2.target_reports)==len(d.target_reports)
    assert d2.revisit_index==d.revisit_index

def test_mission_semantic_round_trip():
    path=ROOT/'test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607'
    packets=read_packets(path)
    p=packets[0]; seg=next(s for s in p.segments if s.header.segment_type_value==1)
    m=decode_semantic_segment(1,seg.payload,version_id=p.header.version_id,framing_family=p.header.framing_family)
    wire=encode_semantic(m,version_id=p.header.version_id)
    m2=decode_semantic_segment(1,wire,version_id=p.header.version_id,framing_family=p.header.framing_family)
    assert (m2.mission_plan,m2.flight_plan,m2.platform_type,m2.platform_configuration)==(m.mission_plan,m.flight_plan,m.platform_type,m.platform_configuration)


def test_range_error_names_target_field():
    mask=(1<<60)|(1<<26)
    d=DwellSegment(existence_mask=mask,target_report_count=1,target_reports=(TargetReport(wrap_velocity_mps=700.0),))
    try:
        encode_dwell(d,version_id='50')
    except OverflowError as exc:
        text=str(exc)
        assert 'target[0].wrap_velocity_mps' in text
        assert 'U16' in text
    else:
        raise AssertionError('expected range error')


def test_d14_altitude_uncertainty_uses_tenth_metre_units():
    d=DwellSegment(existence_mask=(1<<51),sensor_position_uncertainty_altitude_m=1050.0)
    wire=encode_dwell(d,version_id='40')
    d2=parse_dwell_segment(wire,version_id='40')
    assert d2.sensor_position_uncertainty_altitude_m == 1050.0
