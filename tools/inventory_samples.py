#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
from collections import Counter
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "python" / "src"))
from stanag4607 import SegmentType, parse_dwell_segment, read_packets  # noqa: E402

for sample in sorted((ROOT / "test-data" / "4607").glob("*.4607")):
    packets = read_packets(sample)
    segment_counts = Counter(s.header.segment_type_value for p in packets for s in p.segments)
    masks = Counter()
    targets = 0
    for packet in packets:
        for segment in packet.segments:
            if segment.header.segment_type is SegmentType.DWELL:
                dwell = parse_dwell_segment(segment.payload)
                masks[dwell.existence_mask] += 1
                targets += len(dwell.target_reports)
    mask_text = {f"0x{mask:016x}": count for mask, count in sorted(masks.items())}
    print(
        f"{sample.relative_to(ROOT)}: bytes={sample.stat().st_size} packets={len(packets)} "
        f"versions={sorted(set(p.header.version_id for p in packets))} "
        f"segments={dict(sorted(segment_counts.items()))} dwell_masks={mask_text} targets={targets}"
    )
#!/usr/bin/env python3
