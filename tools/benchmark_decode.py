#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Simple repeatable decode throughput benchmark (not a hard CI gate)."""
from __future__ import annotations
import argparse, os, statistics, sys, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT/'python/src'))
from stanag4607 import read_packets
from stanag4607.dwell import parse_dwell_segment

def one(path:Path)->tuple[int,int,int]:
    packets=read_packets(path); dwells=targets=0
    for p in packets:
        for s in p.segments:
            if s.header.segment_type_value==2:
                d=parse_dwell_segment(s.payload,version_id=p.header.version_id,framing_family=p.header.framing_family)
                dwells+=1; targets+=len(d.target_reports)
    return len(packets),dwells,targets

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--iterations',type=int,default=20);ap.add_argument('files',nargs='*');a=ap.parse_args()
    files=[Path(x) for x in a.files] or sorted((ROOT/'test-data/4607').glob('*.4607'))
    total=sum(p.stat().st_size for p in files); samples=[]
    expected=[one(p) for p in files]
    for _ in range(a.iterations):
        t=time.perf_counter(); got=[one(p) for p in files]; elapsed=time.perf_counter()-t
        assert got==expected; samples.append(elapsed)
    med=statistics.median(samples); rate=(total*a.iterations)/sum(samples)/1024/1024
    print(f'files={len(files)} bytes_per_iteration={total} iterations={a.iterations}')
    print(f'median_seconds={med:.6f} aggregate_MiB_per_second={rate:.3f}')
    return 0
if __name__=='__main__': raise SystemExit(main())
#!/usr/bin/env python3
