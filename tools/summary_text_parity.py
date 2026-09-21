#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Verify that C++, Java, and Python text summaries are identical."""
from __future__ import annotations
import argparse, os, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def run(cmd: list[str], env=None) -> str:
    return subprocess.run(cmd, cwd=ROOT, env=env, text=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, check=True).stdout.replace('\r\n','\n')

def main() -> int:
    ap=argparse.ArgumentParser()
    ap.add_argument('sample')
    ap.add_argument('--cpp', required=True)
    ap.add_argument('--java-classpath', required=True)
    a=ap.parse_args()
    sample=a.sample
    env=os.environ.copy(); env['PYTHONPATH']=str(ROOT/'python/src')+os.pathsep+env.get('PYTHONPATH','')
    outputs={
      'python': run([sys.executable,'-m','stanag4607.cli','--summary',sample],env),
      'cpp': run([a.cpp,'--summary',sample]),
      'java': run(['java','-cp',a.java_classpath,'org.stanag4607.Dump','--summary',sample]),
    }
    baseline=outputs['python']
    failures=[]
    for name,text in outputs.items():
        if text != baseline: failures.append(name)
    if failures:
        for name,text in outputs.items():
            print(f'--- {name} ---\n{text}', file=sys.stderr)
        raise SystemExit('text summary parity FAILED: '+', '.join(failures))
    print(f'text summary parity PASS: {sample}')
    return 0
if __name__=='__main__': raise SystemExit(main())
#!/usr/bin/env python3
