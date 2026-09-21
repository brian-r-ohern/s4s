# Filter / Editor — v0.14.0

`stanag4607-filter` is a controlled STANAG 4607 selection and rewrite tool. It combines packet-level filtering, Dwell/Target Report filtering, controlled metadata editing, same-family version rewriting, and Edition B Packet Security text insertion/replacement.

Run it from the repository with:

```bash
PYTHONPATH=python/src python tools/stanag4607_filter.py INPUT.4607 -o OUTPUT.4607 [options]
```

After installing the Python package, the equivalent entry point is:

```bash
stanag4607-filter INPUT.4607 -o OUTPUT.4607 [options]
```

`tools/CGMTI_filter.py` is provided as an alias.

## Selection options

| Option | Level | Behavior |
|---|---|---|
| `--platform-id ID` | Packet | Keep packets whose Packet Header Platform ID exactly matches `ID`. |
| `--mission-id N` | Packet | Keep packets whose Packet Header Mission ID equals `N`. |
| `--job-id N` | Packet | Keep packets whose Packet Header Job ID equals `N`. |
| `--start-time TIME` | Dwell | Keep Dwells at or after `TIME`. |
| `--end-time TIME` | Dwell | Keep Dwells at or before `TIME`. |
| `--point LAT,LON --radius-m M` | Target Report | Keep targets within `M` meters of the point. |
| `--upper-left LAT,LON --lower-right LAT,LON` | Target Report | Keep targets inside the inclusive geographic rectangle. |
| `--snr-min X` / `--snr-max X` | Target Report | Keep targets whose decoded SNR is within the requested limits. |
| `--rdot-min X` / `--rdot-max X` | Target Report | Keep targets whose decoded line-of-sight/range-rate value is within the requested limits. |
| `--no-empty-dwells` | Dwell | Remove Dwells with zero surviving Target Reports, including Dwells that were already empty. |

All active selection filters are **ANDed**.

## Dwell and Target Report filtering logic

Dwell filtering is semantic rather than a byte-range delete. For each decodable Dwell Segment, the filter:

1. decodes the Dwell existence mask and Dwell fields;
2. decodes the repeated Target Reports;
3. determines the Dwell time when a time filter is active;
4. evaluates each Target Report against SNR, RDOT/range-rate, and spatial criteria;
5. builds a new list containing only surviving Target Reports;
6. sets the Dwell Target Report Count to the number of surviving reports;
7. serializes the Dwell with the existence-mask-aware writer;
8. recalculates the Dwell Segment Size; and
9. recalculates the containing Packet Size when the packet is written.

The resulting stream therefore does not retain stale target counts or declared sizes after filtering.

### Empty Dwell behavior

Without `--no-empty-dwells`, a Dwell that becomes empty after target filtering is retained with Target Report Count = 0. This preserves Dwell-level sensor and coverage information.

With `--no-empty-dwells`, the filter removes both Dwells that originally contained zero Target Reports and Dwells whose targets were all rejected by active filters.

If a packet originally contained one or more Dwells and none survive an active target filter, time filter, or `--no-empty-dwells`, that packet is omitted. Metadata-only packets such as Mission or Job Definition packets are retained so the filtered output keeps useful interpretation context.

### Undecodable/non-profile Dwells

If no semantic Dwell/time/target filtering is requested, an undecodable Dwell is preserved verbatim. If a target filter, time filter, or `--no-empty-dwells` requires semantic access, an undecodable Dwell cannot prove that it satisfies the criterion and is not emitted.

## Time filtering

Times are ISO-8601. A trailing `Z` is accepted; a time without an explicit zone is interpreted as UTC.

For legacy 1x/2x/3x/4x data, the filter learns the Mission reference date and associates it with `(Platform ID, Mission ID)`. Dwell time is then:

```text
Mission reference date + Dwell Time milliseconds
```

Mission dates are learned even from packets later rejected by header filters so subsequent Dwells can still be timed.

For Edition B, the packet-header reference date supplies the date. Dwell Time is used when present; otherwise the packet-header timestamp is used:

```text
reference date + (Dwell Time if present, otherwise packet timestamp)
```

`--start-time` and `--end-time` are inclusive. If a time filter is active and a Dwell absolute time cannot be determined, that Dwell is rejected.

## Spatial filtering

Spatial filters operate on **Target Report locations**. A target position is obtained from full latitude/longitude when present; otherwise reduced-bandwidth coordinates are reconstructed using the target delta values, Dwell scale factors, and Dwell Area Center.

If a spatial filter is active and target location cannot be recovered, the target is rejected.

### Point/radius

```bash
--point LAT,LON --radius-m METERS
```

Both options are required together. Distance uses the haversine formula with mean Earth radius 6371008.8 m.

### Rectangle

```bash
--upper-left LAT,LON --lower-right LAT,LON
```

Both corners are required. Bounds are inclusive, and anti-meridian-crossing rectangles are supported.

Point/radius and rectangle filtering are mutually exclusive. KML and ESRI Shapefile filtering are not part of v0.14.0.

## SNR and RDOT/range-rate filtering

The filters apply to decoded Target Report values:

```bash
--snr-min X
--snr-max X
--rdot-min X
--rdot-max X
```

Limits are inclusive. A Target Report missing a field required by an active filter is rejected. `RDOT` is represented by the canonical model as decoded line-of-sight/radial velocity in meters per second.

## Controlled editing

| Option | Effect |
|---|---|
| `--set-platform-id ID` | Change Packet Header Platform ID. |
| `--set-mission-id N` | Change Packet Header Mission ID. |
| `--set-mission-plan TEXT` | Change Mission Plan in decodable Mission Segments. |
| `--set-nationality XX` | Change Packet Header Nationality. |
| `--set-classification VALUE` | Change Packet Header classification/marking enumeration. Named values and numeric E8 values are accepted. |
| `--set-job-id N` | Change Packet Header Job ID and Job Definition Job ID where present. |
| `--set-version VV` | Rewrite to another supported Version ID within the same framing family. |
| `--set-packet-security-text TEXT` | Insert or replace Edition B Packet Security text. |
| `--set-text-classification TEXT` | Alias for `--set-packet-security-text`. |
| `--set-security-syntax VALUE` | Set Edition B Packet Security Syntax (PS1). |

Selection and editing can be combined in one pass.

Unknown/non-edited segments are preserved verbatim whenever semantic reconstruction is not required.

## Version conversion

`--set-version` incorporates the converter into the filter/editor pipeline.

Supported policy:

```text
legacy 1x/2x/3x/4x -> legacy 1x/2x/3x/4x
Edition B 5x        -> Edition B 5x
```

Cross-family legacy <-> Edition B conversion is intentionally rejected because Edition B changes framing, time context, field widths, Job Definition presence rules, and segment semantics.

Conceptual pipeline:

```text
read -> select/filter -> edit -> same-family version rewrite -> write
```

## Edition B Packet Security

Example:

```bash
PYTHONPATH=python/src python tools/stanag4607_filter.py edb.4607   -o marked.4607   --set-security-syntax human-readable   --set-packet-security-text "UNCLASSIFIED//TEST"
```

When Packet Security text is requested, the filter sets P7 bit `0x8000`, replaces an existing Packet Security Segment or appends one if absent, encodes PS2 as UTF-8, enforces the 1..2048 encoded-byte limit, and recalculates segment/packet sizes.

`--set-security-syntax human-readable` selects PS1=2 for classification system `US`, otherwise PS1=3.

Explicit syntax values are also accepted:

```text
stanag4774 / stanag-4774  -> 0
ism.xml                   -> 1
us-human-readable         -> 2
nation-human-readable     -> 3
0 / 1 / 2 / 3             -> same numeric value
```

The tool enforces the structural relationship between P7 and the Packet Security Segment. It does not certify arbitrary user-supplied marking text against an external marking-policy standard.

## Validation and error handling

The CLI rejects inconsistent requests such as unmatched point/radius options, incomplete rectangle corners, mutually exclusive spatial modes, start time after end time, both Packet Security text aliases at once, Packet Security text on legacy output, cross-family conversion, and PS2 text outside 1..2048 UTF-8 bytes.

After a successful operation it prints input/output packet, Dwell, and Target Report counts plus removal counts for active filters. These counters are intended to make transformations auditable.

Recommended validation:

```bash
./build/cpp/stanag4607-dump --summary input.4607
./build/cpp/stanag4607-dump --summary filtered.4607
```

The filter directly exercises the writer invariants established in v0.12: declared packet/segment sizes, Dwell target counts, existence-mask-aware serialization, and valid packet reconstruction.
