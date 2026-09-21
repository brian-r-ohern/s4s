# SPDX-License-Identifier: Apache-2.0
from pathlib import Path
import pytest
from stanag4607 import SegmentType, parse_dwell_segment, read_packets

ROOT=Path(__file__).resolve().parents[2]
SAMPLE=ROOT/'test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607'

def dwells():
    return [parse_dwell_segment(s.payload) for p in read_packets(SAMPLE) for s in p.segments if s.header.segment_type == SegmentType.DWELL]

def test_precision_profile_first_dwell():
    d=dwells()[0]
    assert d.existence_mask == 0xff3fffff9ffe0000
    assert d.revisit_index == 0 and d.dwell_index == 0
    assert d.target_report_count == 0
    assert d.dwell_time_ms == 28802150
    assert d.sensor_latitude_deg == pytest.approx(40.211052, abs=1e-6)
    assert d.sensor_longitude_deg == pytest.approx(245.865070, abs=1e-6)
    assert d.sensor_altitude_m == pytest.approx(4266.88)
    assert d.platform_heading_deg == pytest.approx(315.587769, abs=1e-4)
    assert d.dwell_area_range_half_extent_km == pytest.approx(6.53125)

def test_precision_profile_target_reports():
    d=next(x for x in dwells() if x.target_report_count)
    assert d.target_report_count == len(d.target_reports) == 3
    t=d.target_reports[0]
    assert t.mti_report_index == 0
    assert t.latitude_deg == pytest.approx(40.704068, abs=1e-6)
    assert t.longitude_deg == pytest.approx(246.120066, abs=1e-6)
    assert t.geodetic_height_m == -1
    assert t.line_of_sight_velocity_mps == pytest.approx(14.12)
    assert t.snr_db == 12
    assert t.slant_range_uncertainty_m == pytest.approx(10.0)
    assert t.cross_range_uncertainty_m == pytest.approx(58.8)
    assert t.truth_tag_application == 1
    assert t.truth_tag_entity == 3

def test_all_precision_profile_dwells_consume_exactly():
    parsed=dwells()
    assert len(parsed) > 10
    assert sum(len(d.target_reports) for d in parsed) > 0

@pytest.mark.parametrize(
    "name,expected_mask,expected_rcs",
    [
        ("Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607", 0xff3fffff9ffe0000, False),
        ("Ed_1_pr_scenario_10tgts_situationAwarenessMask.4607", 0xffc71fc260060000, False),
        ("Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607", 0xff3fffff9ffe0000, False),
        ("Ed_2_pr_scenario_10tgts_situationAwarenessMask.4607", 0xffc71fc260060000, False),
        ("Ed_3_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607", 0xff3fffff9fff0000, True),
        ("Ed_3_pr_scenario_10tgts_situationAwarenessMask.4607", 0xffc71fc260060000, False),
        ("Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607", 0xff3fffff9fff0000, True),
        ("Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607", 0xffc71fc260060000, False),
    ],
)
def test_public_profiles_across_editions(name, expected_mask, expected_rcs):
    sample = ROOT / "test-data/4607" / name
    parsed = [
        parse_dwell_segment(segment.payload)
        for packet in read_packets(sample)
        for segment in packet.segments
        if segment.header.segment_type == SegmentType.DWELL
    ]
    assert len(parsed) == 154
    assert {d.existence_mask for d in parsed} == {expected_mask}
    assert sum(len(d.target_reports) for d in parsed) == 218
    reports = [report for d in parsed for report in d.target_reports]
    assert bool(reports) is True
    assert all((r.radar_cross_section_dbsm is not None) == expected_rcs for r in reports)


def test_situation_awareness_delta_coordinates_are_preserved_and_recovered():
    sample = ROOT / "test-data/4607/Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607"
    parsed = [
        parse_dwell_segment(segment.payload)
        for packet in read_packets(sample)
        for segment in packet.segments
        if segment.header.segment_type == SegmentType.DWELL
    ]
    dwell = next(d for d in parsed if d.target_reports)
    target = dwell.target_reports[0]
    assert target.delta_latitude == 19
    assert target.delta_longitude == 95
    assert target.latitude_deg == pytest.approx(40.704068, abs=5e-5)
    # Wire longitudes use [0, 360); this is geographically equivalent to -113.879943.
    assert target.longitude_deg == pytest.approx(246.120057, abs=5e-5)
