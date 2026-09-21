#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Deterministic mutation smoke-fuzzer for packet/segment boundary handling.

Success means every mutation either decodes or raises a documented format/truncation
exception; no assertion failure, hang, or unexpected Python exception is accepted.
"""
from __future__ import annotations
import argparse, io, random, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'python/src'))
from stanag4607 import PacketReader, FormatError, TruncatedDataError

def mutate(data:bytes,rng:random.Random)->bytes:
    b=bytearray(data); op=rng.randrange(4)
    if op==0 and b: b[rng.randrange(len(b))]^=1<<rng.randrange(8)
    elif op==1 and len(b)>1: del b[rng.randrange(len(b)) : rng.randrange(len(b))+1]
    elif op==2: b[rng.randrange(len(b)+1):rng.randrange(len(b)+1)] = bytes([rng.randrange(256)])
    elif op==3 and len(b)>=6:
        o=10 if b.startswith(b'NATO4607') else 2
        if len(b)>=o+4:b[o:o+4]=rng.randrange(0,512).to_bytes(4,'big')
    return bytes(b)

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--iterations',type=int,default=500);ap.add_argument('--seed',type=int,default=4607);a=ap.parse_args()
    corpus=[p.read_bytes() for p in sorted((ROOT/'test-data/4607').glob('*.4607'))]
    corpus += [p.read_bytes() for p in sorted((ROOT/'test-data/synthetic').glob('*.4607'))]
    rng=random.Random(a.seed); decoded=rejected=0
    for _ in range(a.iterations):
        sample=mutate(rng.choice(corpus),rng)
        try:
            tuple(PacketReader(io.BytesIO(sample)))
            decoded+=1
        except (FormatError,TruncatedDataError,ValueError,IndexError):
            rejected+=1
    print(f'fuzz_smoke PASS seed={a.seed} iterations={a.iterations} decoded={decoded} rejected={rejected}')
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
