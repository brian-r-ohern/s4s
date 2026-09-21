#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Convert the public/reference STANAG 4607 CSV exports into deterministic JSON.

The CSV exports are semantic/reference data, not a byte-for-byte representation of
STANAG 4607.  This tool groups the dwell, MTI, RSR, and optional NAV CSVs that
share a sample basename and emits one JSON document suitable for regression and
cross-language validation.
"""
from __future__ import annotations

import argparse
import csv
import json
import re
from collections import defaultdict
from pathlib import Path
from typing import Any

SCHEMA = "stanag4607-csv-reference-v1"
CSV_SUFFIXES = ("dwell", "mti", "rsr", "nav")

INTEGER_COLUMNS = {
    "missionId", "jobId", "rvstNum", "dwellNum", "lastDwl", "nTotalMti",
    "nRevisits", "nTotalDwells", "nMtiOnTgts", "nMtiWithTruth",
    "isMovingJob", "fromDwell", "disApp", "disEnt",
}
BOOLEAN_COLUMNS = {"lastDwl", "isMovingJob", "fromDwell"}


def _coerce(column: str, value: str) -> Any:
    text = value.strip()
    if text == "":
        return None
    if column in BOOLEAN_COLUMNS:
        try:
            return bool(int(text))
        except ValueError:
            return text
    if column in INTEGER_COLUMNS:
        try:
            return int(text)
        except ValueError:
            return text
    # Preserve identifiers and other textual values verbatim except outer whitespace.
    if column in {"platformId"}:
        return text
    try:
        return float(text)
    except ValueError:
        return text


def _read_csv(path: Path) -> list[dict[str, Any]]:
    with path.open("r", encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames is None:
            raise ValueError(f"{path}: missing CSV header")
        rows: list[dict[str, Any]] = []
        for row in reader:
            rows.append({key.strip(): _coerce(key.strip(), value or "") for key, value in row.items()})
        return rows


def _sample_basename(path: Path) -> tuple[str, str] | None:
    name = path.name
    for kind in CSV_SUFFIXES:
        suffix = f".{kind}.csv"
        if name.endswith(suffix):
            return name[: -len(suffix)], kind
    return None


def _edition(sample: str) -> int | None:
    match = re.match(r"Ed_?(\d+)_", sample, re.IGNORECASE)
    return int(match.group(1)) if match else None


def _profile(sample: str) -> str:
    lowered = sample.lower()
    if "situationawareness" in lowered:
        return "situation-awareness"
    if "precisiontargeting" in lowered:
        return "precision-targeting-plus-rcs" if "rcs" in lowered else "precision-targeting"
    return "unknown"


def _json_source_name(path: Path, csv_dir: Path) -> str:
    try:
        return path.relative_to(csv_dir.parent).as_posix()
    except ValueError:
        return path.as_posix()


def convert_sample(sample: str, files: dict[str, Path], csv_dir: Path) -> dict[str, Any]:
    rows = {kind: _read_csv(path) for kind, path in sorted(files.items())}
    dwells = rows.get("dwell", [])
    targets = rows.get("mti", [])
    rsr = rows.get("rsr", [])
    nav = rows.get("nav", [])

    targets_by_dwell: dict[tuple[Any, Any, Any, Any], list[dict[str, Any]]] = defaultdict(list)
    for target in targets:
        key = (target.get("missionId"), target.get("jobId"), target.get("rvstNum"), target.get("dwellNum"))
        targets_by_dwell[key].append(target)

    normalized_dwells: list[dict[str, Any]] = []
    unmatched_targets = set(targets_by_dwell)
    for dwell in dwells:
        key = (dwell.get("missionId"), dwell.get("jobId"), dwell.get("rvstNum"), dwell.get("dwellNum"))
        nested = targets_by_dwell.get(key, [])
        unmatched_targets.discard(key)
        entry = dict(dwell)
        entry["targetReports"] = [dict(target, reportIndex=index) for index, target in enumerate(nested)]
        normalized_dwells.append(entry)

    warnings: list[str] = []
    if unmatched_targets:
        warnings.append(f"{len(unmatched_targets)} MTI dwell key(s) have no matching dwell row")
    declared_targets = sum(int(d.get("nTotalMti") or 0) for d in dwells)
    if dwells and declared_targets != len(targets):
        warnings.append(f"sum(nTotalMti)={declared_targets} but MTI rows={len(targets)}")
    if rsr:
        summary = rsr[0]
        if summary.get("nTotalDwells") is not None and int(summary["nTotalDwells"]) != len(dwells):
            warnings.append(f"RSR nTotalDwells={summary['nTotalDwells']} but dwell rows={len(dwells)}")
        if summary.get("nTotalMti") is not None and int(summary["nTotalMti"]) != len(targets):
            warnings.append(f"RSR nTotalMti={summary['nTotalMti']} but MTI rows={len(targets)}")
    else:
        summary = None

    return {
        "schema": SCHEMA,
        "sampleId": sample.removesuffix(".4607"),
        "binaryName": sample if sample.endswith(".4607") else f"{sample}.4607",
        "edition": _edition(sample),
        "profile": _profile(sample),
        "sources": {kind: _json_source_name(path, csv_dir) for kind, path in sorted(files.items())},
        "counts": {
            "dwells": len(dwells),
            "targetReports": len(targets),
            "navigation": len(nav),
            "rsrRows": len(rsr),
        },
        "summary": summary,
        "dwells": normalized_dwells,
        "navigation": nav,
        "warnings": warnings,
    }


def discover(csv_dir: Path) -> dict[str, dict[str, Path]]:
    groups: dict[str, dict[str, Path]] = defaultdict(dict)
    for path in sorted(csv_dir.glob("*.csv")):
        parsed = _sample_basename(path)
        if parsed is None:
            continue
        sample, kind = parsed
        if kind in groups[sample]:
            raise ValueError(f"duplicate {kind} CSV for sample {sample}")
        groups[sample][kind] = path
    return dict(groups)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Convert STANAG 4607 reference CSV exports to deterministic JSON")
    parser.add_argument("--csv-dir", type=Path, default=Path("test-data/csv"))
    parser.add_argument("--output-dir", type=Path, default=Path("test-data/json"))
    parser.add_argument("--sample", help="convert one exact sample basename (with or without .4607)")
    parser.add_argument("--force", action="store_true", help="overwrite existing JSON files")
    parser.add_argument("--strict", action="store_true", help="fail if a sample lacks dwell/MTI/RSR CSV or has validation warnings")
    parser.add_argument("--list", action="store_true", help="list discovered CSV sample groups without converting")
    args = parser.parse_args(argv)

    groups = discover(args.csv_dir)
    if args.sample:
        requested = args.sample if args.sample.endswith(".4607") else f"{args.sample}.4607"
        groups = {name: files for name, files in groups.items() if name == requested}
        if not groups:
            raise SystemExit(f"sample not found in {args.csv_dir}: {requested}")

    if args.list:
        for sample, files in sorted(groups.items()):
            print(f"{sample}: {', '.join(sorted(files))}")
        return 0

    args.output_dir.mkdir(parents=True, exist_ok=True)
    failures = 0
    for sample, files in sorted(groups.items()):
        missing = [kind for kind in ("dwell", "mti", "rsr") if kind not in files]
        if missing:
            message = f"SKIP {sample}: missing {', '.join(missing)} CSV"
            print(message)
            if args.strict:
                failures += 1
            continue
        document = convert_sample(sample, files, args.csv_dir)
        destination = args.output_dir / f"{sample}.reference.json"
        if destination.exists() and not args.force:
            print(f"SKIP {sample}: {destination} exists (use --force)")
            continue
        destination.write_text(json.dumps(document, indent=2, sort_keys=True, allow_nan=False) + "\n", encoding="utf-8")
        state = "PASS" if not document["warnings"] else "WARN"
        print(f"{state} {sample}: dwells={document['counts']['dwells']} targets={document['counts']['targetReports']} -> {destination}")
        for warning in document["warnings"]:
            print(f"  warning: {warning}")
        if args.strict and document["warnings"]:
            failures += 1
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
#!/usr/bin/env python3
