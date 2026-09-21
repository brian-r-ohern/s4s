# Step 8 — Edition A Samples and CSV Reference JSON

Version 0.7.0 incorporates Version ID `40` public samples and the reorganized test-data tree. The two exercised Dwell profiles are now represented explicitly in the machine-readable specification:

- Situation Awareness: `0xffc71fc260060000`
- Precision Targeting (Editions 1–2): `0xff3fffff9ffe0000`
- Precision Targeting + RCS (Editions 3/A): `0xff3fffff9fff0000`

`tools/csv_reference_to_json.py` converts companion CSV reference exports into deterministic semantic JSON. The output is intentionally labeled `stanag4607-csv-reference-v1`: CSV data is useful independent truth/reference data, but it is not a lossless representation of every wire field.

The converter groups files by the shared `.4607` basename, nests MTI rows under their `(missionId, jobId, rvstNum, dwellNum)` Dwell row, preserves the RSR summary and optional NAV rows, validates Dwell/MTI totals, and refuses to overwrite JSON unless `--force` is specified.

Examples:

```bash
python tools/csv_reference_to_json.py --list
python tools/csv_reference_to_json.py --force
python tools/csv_reference_to_json.py --sample Ed_4_pr_scenario_10tgts_situationAwarenessMask
```

`tools/build_and_verify.py` provides the repeatable development workflow: build C++ and Java, run Python/C++ tests, validate specification inventory, regenerate CSV reference JSON into a temporary directory and compare it with committed reference JSON, then run Python/C++/Java dump parity for every binary sample. It never rewrites committed reference JSON.
