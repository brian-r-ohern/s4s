#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Run Python, C++, and Java dump commands and compare their JSON output."""
from __future__ import annotations
import argparse
import json
import math
import os
from pathlib import Path
import subprocess
import sys
from typing import Any

ROOT = Path(__file__).resolve().parents[1]

def run(command: list[str], env: dict[str, str] | None = None) -> dict[str, Any]:
    result = subprocess.run(command, cwd=ROOT, env=env, text=True, capture_output=True)
    if result.returncode:
        raise SystemExit(f"command failed ({result.returncode}): {' '.join(command)}\n{result.stderr}")
    try:
        return json.loads(result.stdout)
    except json.JSONDecodeError as error:
        raise SystemExit(f"invalid JSON from {' '.join(command)}: {error}\n{result.stdout[:1000]}") from error

def compare(left: Any, right: Any, path: str = "$", tolerance: float = 1e-12) -> list[str]:
    if isinstance(left, (int, float)) and not isinstance(left, bool) and isinstance(right, (int, float)) and not isinstance(right, bool):
        if math.isclose(float(left), float(right), rel_tol=tolerance, abs_tol=tolerance): return []
        return [f"{path}: {left!r} != {right!r}"]
    if type(left) is not type(right): return [f"{path}: type {type(left).__name__} != {type(right).__name__}"]
    if isinstance(left, dict):
        errors=[]
        for key in sorted(set(left) | set(right)):
            if key == "file": continue
            if key not in left: errors.append(f"{path}.{key}: missing from reference")
            elif key not in right: errors.append(f"{path}.{key}: missing from candidate")
            else: errors.extend(compare(left[key], right[key], f"{path}.{key}", tolerance))
        return errors
    if isinstance(left, list):
        if len(left) != len(right): return [f"{path}: length {len(left)} != {len(right)}"]
        errors=[]
        for index,(a,b) in enumerate(zip(left,right)): errors.extend(compare(a,b,f"{path}[{index}]",tolerance))
        return errors
    return [] if left == right else [f"{path}: {left!r} != {right!r}"]

def main() -> int:
    parser=argparse.ArgumentParser()
    parser.add_argument("file", type=Path)
    parser.add_argument("--summary", action="store_true")
    cpp_default = ROOT / "build/cpp/stanag4607-dump"
    if os.name == "nt": cpp_default = cpp_default.with_suffix(".exe")
    parser.add_argument("--cpp", default=str(cpp_default))
    parser.add_argument("--java-classpath", default=str(ROOT / "build/java"))
    parser.add_argument("--python", default=sys.executable)
    parser.add_argument("--tolerance", type=float, default=1e-12)
    parser.add_argument("--write-results", type=Path)
    args=parser.parse_args()
    source=str(args.file.resolve())
    common=["--format","json"] + (["--summary"] if args.summary else []) + [source]
    env=os.environ.copy(); env["PYTHONPATH"]=str(ROOT / "python/src") + os.pathsep + env.get("PYTHONPATH","")
    outputs={
      "python": run([args.python,"-m","stanag4607.cli",*common],env),
      "cpp": run([args.cpp,*common]),
      "java": run(["java","-cp",args.java_classpath,"org.stanag4607.Dump",*common]),
    }
    if args.write_results:
        args.write_results.mkdir(parents=True,exist_ok=True)
        for name,data in outputs.items(): (args.write_results/f"{name}.json").write_text(json.dumps(data,indent=2,sort_keys=True)+"\n")
    errors=[]
    for name in ("cpp","java"):
        differences=compare(outputs["python"],outputs[name],tolerance=args.tolerance)
        errors.extend(f"{name}: {item}" for item in differences)
    if errors:
        print(f"Parity FAILED: {len(errors)} difference(s)",file=sys.stderr)
        for error in errors[:100]: print(error,file=sys.stderr)
        return 1
    print(f"Parity PASS: Python, C++, and Java agree for {args.file}")
    print(f"  packets={outputs['python']['packet_count']} dwells={outputs['python']['dwell_count']} targets={outputs['python']['target_report_count']}")
    return 0
if __name__ == "__main__": raise SystemExit(main())
#!/usr/bin/env python3
