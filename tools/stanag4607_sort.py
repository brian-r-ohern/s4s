#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Stable time-order sorter for STANAG 4607 packets.

The sorter rewrites packets byte-for-byte; only packet order changes. Effective
time is taken from the first Dwell D6 when available, otherwise Platform
Location time. Untimed packets retain original relative order after timed data.
"""
from __future__ import annotations
import argparse, sys
from datetime import date,timedelta
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT/'python'/'src'))
from stanag4607.reader import read_packets
from stanag4607.dwell import parse_dwell_segment
from stanag4607.segments import decode_platform_location, decode_mission
from stanag4607.writer import encode_packets


def effective_times(packets):
    mission_date=None; out=[]
    for idx,p in enumerate(packets):
        if p.header.reference_date:
            mission_date=date(p.header.reference_year,p.header.reference_month,p.header.reference_day)
        stamp=None
        for s in p.segments:
            t=s.header.segment_type_value
            try:
                if t==1 and p.header.framing_family=='legacy':
                    m=decode_mission(s.payload,edition_b=False,strict=False)
                    if m.reference_year and m.reference_month and m.reference_day: mission_date=date(m.reference_year,m.reference_month,m.reference_day)
                elif t==2:
                    d=parse_dwell_segment(s.payload,strict=False,version_id=p.header.version_id,framing_family=p.header.framing_family)
                    if d.dwell_time_ms is not None:
                        base=mission_date or (date(p.header.reference_year,p.header.reference_month,p.header.reference_day) if p.header.reference_date else None)
                        stamp=(base.toordinal()*86400000 if base else 0)+d.dwell_time_ms; break
                elif t in (13,9):
                    x=decode_platform_location(s.payload,edition_b=p.header.framing_family=='edition-b',strict=False)
                    if x.location_time_ms is not None:
                        base=mission_date or (date(p.header.reference_year,p.header.reference_month,p.header.reference_day) if p.header.reference_date else None)
                        stamp=(base.toordinal()*86400000 if base else 0)+x.location_time_ms
            except Exception: pass
        if stamp is None and p.header.timestamp_ms is not None:
            base=date(p.header.reference_year,p.header.reference_month,p.header.reference_day)
            stamp=base.toordinal()*86400000+p.header.timestamp_ms
        out.append((stamp,idx,p))
    return out

def main()->int:
    ap=argparse.ArgumentParser(prog='stanag4607-sort',description='Stable time-order STANAG 4607 packets without changing packet bytes',formatter_class=argparse.RawDescriptionHelpFormatter,epilog='''The sort is stable: packets with equal effective time keep their original relative order. Untimed packets follow timed packets and also retain relative order.

Example:
  stanag4607-sort input.4607 -o sorted.4607
''')
    ap.add_argument('--version',action='version',version='stanag4607-sort 1.0.1'); ap.add_argument('input',help='input STANAG 4607 file');ap.add_argument('-o','--output',required=True,help='output STANAG 4607 file');args=ap.parse_args()
    packets=read_packets(args.input); keyed=effective_times(packets)
    ordered=sorted(keyed,key=lambda x:(x[0] is None,x[0] if x[0] is not None else 0,x[1]))
    Path(args.output).write_bytes(encode_packets((x[2] for x in ordered),preserve_raw=True))
    timed=sum(x[0] is not None for x in keyed)
    print(f'Packets: {len(packets)}');print(f'Timed packets: {timed}');print(f'Untimed packets: {len(packets)-timed}');print('Packet bytes preserved: yes')
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
