# SPDX-License-Identifier: Apache-2.0
from pathlib import Path

import pytest

from stanag4607.cli import _document, _summary_document
from stanag4607.reader import read_packets


ROOT = Path(__file__).resolve().parents[2]
SAMPLES = sorted((ROOT / "test-data/4607").glob("*.4607"))


@pytest.mark.parametrize("sample", SAMPLES, ids=lambda p: str(p.relative_to(ROOT)))
def test_summary_document_matches_detailed_aggregates(sample: Path):
    packets = read_packets(sample)
    detailed = _document(sample, packets)
    summary = _summary_document(sample, packets)

    assert summary == {key: value for key, value in detailed.items() if key != "packets"}

