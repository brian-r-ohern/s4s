#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Filter and edit STANAG 4607 data."""
from __future__ import annotations
import argparse,sys,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT/'python'/'src'))
from stanag4607 import __version__
from stanag4607.reader import read_packets
from stanag4607.filtering import FilterOptions,filter_packets,parse_iso8601,parse_latlon

CLASS_NAMES={'TOP_SECRET':1,'TOP-SECRET':1,'SECRET':2,'CONFIDENTIAL':3,'RESTRICTED':4,'UNCLASSIFIED':5}
SYNTAX_NAMES={'human-readable':-1,'human_readable':-1,'stanag4774':0,'stanag-4774':0,'ism.xml':1,'us-human-readable':2,'nation-human-readable':3,'0':0,'1':1,'2':2,'3':3}

def classification(v:str)->int:
    u=v.strip().upper()
    if u in CLASS_NAMES:return CLASS_NAMES[u]
    n=int(v,0)
    if not 0<=n<=255:raise argparse.ArgumentTypeError('classification must fit E8')
    return n

def syntax(v:str)->int:
    k=v.strip().lower()
    if k in SYNTAX_NAMES:return SYNTAX_NAMES[k]
    n=int(v,0)
    if not 0<=n<=255:raise argparse.ArgumentTypeError('security syntax must fit E8')
    return n

def main()->int:
    ap=argparse.ArgumentParser(prog='stanag4607-filter',description='Filter and edit STANAG 4607 while preserving packet/segment validity')
    ap.add_argument('--version',action='version',version=f'stanag4607-filter {__version__}')
    ap.add_argument('input');ap.add_argument('-o','--output',required=True)
    g=ap.add_argument_group('selection filters')
    g.add_argument('--platform-id');g.add_argument('--mission-id',type=int);g.add_argument('--job-id',type=int)
    g.add_argument('--start-time',type=parse_iso8601);g.add_argument('--end-time',type=parse_iso8601)
    g.add_argument('--point',type=parse_latlon,metavar='LAT,LON');g.add_argument('--radius-m',type=float)
    g.add_argument('--upper-left',type=parse_latlon,metavar='LAT,LON');g.add_argument('--lower-right',type=parse_latlon,metavar='LAT,LON')
    g.add_argument('--snr-min',type=float);g.add_argument('--snr-max',type=float)
    g.add_argument('--rdot-min',type=float);g.add_argument('--rdot-max',type=float)
    g.add_argument('--no-empty-dwells',action='store_true')
    e=ap.add_argument_group('editing / output transformation')
    e.add_argument('--set-platform-id');e.add_argument('--set-mission-id',type=int);e.add_argument('--set-mission-plan')
    e.add_argument('--set-nationality');e.add_argument('--set-classification',type=classification)
    e.add_argument('--set-text-classification',help='alias for --set-packet-security-text (Edition B only)')
    e.add_argument('--set-version');e.add_argument('--set-job-id',type=int)
    e.add_argument('--set-security-syntax',type=syntax,metavar='human-readable')
    e.add_argument('--set-packet-security-text')
    e.add_argument('--set-packet-security-file',metavar='FILE',help='read Edition B Packet Security PS2 text from UTF-8 FILE')
    args=ap.parse_args()
    try:
        if args.set_packet_security_file:
            if args.set_packet_security_text is not None or args.set_text_classification is not None:
                raise ValueError('--set-packet-security-file is mutually exclusive with inline Packet Security text options')
            raw=Path(args.set_packet_security_file).read_bytes()
            if not raw: raise ValueError('Packet Security file is empty')
            try: args.set_packet_security_text=raw.decode('utf-8')
            except UnicodeDecodeError as exc: raise ValueError('Packet Security file is not valid UTF-8') from exc
        delattr(args,'set_packet_security_file')
        packets=read_packets(args.input)
        opts=FilterOptions(**{k:v for k,v in vars(args).items() if k not in {'input','output'}})
        data,st=filter_packets(packets,opts)
        Path(args.output).write_bytes(data)
    except (OSError,ValueError) as exc:
        print(f'stanag4607-filter {__version__}',file=sys.stderr);print(f'error: {exc}',file=sys.stderr);return 2
    print(f'Input packets: {st.input_packets}')
    print(f'Output packets: {st.output_packets}')
    print(f'Input dwells: {st.input_dwells}')
    print(f'Output dwells: {st.output_dwells}')
    print(f'Input target reports: {st.input_targets}')
    print(f'Output target reports: {st.output_targets}')
    print(f'Dropped packets (range errors): {st.dropped_range_packets}')
    for warning in st.warnings:print(f'warning: dropped {warning}',file=sys.stderr)
    if st.packet_header_filtered:print(f'Packets removed by header filters: {st.packet_header_filtered}')
    if st.time_filtered_dwells:print(f'Dwells removed by time: {st.time_filtered_dwells}')
    if st.spatial_filtered_targets:print(f'Targets removed by space: {st.spatial_filtered_targets}')
    if st.snr_filtered_targets:print(f'Targets removed by SNR: {st.snr_filtered_targets}')
    if st.rdot_filtered_targets:print(f'Targets removed by RDOT: {st.rdot_filtered_targets}')
    if st.empty_dwells_removed:print(f'Empty dwells removed: {st.empty_dwells_removed}')
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
