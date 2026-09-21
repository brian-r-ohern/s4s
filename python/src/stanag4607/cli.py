# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
import argparse
from collections import Counter
from dataclasses import asdict
from datetime import datetime, timedelta, timezone
import csv
import io
import json
from pathlib import Path
import sys
from typing import Any
from .reader import read_packets
from .dwell import parse_dwell_segment
from .versioning import identify_version, segment_type_name
from . import __version__
from .segments import decode_semantic_segment


def _clean(value: Any) -> Any:
    if isinstance(value, bytes):
        return None
    if isinstance(value, tuple):
        return [_clean(item) for item in value]
    if isinstance(value, list):
        return [_clean(item) for item in value]
    if isinstance(value, dict):
        return {key: _clean(item) for key, item in value.items() if key != "raw"}
    return value


def _supported_dwell(packet: Any) -> bool:
    return identify_version(packet.header.version_id, framing_family=packet.header.framing_family).supported


def _document(path: Path, packets: tuple, *, decode_all: bool = False) -> dict[str, Any]:
    counts = Counter(segment_type_name(p.header.version_id, s.header.segment_type_value, p.header.framing_family) for p in packets for s in p.segments)
    versions = Counter(p.header.version_id for p in packets)
    output_packets = []
    dwell_count = 0
    target_count = 0
    for index, packet in enumerate(packets, 1):
        segments = []
        for segment_index, segment in enumerate(packet.segments, 1):
            entry: dict[str, Any] = {
                "index": segment_index,
                "offset": segment.offset,
                "type": segment.header.segment_type_value,
                "type_name": segment_type_name(packet.header.version_id, segment.header.segment_type_value, packet.header.framing_family),
                "size": segment.header.segment_size,
                "payload_size": len(segment.payload),
            }
            if segment.header.segment_type_value == 2 and _supported_dwell(packet):
                dwell = parse_dwell_segment(segment.payload, version_id=packet.header.version_id, framing_family=packet.header.framing_family)
                decoded = _clean(asdict(dwell))
                entry["dwell"] = decoded
                dwell_count += 1
                target_count += len(dwell.target_reports)
            if decode_all and segment.header.segment_type_value != 2:
                semantic = decode_semantic_segment(segment.header.segment_type_value, segment.payload, version_id=packet.header.version_id, framing_family=packet.header.framing_family)
                if semantic is not None:
                    entry["semantic"] = _clean(asdict(semantic))
            segments.append(entry)
        output_packets.append({
            "index": index,
            "offset": packet.offset,
            "version_id": packet.header.version_id,
            "size": packet.header.packet_size,
            "platform_id": packet.header.platform_id,
            "mission_id": packet.header.mission_id,
            "job_id": packet.header.job_id,
            "framing_family": packet.header.framing_family,
            "header_size": packet.header.header_size,
            "reference_date": packet.header.reference_date,
            "timestamp_ms": packet.header.timestamp_ms,
            "decode_status": "complete" if packet.decode_status.startswith("complete") else packet.decode_status,
            "issues": [],
            "segments": segments,
        })
    return {
        "schema": "stanag4607-dump-v1",
        "file": path.as_posix(),
        "packet_count": len(packets),
        "byte_count": sum(p.header.packet_size for p in packets),
        "versions": dict(sorted(versions.items())),
        "segment_counts": dict(sorted(counts.items())),
        "dwell_count": dwell_count,
        "target_report_count": target_count,
        "packets": output_packets,
    }


def _summary_document(path: Path, packets: tuple, *, decode_all: bool = False) -> dict[str, Any]:
    """Build aggregate dump output without allocating detailed report trees."""
    counts: Counter[str] = Counter()
    versions: Counter[str] = Counter()
    dwell_count = 0
    target_count = 0
    byte_count = 0
    for packet in packets:
        versions[packet.header.version_id] += 1
        byte_count += packet.header.packet_size
        supported_dwell = _supported_dwell(packet)
        for segment in packet.segments:
            counts[segment_type_name(
                packet.header.version_id,
                segment.header.segment_type_value,
                packet.header.framing_family,
            )] += 1
            if segment.header.segment_type_value == 2 and supported_dwell:
                dwell = parse_dwell_segment(
                    segment.payload,
                    version_id=packet.header.version_id,
                    framing_family=packet.header.framing_family,
                )
                dwell_count += 1
                target_count += len(dwell.target_reports)
            elif decode_all:
                # Preserve --decode-all validation/failure behavior while
                # deliberately discarding the detailed semantic report tree.
                decode_semantic_segment(
                    segment.header.segment_type_value,
                    segment.payload,
                    version_id=packet.header.version_id,
                    framing_family=packet.header.framing_family,
                )
    return {
        "schema": "stanag4607-dump-v1",
        "file": path.as_posix(),
        "packet_count": len(packets),
        "byte_count": byte_count,
        "versions": dict(sorted(versions.items())),
        "segment_counts": dict(sorted(counts.items())),
        "dwell_count": dwell_count,
        "target_report_count": target_count,
    }


def _legacy_mission_date(payload: bytes) -> tuple[int, int, int] | None:
    # Legacy M1-M4 occupy 35 bytes; M5/M6/M7 are year/month/day.
    if len(payload) < 39:
        return None
    year = int.from_bytes(payload[35:37], "big")
    month = payload[37]
    day = payload[38]
    try:
        datetime(year, month, day, tzinfo=timezone.utc)
    except ValueError:
        return None
    return year, month, day


def _normalize_lon(value: float) -> float:
    return value - 360.0 if value >= 180.0 else value


def _csv_summary(path: Path, packets: tuple) -> str:
    segment_types: Counter[int] = Counter()
    mission_dates: dict[tuple[str, int], tuple[int, int, int]] = {}
    timestamps: list[datetime] = []
    lats: list[float] = []
    lons: list[float] = []
    snr: list[float] = []
    rdot: list[float] = []
    xrng: list[float] = []
    dwell_count = 0
    target_count = 0

    for packet in packets:
        key = (packet.header.platform_id, packet.header.mission_id)
        packet_date: tuple[int, int, int] | None = None
        if packet.header.reference_date:
            try:
                dt = datetime.strptime(packet.header.reference_date, "%Y-%m-%d")
                packet_date = (dt.year, dt.month, dt.day)
            except ValueError:
                pass
        for segment in packet.segments:
            segment_types[segment.header.segment_type_value] += 1
            if segment.header.segment_type_value == 1 and packet.header.framing_family == "legacy":
                found = _legacy_mission_date(segment.payload)
                if found:
                    mission_dates[key] = found
                    packet_date = found
            if segment.header.segment_type_value != 2 or not _supported_dwell(packet):
                continue
            dwell = parse_dwell_segment(segment.payload, version_id=packet.header.version_id, framing_family=packet.header.framing_family)
            dwell_count += 1
            target_count += len(dwell.target_reports)
            date = packet_date or mission_dates.get(key)
            time_ms = dwell.dwell_time_ms if dwell.dwell_time_ms is not None else packet.header.timestamp_ms
            if date is not None and time_ms is not None:
                base = datetime(*date, tzinfo=timezone.utc)
                timestamps.append(base + timedelta(milliseconds=time_ms))
            for target in dwell.target_reports:
                if target.latitude_deg is not None:
                    lats.append(target.latitude_deg)
                if target.longitude_deg is not None:
                    lons.append(_normalize_lon(target.longitude_deg))
                if target.snr_db is not None:
                    snr.append(target.snr_db)
                if target.line_of_sight_velocity_mps is not None:
                    rdot.append(target.line_of_sight_velocity_mps)
                if target.cross_range_uncertainty_m is not None:
                    xrng.append(target.cross_range_uncertainty_m / 10.0)

    def minmaxavg(values: list[float]) -> tuple[str, str, str]:
        if not values:
            return "", "", ""
        return f"{min(values):.3f}", f"{max(values):.3f}", f"{sum(values)/len(values):.3f}"

    start = min(timestamps) if timestamps else None
    end = max(timestamps) if timestamps else None
    length_hours = (end - start).total_seconds() / 3600.0 if start and end else None
    min_snr, max_snr, avg_snr = minmaxavg(snr)
    min_rdot, max_rdot, avg_rdot = minmaxavg(rdot)
    min_xrng = f"{min(xrng):.3f}" if xrng else ""
    max_xrng = f"{max(xrng):.3f}" if xrng else ""

    headers = [
        "filename", "start-time", "end-time", "length-hours", "min-lat", "max-lat", "min-lon", "max-lon",
        "total-dwells", "total-gmti", "minSnr", "maxSnr", "avgSnr", "minRdot", "maxRdot", "avgRdot",
        "minXrngErr", "maxXrngErr", "packetCount",
    ] + ["segmentType:count"] * len(segment_types)
    row: list[Any] = [
        path.name,
        start.strftime("%m/%d/%Y %H:%MZ") if start else "",
        end.strftime("%m/%d/%Y %H:%MZ") if end else "",
        f"{length_hours:.2f}" if length_hours is not None else "",
        f"{min(lats):.2f}" if lats else "",
        f"{max(lats):.2f}" if lats else "",
        f"{min(lons):.2f}" if lons else "",
        f"{max(lons):.2f}" if lons else "",
        dwell_count, target_count, min_snr, max_snr, avg_snr, min_rdot, max_rdot, avg_rdot, min_xrng, max_xrng,
        len(packets),
    ] + [f"{stype}:{segment_types[stype]}" for stype in sorted(segment_types)]
    buf = io.StringIO(newline="")
    writer = csv.writer(buf, lineterminator="\n")
    writer.writerow(headers)
    writer.writerow(row)
    return buf.getvalue()



def _mask_hex(mask: int) -> str:
    return f"0x{mask:016X}"


def _print_dwell_mask_summary(paths: list[Path], fmt: str, *, recover: bool = False) -> int:
    dwell_counts: Counter[int] = Counter()
    file_counts: Counter[int] = Counter()
    files_analyzed = files_with_dwells = files_without_dwells = files_failed = total_dwells = 0
    for path in paths:
        try:
            packets = read_packets(path, recovery="sync" if recover else "strict")
            files_analyzed += 1
            masks_in_file: set[int] = set()
            file_dwells = 0
            for packet in packets:
                if not _supported_dwell(packet):
                    continue
                for segment in packet.segments:
                    if segment.header.segment_type_value != 2:
                        continue
                    # Lightweight mask-only extraction: the mask is the first
                    # eight bytes of every Dwell payload. Do not run unrelated
                    # semantic Dwell validation in --dwell-masks mode.
                    if len(segment.payload) < 8:
                        raise ValueError("truncated Dwell existence mask")
                    mask = int.from_bytes(segment.payload[:8], "big", signed=False)
                    dwell_counts[mask] += 1
                    masks_in_file.add(mask)
                    file_dwells += 1
                    total_dwells += 1
            if file_dwells:
                files_with_dwells += 1
                file_counts.update(masks_in_file)
            else:
                files_without_dwells += 1
        except (OSError, ValueError, EOFError) as error:
            files_failed += 1
            print(f"stanag4607-dump {__version__}: {path}: {error}", file=sys.stderr)

    rows = sorted(dwell_counts, key=lambda mask: (-dwell_counts[mask], mask))
    if fmt == "csv":
        out = csv.writer(sys.stdout, lineterminator="\n")
        out.writerow(("mask","dwells","percent_of_dwells","files","percent_of_files_with_dwells","files_analyzed","files_with_dwells","files_without_dwells","files_failed","total_dwells","distinct_masks"))
        for mask in rows:
            out.writerow((_mask_hex(mask), dwell_counts[mask], f"{100*dwell_counts[mask]/total_dwells if total_dwells else 0:.6f}", file_counts[mask], f"{100*file_counts[mask]/files_with_dwells if files_with_dwells else 0:.6f}", files_analyzed, files_with_dwells, files_without_dwells, files_failed, total_dwells, len(rows)))
    elif fmt == "json":
        document = {
            "schema": "stanag4607-dwell-mask-summary-v1",
            "files_analyzed": files_analyzed,
            "files_with_dwells": files_with_dwells,
            "files_without_dwells": files_without_dwells,
            "files_failed": files_failed,
            "total_dwells": total_dwells,
            "distinct_masks": len(rows),
            "masks": [
                {"mask": _mask_hex(mask), "dwells": dwell_counts[mask], "percent_of_dwells": 100*dwell_counts[mask]/total_dwells if total_dwells else 0.0, "files": file_counts[mask], "percent_of_files_with_dwells": 100*file_counts[mask]/files_with_dwells if files_with_dwells else 0.0}
                for mask in rows
            ],
        }
        print(json.dumps(document, sort_keys=True))
    else:
        print("Dwell Existence Mask Distribution")
        print(f"Files analyzed: {files_analyzed}")
        print(f"Files with dwells: {files_with_dwells}")
        print(f"Files without dwells: {files_without_dwells}")
        print(f"Files failed: {files_failed}")
        print(f"Dwells: {total_dwells}")
        print(f"Distinct masks: {len(rows)}")
        print(f"{'Mask':20} {'Dwells':>10} {'% Dwells':>10} {'Files':>7} {'% Files-with-Dwells':>20}")
        for mask in rows:
            dp = 100*dwell_counts[mask]/total_dwells if total_dwells else 0.0
            fp = 100*file_counts[mask]/files_with_dwells if files_with_dwells else 0.0
            print(f"{_mask_hex(mask):20} {dwell_counts[mask]:10d} {dp:10.3f} {file_counts[mask]:7d} {fp:20.3f}")
    return 1 if files_failed else 0

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(usage="stanag4607-dump [options] FILE [FILE ...]", description=f"STANAG 4607 Toolkit {__version__}: inspect packet, segment, Dwell, and Target Report data", formatter_class=argparse.RawDescriptionHelpFormatter, epilog="""Examples:
  stanag4607-dump --summary sample.4607
  stanag4607-dump --summary "*.4607"
  stanag4607-dump --dwell-masks --format csv "../samples/*.4607"
  stanag4607-dump --format csv "../samples/*.4607"

Quoted wildcard patterns are expanded by the application for consistent behavior across platforms.
""")
    parser.add_argument("--version", action="version", version=f"stanag4607-dump {__version__}")
    parser.add_argument("file", type=Path, nargs="+")
    parser.add_argument("--summary", action="store_true", help="show counts only")
    parser.add_argument("--dwell-masks", "--dwell-mask-summary", dest="dwell_masks", action="store_true", help="aggregate Dwell Existence Mask frequency and file prevalence across all selected files")
    parser.add_argument("--decode-dwells", action="store_true", help="decode Dwell and Target Report fields in text output")
    parser.add_argument("--decode-all", action="store_true", help="include all implemented semantic segment decoders in JSON output")
    parser.add_argument("--format", choices=("text", "json", "csv"), default="text")
    parser.add_argument("--pretty", action="store_true", help="indent JSON output")
    parser.add_argument("--recover", action="store_true", help="for Edition B-family streams, resynchronize on NATO4607 after framing errors")
    args = parser.parse_args(argv)
    # Expand wildcard patterns ourselves so behavior is consistent on shells that do not glob.
    import glob as _glob
    expanded: list[Path] = []
    for item in args.file:
        text = str(item)
        if any(ch in text for ch in "*?["):
            matches = [Path(x) for x in sorted(_glob.glob(text))]
            if not matches:
                print(f"stanag4607-dump {__version__}\nerror: no files matched pattern: {text}", file=sys.stderr)
                return 2
            expanded.extend(matches)
        else:
            expanded.append(item)
    if args.dwell_masks:
        return _print_dwell_mask_summary(expanded, args.format, recover=args.recover)
    if len(expanded) > 1:
        base: list[str] = []
        if args.summary: base.append("--summary")
        if args.decode_dwells: base.append("--decode-dwells")
        if args.decode_all: base.append("--decode-all")
        if args.format != "text": base += ["--format", args.format]
        if args.pretty: base.append("--pretty")
        if args.recover: base.append("--recover")
        rc = 0
        for index, item in enumerate(expanded):
            if index and args.format == "text": print()
            rc = max(rc, main(base + [str(item)]))
        return rc
    args.file = expanded[0]
    try:
        packets = read_packets(args.file, recovery="sync" if args.recover else "strict")
    except FileNotFoundError:
        print(f"stanag4607-dump {__version__}\nerror: input file not found: {args.file}", file=sys.stderr)
        return 2
    except PermissionError:
        print(f"stanag4607-dump {__version__}\nerror: permission denied: {args.file}", file=sys.stderr)
        return 2
    except OSError as error:
        print(f"stanag4607-dump {__version__}\nerror: unable to read {args.file}: {error}", file=sys.stderr)
        return 2
    except (ValueError, EOFError) as error:
        print(f"stanag4607-dump {__version__}\nerror: {error}", file=sys.stderr)
        return 1

    if args.format == "csv":
        try:
            print(_csv_summary(args.file, packets), end="")
        except (ValueError, EOFError) as error:
            print(f"stanag4607-dump {__version__}\nerror: {error}", file=sys.stderr)
            return 1
        return 0

    document = _summary_document(args.file, packets, decode_all=args.decode_all) if args.summary else _document(args.file, packets, decode_all=args.decode_all)
    if args.format == "json":
        print(json.dumps(document, indent=2 if args.pretty else None, sort_keys=True, allow_nan=False))
        return 0
    print(f"File: {args.file}")
    print(f"Packets: {document['packet_count']}")
    _platforms = Counter(p.header.platform_id for p in packets)
    print(f"Platforms: {len(_platforms)}")
    for platform, count in sorted(_platforms.items()):
        print(f"  {platform or '<blank>'}: {count} packet{'' if count == 1 else 's'}")
    print("Versions:" + "".join(f" {k or '<blank>'}={v}" for k,v in document["versions"].items()))
    print(f"Bytes: {document['byte_count']}")
    print("Segments:" + "".join(f" {k}={v}" for k,v in document["segment_counts"].items()))
    print("Security:")
    _cn={1:"TOP SECRET",2:"SECRET",3:"CONFIDENTIAL",4:"RESTRICTED",5:"UNCLASSIFIED"}
    security=Counter((p.header.security_classification_value,p.header.security_classification_system,p.header.security_code_value) for p in packets)
    for (cl,system,code),count in sorted(security.items()):
        print(f"  {_cn.get(cl, 'UNKNOWN')} ({cl}), system={system or '<blank>'}, code=0x{code:04x}: {count} packets")
    _ein={0:"Operation - Real",1:"Operation - Simulated",2:"Operation - Synthesized",128:"Exercise - Real",129:"Exercise - Simulated",130:"Exercise - Synthesized"}
    exercise=Counter(p.header.exercise_indicator_value for p in packets)
    print("Exercise Indicator:")
    for value,count in sorted(exercise.items()):
        print(f"  {_ein.get(value, 'Unknown')} ({value}, 0x{value:02x}): {count} packets")
    print(f"Dwells: {document['dwell_count']}")
    print(f"Target reports: {document['target_report_count']}")
    if not args.summary:
        for packet in document["packets"]:
            print(f"\nPacket {packet['index']} @ {packet['offset']}: version={packet['version_id']!r} size={packet['size']} platform={packet['platform_id']!r} mission={packet['mission_id']} job={packet['job_id']}")
            for segment in packet["segments"]:
                print(f"  Segment {segment['index']}: type={segment['type']} ({segment['type_name']}) size={segment['size']} payload={segment['payload_size']} offset={segment['offset']}")
                if args.decode_dwells and "dwell" in segment:
                    d = segment["dwell"]
                    print(f"    Dwell: mask=0x{d['existence_mask']:016x} revisit={d['revisit_index']} dwell={d['dwell_index']} last={d['last_dwell_of_revisit']} time_ms={d['dwell_time_ms']} targets={len(d['target_reports'])}")
                    for target_index, target in enumerate(d["target_reports"], 1):
                        print(f"      Target {target_index}: index={target['mti_report_index']} lat={target['latitude_deg']} lon={target['longitude_deg']} height_m={target['geodetic_height_m']} los_mps={target['line_of_sight_velocity_mps']} snr_db={target['snr_db']} truth={target['truth_tag_application']}:{target['truth_tag_entity']} rcs_dbsm={target['radar_cross_section_dbsm']}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
