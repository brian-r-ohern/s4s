# SPDX-License-Identifier: Apache-2.0
from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = spec_from_file_location("csv_reference_to_json", ROOT / "tools/csv_reference_to_json.py")
assert SPEC and SPEC.loader
MODULE = module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def test_discovers_reference_csv_groups():
    groups = MODULE.discover(ROOT / "test-data/csv")
    assert "Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607" in groups
    assert "Ed_4_pr_scenario_10tgts_situationAwarenessMask.4607" in groups


def test_converts_situation_awareness_reference():
    csv_dir = ROOT / "test-data/csv"
    groups = MODULE.discover(csv_dir)
    sample = "Ed_1_pr_scenario_10tgts_situationAwarenessMask.4607"
    document = MODULE.convert_sample(sample, groups[sample], csv_dir)
    assert document["schema"] == "stanag4607-csv-reference-v1"
    assert document["edition"] == 1
    assert document["profile"] == "situation-awareness"
    assert document["counts"]["dwells"] == 154
    assert document["counts"]["targetReports"] == 218
    assert document["warnings"] == []
    dwell = next(item for item in document["dwells"] if item["rvstNum"] == 0 and item["dwellNum"] == 2)
    assert dwell["nTotalMti"] == 3
    assert len(dwell["targetReports"]) == 3
    assert dwell["targetReports"][0]["tgtLat"] == 40.704068
    assert dwell["targetReports"][0]["disEnt"] == 3


def test_converts_edition_a_reference_without_nav():
    csv_dir = ROOT / "test-data/csv"
    groups = MODULE.discover(csv_dir)
    sample = "Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607"
    document = MODULE.convert_sample(sample, groups[sample], csv_dir)
    assert document["edition"] == 4
    assert document["profile"] == "precision-targeting-plus-rcs"
    assert document["counts"]["dwells"] == 154
    assert document["counts"]["targetReports"] == 218
    assert document["counts"]["navigation"] == 0
    assert document["warnings"] == []
