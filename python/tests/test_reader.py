# SPDX-License-Identifier: Apache-2.0
from pathlib import Path
import io
import pytest
from stanag4607 import PacketReader, TruncatedDataError

ROOT = Path(__file__).resolve().parents[2]
SAMPLES = sorted((ROOT / "test-data/4607").glob("*.4607"))

@pytest.mark.parametrize("sample", SAMPLES, ids=lambda p: str(p.relative_to(ROOT)))
def test_sample_framing(sample: Path):
    data = sample.read_bytes()
    packets = tuple(PacketReader(io.BytesIO(data)))
    assert packets
    assert sum(p.header.packet_size for p in packets) == len(data)
    assert all(s.header.segment_size == len(s.payload) + 5 for p in packets for s in p.segments)


def test_truncated_packet_is_rejected():
    sample = SAMPLES[0].read_bytes()
    with pytest.raises(TruncatedDataError):
        tuple(PacketReader(io.BytesIO(sample[:-1])))
