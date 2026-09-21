# C++ filter context-aware time ordering — V1 RC correction

## Major defect correction

The earlier V1 RC implementation sorted every reliably timestamped packet in one global set while leaving untimestamped Mission, Job Definition, Free Text, and other metadata packets in their original ordinal slots. In a mixed-mission or multiple-platform file, that algorithm could place a Dwell or Platform Location packet from one context into a timed slot surrounded by another context's Mission and Job metadata.

This was a major functional defect. The corrected implementation never exchanges timed packets across resolved contexts.

## Explicit operation

Time sorting is disabled by default and must be requested:

```text
stanag4607-filter in.4607 -o sorted.4607 --time-sort
```

All conversion, filtering, editing, packetization, and GeoJSON operations preserve source packet order unless `--time-sort` is also specified. For example, `--set-version 40` performs only the requested conversion.

`--no-time-sort` remains available as an explicit statement of the default behavior.

A command with only an input and output has no requested operation:

```text
stanag4607-filter in.4607 -o out.4607
```

It reports `nothing to do`, returns success, and does not create `out.4607`.

## Context boundary

A sortable context is identified by:

- framing family;
- Platform ID;
- Mission ID;
- Job ID; and
- resolved reference-date epoch.

Timed packets can exchange positions only with timed packets in the same context. Untimestamped packets retain their original ordinal positions. Consequently, existing Mission and Job Definition packets remain aligned with their Platform Location and Dwell sequence, and one platform's data cannot be inserted into another platform's contextual sequence.

Packets remain atomic. Sorting does not create, duplicate, split, or move individual segments independently of their containing packet.

## Legacy Editions 1–4 and Edition A

The reference date is derived from the applicable Mission Segment for the matching Platform ID and Mission ID. Mission occurrences are tracked as stream epochs. Reuse of the same Platform/Mission identifiers with a different Mission reference date does not cause the later date to be applied globally to earlier packets.

Within a resolved context, ordering recognizes:

- Dwell Time;
- Test/Status Dwell Time; and
- Platform Location Time.

The implementation does not invent a date. A packet without an unambiguous Mission reference date or recognized time remains untimestamped and is not moved.

## Edition B combined time sources

Edition B provides a reference date and timestamp in the Packet Header, but a time-bearing segment can carry a different operational time. For a packet containing a recognized Dwell, Test/Status, or Platform Location time, the segment-level time controls its position within the resolved context. The Packet Header timestamp is the fallback when no recognized segment-level time is present.

This preserves Dwell sequence when Packet Header order and Dwell Time order differ. Equal effective times retain input order because sorting is stable. Multiple segments within one packet retain their encoded order because the packet is never split.

## Byte preservation and reporting

A `--time-sort`-only invocation writes the existing raw packet bytes in the resulting order. If no packet moves, output is byte-for-byte identical to input. Explicit transformations use the normal semantic writer path and may include documented canonical serialization changes.

The command summary reports timestamped, untimestamped, and reordered packet counts.
