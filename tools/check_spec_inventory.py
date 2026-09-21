#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Perform dependency-free structural checks on repository specification files."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
required = [
    ROOT / "spec/common/packet_header.yaml",
    ROOT / "spec/common/segment_header.yaml",
    ROOT / "spec/common/segment_types.yaml",
    ROOT / "spec/common/dwell_existence_mask.yaml",
    ROOT / "spec/common/precision_targeting_profile.yaml",
    ROOT / "spec/common/situation_awareness_profile.yaml",
    ROOT / "spec/editions/edition_a/profile.yaml",
    ROOT / "spec/inventory/standards.yaml",
    ROOT / "docs/standards.md",
]

errors: list[str] = []
for path in required:
    if not path.is_file():
        errors.append(f"missing: {path.relative_to(ROOT)}")

packet = (ROOT / "spec/common/packet_header.yaml").read_text(encoding="utf-8")
segment = (ROOT / "spec/common/segment_header.yaml").read_text(encoding="utf-8")
segment_types = (ROOT / "spec/common/segment_types.yaml").read_text(encoding="utf-8")
dwell_mask = (ROOT / "spec/common/dwell_existence_mask.yaml").read_text(encoding="utf-8")

if "size_bytes: 32" not in packet:
    errors.append("packet header size is not 32")
if "size_bytes: 5" not in segment:
    errors.append("segment header size is not 5")
if "size_bytes: 8" not in dwell_mask or "bits: 64" not in dwell_mask:
    errors.append("dwell existence mask is not recorded as 8 bytes / 64 bits")

for field_id in [f"P{i}" for i in range(1, 11)]:
    if not re.search(rf"\bid:\s*{re.escape(field_id)}\b", packet):
        errors.append(f"missing packet field {field_id}")
for field_id in ["S1", "S2"]:
    if not re.search(rf"\bid:\s*{field_id}\b", segment):
        errors.append(f"missing segment field {field_id}")

expected_segment_types = {
    1: "mission", 2: "dwell", 3: "hrr", 4: "range_doppler",
    5: "job_definition", 6: "free_text", 7: "low_reflectivity_index",
    8: "group", 9: "attached_target", 10: "test_and_status",
    11: "system_specific", 12: "processing_history", 13: "platform_location",
    101: "job_request", 102: "job_acknowledge",
}
for value, name in expected_segment_types.items():
    if not re.search(rf"^\s+{value}:\s+{name}\s*$", segment_types, re.MULTILINE):
        errors.append(f"missing segment type {value}: {name}")

expected_mask_fields = [(f"D{i}", 65 - i) for i in range(2, 32)]
expected_mask_fields.extend((f"D32.{i}", 34 - i) for i in range(1, 19))
for field_id, bit in expected_mask_fields:
    pattern = rf"id:\s*{re.escape(field_id)},\s+name:.*?bit:\s*{bit},"
    if not re.search(pattern, dwell_mask):
        errors.append(f"missing or incorrect dwell-mask mapping {field_id} -> bit {bit}")
if 'mask: "0x000000000000ffff"' not in dwell_mask:
    errors.append("dwell-mask spare low 16-bit mask is missing")

if errors:
    print("Specification inventory check FAILED")
    for error in errors:
        print(f"- {error}")
    sys.exit(1)
print("Specification inventory check PASSED")
#!/usr/bin/env python3
