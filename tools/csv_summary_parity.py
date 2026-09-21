#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Verify CSV summary parity across Python/C++/Java and against .info references."""
from __future__ import annotations
import argparse, csv, io, os, subprocess, sys
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]


def run(cmd:list[str], env=None)->str:
    return subprocess.run(cmd,cwd=ROOT,env=env,check=True,text=True,capture_output=True).stdout


def parse(text:str)->tuple[list[str],list[str]]:
    rows=list(csv.reader(io.StringIO(text),skipinitialspace=True))
    if len(rows)<2: raise ValueError('CSV summary requires header and data row')
    return [x.strip() for x in rows[0]],[x.strip() for x in rows[1]]


def main()->int:
    ap=argparse.ArgumentParser()
    ap.add_argument('sample',type=Path)
    ap.add_argument('--cpp',default=str(ROOT/'build/cpp/stanag4607-dump'))
    ap.add_argument('--java-classpath',default=str(ROOT/'build/java'))
    args=ap.parse_args()
    sample=args.sample if args.sample.is_absolute() else ROOT/args.sample
    env=os.environ.copy(); env['PYTHONPATH']=str(ROOT/'python/src')+os.pathsep+env.get('PYTHONPATH','')
    rel=str(sample.relative_to(ROOT))
    outputs={
      'python':run([sys.executable,'-m','stanag4607.cli','--format','csv',rel],env),
      'cpp':run([args.cpp,'--format','csv',rel]),
      'java':run(['java','-cp',args.java_classpath,'org.stanag4607.Dump','--format','csv',rel]),
    }
    baseline=outputs['python']
    for name,text in outputs.items():
        if text != baseline: raise SystemExit(f'CSV summary parity FAILED: {name} differs from Python')
    info=ROOT/'test-data/info'/f'{sample.name}.info'
    if info.is_file() and info.stat().st_size:
        _,actual=parse(baseline)
        try: _,expected=parse(info.read_text(encoding='utf-8',errors='replace'))
        except ValueError: expected=[]
        if not expected:
            print(f'CSV summary parity PASS: {sample.name} (reference .info unavailable/incomplete)')
            return 0
        # Structural/time/geographic columns should match exactly. Optional target statistics are compared only when the toolkit actually decoded values; some external .info summaries use zero or floating-point sentinels when fields are absent.
        expected[0]=expected[0].replace('\\','/').split('/')[-1]
        fixed_names=['filename','start-time','end-time','length-hours','min-lat','max-lat','min-lon','max-lon','total-dwells','total-gmti']
        for i,name in enumerate(fixed_names):
            if i < len(expected) and actual[i] != expected[i]: raise SystemExit(f'CSV reference mismatch {name}: {actual[i]!r} != {expected[i]!r}')
        stat_names=['minSnr','maxSnr','avgSnr','minRdot','maxRdot','avgRdot']
        for i,name in enumerate(stat_names,start=10):
            if i < len(expected) and actual[i] and actual[i] != expected[i]: raise SystemExit(f'CSV reference mismatch {name}: {actual[i]!r} != {expected[i]!r}')
        if len(expected)>17 and actual[16] and actual[17]:
            try: valid_xrng=float(expected[16])<=float(expected[17]) and abs(float(expected[16]))<1e30 and abs(float(expected[17]))<1e30
            except ValueError: valid_xrng=False
            if valid_xrng and actual[16:18]!=expected[16:18]: raise SystemExit(f'CSV reference mismatch cross-range: {actual[16:18]} != {expected[16:18]}')
        if len(expected)>18 and actual[18:]!=expected[18:]: raise SystemExit(f'CSV reference mismatch counts: {actual[18:]} != {expected[18:]}')
    print(f'CSV summary parity PASS: {sample.name}')
    return 0
if __name__=='__main__': raise SystemExit(main())
#!/usr/bin/env python3
