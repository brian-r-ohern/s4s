# SPDX-License-Identifier: Apache-2.0
from dataclasses import replace
from datetime import datetime,timezone
from stanag4607.filtering import parse_latlon,_inside_box,_haversine_m,FilterOptions

def test_latlon_and_distance():
    assert parse_latlon('42,-77')==(42.0,-77.0)
    assert _haversine_m((42,-77),(42,-77))==0

def test_box_normal_and_antimeridian():
    assert _inside_box((42,-76),(43,-77),(41,-75))
    assert _inside_box((0,179),(10,170),(-10,-170))
    assert _inside_box((0,-179),(10,170),(-10,-170))


def test_legacy_to_b_prescans_mission_reference_dates():
    """A Mission segment may appear after packets that require its date."""
    from pathlib import Path
    from stanag4607.reader import read_packets
    from stanag4607.filtering import filter_packets

    src = Path(__file__).resolve().parents[2] / 'test-data' / '4607' / 'Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607'
    packets = read_packets(src)
    # Move the first Mission-bearing packet behind the first eight data packets.
    reordered = tuple(packets[1:9]) + (packets[0],) + tuple(packets[9:])
    data, stats = filter_packets(reordered, FilterOptions(set_version='50'))
    assert data.startswith(b'NATO460750')
    assert stats.output_packets == len(reordered)
    assert stats.output_dwells == 154
    assert stats.output_targets == 218
    converted=read_packets(__import__('io').BytesIO(data))
    assert all(packet.header.timestamp_ms != 0 for packet in converted)
    assert stats.timestamp_from_dwell == 154
    assert stats.timestamp_inherited_context == len(reordered)-154
    assert stats.timestamp_unresolved_default == 0
