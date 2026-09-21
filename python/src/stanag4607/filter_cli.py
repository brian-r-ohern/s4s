#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Filter and edit STANAG 4607 data."""
from __future__ import annotations
import argparse,json,sys
from io import BytesIO
from pathlib import Path
from . import __version__
from .reader import read_packets
from .filtering import FilterOptions,filter_packets,parse_iso8601,parse_latlon
from .geojson import feature_collection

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
    ap=argparse.ArgumentParser(prog='stanag4607-filter',description='Filter/edit STANAG 4607 while preserving packet/segment validity',formatter_class=argparse.RawDescriptionHelpFormatter,epilog='''Behavior:
  All active selection criteria are ANDed. Target-level filters rebuild affected
  Dwells, update Target Report Count, Segment Size, and Packet Size.
  Legacy 1x/2x/3x/4x -> Edition B 5x is supported. Edition B -> legacy uses
  the separate conservative C++ down-conversion application.

Examples:
  stanag4607-filter input.4607 -o out.4607 --snr-min 12 --no-empty-dwells
  stanag4607-filter input.4607 -o area.4607 --point 36.92,-76.02 --radius-m 5000
  stanag4607-filter input.4607 -o edb.4607 --set-version 50
  stanag4607-filter input.4607 -o interval.geojson --output-format geojson --start-time 2026-08-20T12:00:00Z --end-time 2026-08-20T12:15:00Z
''')
    ap.add_argument('--version',action='version',version=f'stanag4607-filter {__version__}')
    ap.add_argument('input');ap.add_argument('-o','--output',required=True)
    ap.add_argument('--output-format',choices=('stanag4607','geojson'),default='stanag4607',help='output representation (default: stanag4607)')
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
        opts=FilterOptions(**{k:v for k,v in vars(args).items() if k not in {'input','output','output_format'}})
        data,st=filter_packets(packets,opts)
        if args.output_format=='geojson':
            filtered=read_packets(BytesIO(data))
            obj,gst=feature_collection(filtered,args.input,args.start_time,args.end_time)
            Path(args.output).write_text(json.dumps(obj,ensure_ascii=False,separators=(',',':'))+'\n',encoding='utf-8')
        else:
            Path(args.output).write_bytes(data);gst=None
    except (OSError,ValueError) as exc:
        print(f'stanag4607-filter {__version__}',file=sys.stderr);print(f'error: {exc}',file=sys.stderr);return 2
    print(f'Input packets: {st.input_packets}')
    print(f'Output packets: {st.output_packets}')
    print(f'Input dwells: {st.input_dwells}')
    print(f'Output dwells: {st.output_dwells}')
    print(f'Input target reports: {st.input_targets}')
    print(f'Output target reports: {st.output_targets}')
    print(f'Dropped packets (range errors): {st.dropped_range_packets}')
    if args.set_version and args.set_version.startswith('5'):
        print('Edition B timestamp provenance: '
              f'dwell={st.timestamp_from_dwell} test-status={st.timestamp_from_test_status} '
              f'platform-location={st.timestamp_from_platform_location} '
              f'inherited-context={st.timestamp_inherited_context} '
              f'unresolved-default={st.timestamp_unresolved_default} '
              f'conflicts={st.timestamp_conflicting_segments}')
    for warning in st.warnings:print(f'warning: dropped {warning}',file=sys.stderr)
    if st.packet_header_filtered:print(f'Packets removed by header filters: {st.packet_header_filtered}')
    if st.time_filtered_dwells:print(f'Dwells removed by time: {st.time_filtered_dwells}')
    if st.spatial_filtered_targets:print(f'Targets removed by space: {st.spatial_filtered_targets}')
    if st.snr_filtered_targets:print(f'Targets removed by SNR: {st.snr_filtered_targets}')
    if st.rdot_filtered_targets:print(f'Targets removed by RDOT: {st.rdot_filtered_targets}')
    if st.empty_dwells_removed:print(f'Empty dwells removed: {st.empty_dwells_removed}')
    if gst:
        print(f"GeoJSON jobs: {gst['jobs']}")
        print(f"GeoJSON NAV tracks: {gst['nav_tracks']}")
        print(f"GeoJSON NAV points: {gst['nav_points']}")
        print(f"GeoJSON Dwells: {gst['dwells']}")
        print(f"GeoJSON detections: {gst['detections']}")
        print(f"Features omitted (missing geometry): {gst['omitted_missing_geometry']}")
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
