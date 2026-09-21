#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build all language implementations and run repository verification.

This script deliberately does not rewrite committed reference JSON.  CSV reference
JSON is regenerated in a temporary directory and compared with the committed
files so accidental expectation changes cannot pass silently.
"""
from __future__ import annotations

import argparse
import filecmp
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(command: list[str], *, env: dict[str, str] | None = None) -> None:
    print("+", " ".join(command))
    subprocess.run(command, cwd=ROOT, env=env, check=True)


def python_env() -> dict[str, str]:
    env = os.environ.copy()
    env["PYTHONPATH"] = str(ROOT / "python/src") + os.pathsep + env.get("PYTHONPATH", "")
    return env


def cpp_dump_path() -> Path:
    path = ROOT / "build/cpp/stanag4607-dump"
    if os.name == "nt":
        path = path.with_suffix(".exe")
    return path


def build_cpp() -> None:
    run(["cmake", "-S", "cpp", "-B", "build/cpp", "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"])
    run(["cmake", "--build", "build/cpp"])


def build_java() -> None:
    sources = sorted(str(path.relative_to(ROOT)) for path in (ROOT / "java/src/main/java").rglob("*.java"))
    output = ROOT / "build/java"
    output.mkdir(parents=True, exist_ok=True)
    run(["javac", "-d", "build/java", *sources])
    metadata = output / "META-INF"
    metadata.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / "LICENSE", metadata / "LICENSE")
    shutil.copy2(ROOT / "NOTICE", metadata / "NOTICE")
    manifest = ROOT / "build/java/MANIFEST.MF"
    manifest.write_text("Main-Class: org.stanag4607.Dump\n", encoding="utf-8")
    run(["jar", "cfm", "build/stanag4607-1.0.0.jar", "build/java/MANIFEST.MF", "-C", "build/java", "."])
    filter_manifest = ROOT / "build/java/FILTER.MF"
    filter_manifest.write_text("Main-Class: org.stanag4607.Filter\n", encoding="utf-8")
    run(["jar", "cfm", "build/stanag4607-filter-1.0.0.jar", "build/java/FILTER.MF", "-C", "build/java", "."])


def verify_csv_json() -> None:
    committed = ROOT / "test-data/json"
    with tempfile.TemporaryDirectory(prefix="stanag4607-csv-json-") as temp:
        temp_path = Path(temp)
        run([sys.executable, "tools/csv_reference_to_json.py", "--csv-dir", "test-data/csv", "--output-dir", str(temp_path), "--force"])
        generated = sorted(temp_path.glob("*.reference.json"))
        failures: list[str] = []
        for path in generated:
            expected = committed / path.name
            if not expected.is_file():
                failures.append(f"missing committed reference: {expected.relative_to(ROOT)}")
            elif not filecmp.cmp(path, expected, shallow=False):
                failures.append(f"reference differs: {expected.relative_to(ROOT)}")
        for expected in sorted(committed.glob("*.reference.json")):
            if not (temp_path / expected.name).is_file():
                failures.append(f"committed reference has no current CSV source: {expected.relative_to(ROOT)}")
        if failures:
            raise SystemExit("CSV reference JSON verification FAILED\n- " + "\n- ".join(failures))
        print(f"CSV reference JSON verification PASS ({len(generated)} document(s))")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Build and verify all STANAG 4607 toolkit implementations")
    parser.add_argument("--skip-build", action="store_true")
    parser.add_argument("--skip-tests", action="store_true")
    parser.add_argument("--skip-parity", action="store_true")
    parser.add_argument("--skip-csv-reference", action="store_true")
    parser.add_argument("--skip-semantic-reference", action="store_true")
    parser.add_argument("--skip-fuzz", action="store_true")
    parser.add_argument("--benchmark", action="store_true", help="run non-gating Python throughput benchmark")
    args = parser.parse_args(argv)

    env = python_env()
    if not args.skip_build:
        build_cpp()
        build_java()
    if not args.skip_tests:
        run([sys.executable, "-m", "pytest", "-q", "python/tests"], env=env)
        run(["ctest", "--test-dir", "build/cpp", "--output-on-failure"])
        run([sys.executable, "tools/check_spec_inventory.py"])
    if not args.skip_tests:
        run([sys.executable, "tools/verify_writers.py"], env=env)
    if not args.skip_csv_reference:
        verify_csv_json()
    if not args.skip_semantic_reference:
        for sample in sorted((ROOT / "test-data/4607").glob("*.4607")):
            run([sys.executable, "tools/compare_csv_reference.py", str(sample.relative_to(ROOT))], env=env)
    if not args.skip_parity:
        cpp = str(cpp_dump_path())
        parity_samples = sorted((ROOT / "test-data/4607").glob("*.4607")) + sorted((ROOT / "test-data/synthetic").glob("*.4607"))
        for sample in parity_samples:
            run([
                sys.executable, "tools/cross_language_parity.py", str(sample.relative_to(ROOT)),
                "--cpp", cpp, "--java-classpath", str(ROOT / "build/java"),
            ], env=env)
        for sample in sorted((ROOT / "test-data/4607").glob("*.4607")):
            run([
                sys.executable, "tools/csv_summary_parity.py", str(sample.relative_to(ROOT)),
                "--cpp", cpp, "--java-classpath", str(ROOT / "build/java"),
            ], env=env)
            run([
                sys.executable, "tools/summary_text_parity.py", str(sample.relative_to(ROOT)),
                "--cpp", cpp, "--java-classpath", str(ROOT / "build/java"),
            ], env=env)
    if not args.skip_fuzz:
        run([sys.executable, "tools/fuzz_smoke.py", "--iterations", "500"], env=env)
    if args.benchmark:
        run([sys.executable, "tools/benchmark_decode.py", "--iterations", "10"], env=env)
    print("Overall verification PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
#!/usr/bin/env python3
