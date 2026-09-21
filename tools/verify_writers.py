#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
import io, subprocess, sys, tempfile
from collections import Counter
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'python/src'))
from stanag4607.reader import read_packets
from stanag4607.writer import encode_packets,encode_dwell,legacy_convert_packet
from stanag4607.dwell import parse_dwell_segment

def main()->int:
    files=sorted((ROOT/'test-data/4607').glob('*.4607'))+sorted((ROOT/'test-data/synthetic').glob('*.4607'))
    packets_checked=dwells_checked=0
    for path in files:
        original=path.read_bytes(); packets=read_packets(path); packets_checked+=len(packets)
        if encode_packets(packets,preserve_raw=True)!=original: raise SystemExit(f'raw regeneration mismatch: {path}')
        for p in packets:
            for s in p.segments:
                if s.header.segment_type_value==2:
                    d=parse_dwell_segment(s.payload,strict=False,version_id=p.header.version_id,framing_family=p.header.framing_family)
                    if encode_dwell(d,version_id=p.header.version_id)!=s.payload: raise SystemExit(f'canonical Dwell regeneration mismatch: {path}')
                    dwells_checked+=1
    src=ROOT/'test-data/4607/Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607'; ps=read_packets(src)
    converted=b''.join(legacy_convert_packet(p,'41') for p in ps); cp=read_packets(io.BytesIO(converted))
    if {p.header.version_id for p in cp}!={'41'}:raise SystemExit('legacy conversion target version mismatch')
    roundtrip=b''.join(legacy_convert_packet(p,'20') for p in cp); rp=read_packets(io.BytesIO(roundtrip))
    if len(rp)!=len(ps):raise SystemExit('legacy conversion packet-count mismatch')
    for a,b in zip(ps,rp):
        if a.header.version_id!=b.header.version_id or len(a.segments)!=len(b.segments):raise SystemExit('legacy conversion semantic mismatch')
        if [s.payload for s in a.segments]!=[s.payload for s in b.segments]:raise SystemExit('legacy conversion changed segment payload')
    with tempfile.TemporaryDirectory() as td:
        out=Path(td)/'sorted.4607'; env=dict(__import__('os').environ);env['PYTHONPATH']=str(ROOT/'python/src')
        subprocess.run([sys.executable,str(ROOT/'tools/stanag4607_sort.py'),str(src),'-o',str(out)],check=True,capture_output=True,text=True,env=env)
        before=read_packets(src);after=read_packets(out)
        if Counter(p.raw for p in before)!=Counter(p.raw for p in after):raise SystemExit('sorter changed packet bytes/multiset')
    print(f'Writer verification PASS: {len(files)} files, {packets_checked} packets, {dwells_checked} canonical Dwells')
    print('Legacy conversion PASS: 20 -> 41 -> 20 semantic/payload round-trip')
    print('Stable sorter PASS: packet multiset preserved byte-for-byte')
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
