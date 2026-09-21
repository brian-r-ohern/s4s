# Filter / Editor — v0.15.5

v0.15.5 makes the filter/editor available in all three toolkit languages. The three implementations are intended to apply the same selection/edit semantics and to emit byte-identical canonical output for supported operations.

## Commands

Python:

```bash
PYTHONPATH=python/src python -m stanag4607.filter_cli INPUT.4607 -o OUTPUT.4607 [options]
```

C++:

```bash
stanag4607-filter INPUT.4607 -o OUTPUT.4607 [options]
```

Java:

```bash
java -jar stanag4607-filter-0.15.5.jar INPUT.4607 -o OUTPUT.4607 [options]
```

## Supported filters

- `--platform-id`
- `--mission-id`
- `--job-id`
- `--start-time`
- `--end-time`
- `--point LAT,LON --radius-m METERS`
- `--upper-left LAT,LON --lower-right LAT,LON`
- `--snr-min`
- `--snr-max`
- `--rdot-min`
- `--rdot-max`
- `--no-empty-dwells`

All active filters are ANDed.

Packet Header filters operate at packet level. SNR, RDOT and geographic filters operate on individual Target Reports. Time filters operate on Dwells.

## Dwell reconstruction

Target-level filtering is not implemented by deleting arbitrary bytes. Each affected Dwell is decoded, its Target Reports are evaluated, and a new Dwell is serialized from the surviving reports.

The writer therefore:

1. updates the Dwell Target Report Count;
2. preserves the Dwell existence mask;
3. serializes only surviving Target Reports;
4. recalculates the Dwell Segment Size; and
5. recalculates the containing Packet Size.

Without `--no-empty-dwells`, a Dwell whose targets are all rejected is retained as a zero-target Dwell. With `--no-empty-dwells`, both originally-empty and newly-empty Dwells are omitted.

A packet whose Dwells are all removed by an active Dwell/target filter is omitted. Metadata-only Mission/Job packets are retained so the filtered stream still contains interpretation context.

A Target Report lacking a field required by an active target filter does not satisfy that filter. For example, a target with no SNR value is rejected when `--snr-min` or `--snr-max` is active.

## Geographic filters

Point/radius uses target latitude/longitude and a haversine distance on a spherical Earth (mean radius 6371008.8 m).

Rectangle filtering uses inclusive upper-left/lower-right latitude/longitude bounds and supports anti-meridian-crossing rectangles.

When full target coordinates are not transmitted, the filter attempts to recover location from delta latitude/longitude, Dwell scale factors, and the Dwell Area Center. If no target position can be recovered while a spatial filter is active, that target is rejected.

## Time filtering

Times are ISO-8601 UTC. For legacy Editions 1 through A, the filter combines the Mission reference date with Dwell Time. For Edition B, packet-header reference date/time is the packet context, with Dwell Time taking precedence when present.

Both start and end bounds are inclusive.

## Supported edits

- `--set-platform-id`
- `--set-mission-id`
- `--set-mission-plan`
- `--set-nationality`
- `--set-classification`
- `--set-job-id`
- `--set-version`
- `--set-text-classification`
- `--set-security-syntax`
- `--set-packet-security-text`

`--set-text-classification` is an alias for Packet Security text.

## Packet Security

For Edition B output, Packet Security text causes P7 bit `0x8000` to be set and a type-103 Packet Security Segment to be emitted. PS2 is UTF-8 and must be 1 to 2048 encoded bytes.

For `--set-security-syntax human-readable`, the Python/C++/Java tools select US Human-Readable for a `US` classification system and Nation-Specified Human-Readable otherwise.

The toolkit validates structure and encoding. It does not certify user-supplied marking text against an external security-marking policy.

## Cross-language parity

The release validation exercises all three filters against controlled data. `--no-empty-dwells`, SNR, RDOT, point/radius, and Edition-B up-conversion produced byte-identical output across Python, C++, and Java for the exercised fixtures.


## Mission reference-date pre-scan (v0.15)

Before filtering or legacy -> Edition B conversion, all three implementations scan the complete input and collect valid legacy Mission reference dates keyed by `(Platform ID, Mission ID)`. Conversion therefore does not depend on a Mission Segment appearing before the packets that need that date. Packet-order dependence in v0.14.0 was a bug and is fixed in v0.15.5.


### v0.15.5 Packet Security file input

Use `--set-packet-security-file FILE` to read PS2 content from a UTF-8 file. This is recommended for STANAG 4774 XML and avoids shell quoting problems. It is mutually exclusive with `--set-packet-security-text` and `--set-text-classification`. Empty, unreadable, or invalid UTF-8 files are rejected. Example:

```bash
stanag4607-filter input.4607 -o edb.4607 --set-version 50 --set-security-syntax stanag-4774 --set-packet-security-file nato-label.xml
```


## v0.15.5 bounded-field error policy

When canonical serialization encounters a numeric value that cannot be represented in the target wire field, the filter/editor now rejects only that packet, emits a warning identifying the packet and (where available) the exact field/value/range, and continues processing the remaining packets. The final summary includes `Dropped packets (range errors)`. This policy is deliberately limited to numeric range/width errors; missing Edition B reference dates, unsupported HRR conversion, malformed input, and other semantic conversion failures remain fatal or explicit unsupported cases.

For example, a Target Wrap Velocity that encodes above U16 may be reported as `target[3].wrap_velocity_mps value=70000 out of range for U16 (0..65535)`. The source semantic value itself is not silently clamped or remapped.
