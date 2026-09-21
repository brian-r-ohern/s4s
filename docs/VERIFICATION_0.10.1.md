# v0.10.1 verification record

Maintenance release validating family-based legacy Version ID dispatch.

- Python: 79 tests passed.
- C++: 6/6 CTest tests passed.
- Specification inventory: passed.
- Existing Edition 1/2/3/A CSV semantic comparisons remained passing (29,020 values).
- Existing Python/C++/Java parity remained passing for the eight reference binary samples before the long fuzz stage.
- New regression: a complete Edition 2 precision-targeting sample was rewritten in-memory from Version ID `20` to `21`; C++, Python, and Java each decoded all 194 packets, 154 Dwells, and 218 Target Reports. Version `21` is identified as Edition 2, version/amendment 1 and routed through the legacy Edition 2 Dwell family.
- C++ summary now displays segment counts in addition to packet/platform/Dwell/target counts.

The user's VADER Version 21 sample is not distributed with the project, so final confirmation of its 32,016 Dwells / 119,569 Target Reports is a field test to be performed by the user.
