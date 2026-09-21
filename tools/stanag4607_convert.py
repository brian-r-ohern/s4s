#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Convert STANAG 4607 versions.

This tool supports legacy-family conversion and a one-way semantic up-conversion
from legacy 1x/2x/3x/4x packets to Edition B (5x). Edition B down-conversion
is deliberately deferred until its loss/translation policy has been evaluated.
"""
from __future__ import annotations
import argparse, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT/'python'/'src'))
from stanag4607.reader import read_packets
from stanag4607.writer import legacy_convert_packet
from stanag4607.filtering import FilterOptions, filter_packets

def main()->int:
    ap=argparse.ArgumentParser(prog='stanag4607-convert',description='Convert STANAG 4607 editions/versions',formatter_class=argparse.RawDescriptionHelpFormatter,epilog='''Version policy:
  Legacy 1x/2x/3x/4x conversions are supported.
  Legacy -> Edition B 5x is supported.
  Edition B -> legacy uses the separate conservative C++ down-converter.

Examples:
  stanag4607-convert input.4607 --to 30 -o output.4607
  stanag4607-convert input.4607 --to 50 -o edition-b.4607
''')
    ap.add_argument('--version',action='version',version='stanag4607-convert 1.0.0'); ap.add_argument('input',help='input STANAG 4607 file'); ap.add_argument('-o','--output',required=True,help='output STANAG 4607 file'); ap.add_argument('--to',required=True,dest='target',metavar='VV',help='target two-character Version ID')
    args=ap.parse_args(); packets=read_packets(args.input); versions={p.header.version_id for p in packets}
    try:
        if args.target.startswith('5'):
            if any(p.header.framing_family=='edition-b' for p in packets):
                data,_=filter_packets(packets,FilterOptions(set_version=args.target))
                fidelity='Edition B rewrite; semantic fields regenerated where required'
            else:
                data,_=filter_packets(packets,FilterOptions(set_version=args.target))
                fidelity='ONE-WAY UP-CONVERSION to Edition B; semantic Dwell/Mission/Job Definition transforms applied'
        else:
            if any(p.header.framing_family!='legacy' for p in packets):
                print('conversion status: UNREPRESENTABLE',file=sys.stderr)
                print('reason: use stanag4607-downconvert for conservative Edition-B-to-V40 conversion',file=sys.stderr)
                return 3
            data=b''.join(legacy_convert_packet(p,args.target) for p in packets)
            fidelity='EXACT for payloads; packet Version ID rewritten'
    except ValueError as exc:
        print('conversion status: UNREPRESENTABLE',file=sys.stderr);print(f'reason: {exc}',file=sys.stderr);return 3
    Path(args.output).write_bytes(data)
    print(f'Converted packets: {len(packets)}')
    print(f'Source versions: {", ".join(sorted(versions))}')
    print(f'Target version: {args.target}')
    print(f'Conversion fidelity: {fidelity}')
    print('Edition B down-conversion: separate stanag4607-downconvert application')
    return 0
if __name__=='__main__':raise SystemExit(main())
#!/usr/bin/env python3
