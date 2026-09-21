#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Check licensing, repository hygiene, and publication-exclusion policy."""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXCLUDED_DIRS = {".git", "build", "release-artifacts", "target", ".pytest_cache", ".venv"}
FORMAL_PUBLICATION_SUFFIXES = {".pdf", ".doc", ".docx", ".odt", ".rtf", ".ppt", ".pptx"}
CODE_SUFFIXES = {".py", ".cpp", ".hpp", ".java", ".bat", ".ps1", ".yaml", ".yml"}
NORMATIVE_COVER_MARKERS = (
    "nato standardization agreement",
    "north atlantic treaty organization standardization office",
    "allied engineering documentation publication",
    "ratification, implementation and reservations",
)
def source_files():
    for path in ROOT.rglob("*"):
        if not path.is_file() or any(part in EXCLUDED_DIRS for part in path.relative_to(ROOT).parts):
            continue
        yield path


def text(path: Path) -> str | None:
    try:
        return path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return None


def check_markdown_links(path: Path, value: str, failures: list[str]) -> None:
    for match in re.finditer(r"(?<!!)\[[^]]+\]\(([^)]+)\)", value):
        target = match.group(1).split("#", 1)[0].strip()
        if not target or "://" in target or target.startswith("mailto:"):
            continue
        if not (path.parent / target).resolve().exists():
            failures.append(f"broken local link: {path.relative_to(ROOT)} -> {target}")


def main() -> int:
    failures: list[str] = []
    inspected = list(source_files())
    for path in inspected:
        relative = path.relative_to(ROOT)
        if path.suffix.lower() in FORMAL_PUBLICATION_SUFFIXES:
            failures.append(f"formal-publication file type present: {relative}")
        raw = path.read_bytes()[:8]
        if raw.startswith(b"%PDF-") or raw.startswith(bytes.fromhex("D0CF11E0A1B11AE1")):
            failures.append(f"formal-publication binary signature present: {relative}")
        value = text(path)
        if value is None:
            continue
        lowered = value.lower()
        if relative != Path("tools/repository_policy_check.py"):
            for match in re.finditer(r"spdx-license-identifier:\s*([^\s]+)", lowered):
                if match.group(1) != "apache-2.0":
                    failures.append(f"non-Apache SPDX identifier in {relative}: {match.group(1)}")
        if relative.parts[0] in {"docs", "spec"}:
            for marker in NORMATIVE_COVER_MARKERS:
                if marker in lowered:
                    failures.append(f"possible copied publication marker in {relative}: {marker}")
            if len(value) > 150_000:
                failures.append(f"unusually large documentation/specification text: {relative}")
        if path.suffix.lower() == ".md":
            check_markdown_links(path, value, failures)
        if path.suffix.lower() in CODE_SUFFIXES or path.name in {"CMakeLists.txt", "pyproject.toml"}:
            if "SPDX-License-Identifier: Apache-2.0" not in value:
                failures.append(f"missing Apache-2.0 SPDX marker: {relative}")

    for generated in ROOT.rglob("__pycache__"):
        if not any(part in EXCLUDED_DIRS for part in generated.relative_to(ROOT).parts):
            failures.append(f"generated cache directory present: {generated.relative_to(ROOT)}")
    if (ROOT / "python/src/stanag4607.egg-info").exists():
        failures.append("generated Python egg-info is present in source tree")

    required_text = {
        "python/pyproject.toml": 'license = "Apache-2.0"',
        "CITATION.cff": 'license: "Apache-2.0"',
        "java/pom.xml": "Apache License, Version 2.0",
        "spec/inventory/standards.yaml": "normative_documents_redistributed: false",
        "MAINTAINERS.md": "brian.r.ohern@gmail.com",
        "SUPPORTED_EDITIONS.md": "# V1 Support Matrix",
        "docs/API_COMPATIBILITY_1.0.md": "Beginning with V1.0.0",
        "docs/V1_RELEASE_CHECKLIST.md": "# V1.0.0 release checklist",
    }
    for name, expected in required_text.items():
        value = (ROOT / name).read_text(encoding="utf-8")
        if expected not in value:
            failures.append(f"required policy metadata absent from {name}: {expected}")
    citation = (ROOT / "CITATION.cff").read_text(encoding="utf-8")
    if "2026-MM-DD" in citation or "github.com/..." in citation:
        failures.append("CITATION.cff contains release placeholders")

    if failures:
        print("Repository policy check FAILED")
        for failure in failures:
            print(f"- {failure}")
        return 1
    print(f"Repository policy check PASS ({len(inspected)} source files inspected)")
    print("- Apache-2.0 is the only detected project license")
    print("- no formal-publication file types or binary signatures detected")
    print("- no normative cover-page markers or oversized docs/spec texts detected")
    print("- Markdown local links and required packaging metadata passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
