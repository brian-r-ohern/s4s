# Edition B packetization profiles (v0.16.4)

`stanag4607-filter` supports an explicit packetization policy for Edition B output:

- `--packetization streaming` (default): preserve the normal one-input-packet to one-output-packet processing model.
- `--packetization bundled`: combine adjacent compatible time-bearing data segments for archival/storage-oriented output.
- `--packet-max-size BYTES`: maximum bundled packet size; default `65535`.

The 65,535-byte default is an interoperability-oriented default, not the width of the STANAG 4607 Packet Size field. The Packet Size field is 32 bits; v0.16.4 accepts an explicit maximum through `4294967295` when a deployment supports larger packets.

## Conservative bundling rules

v0.16.4 bundles only Edition B Dwell and Platform Location segments. Both carry segment-level time values, so their observation times remain attached to the segment after repacketization. The Edition B packet-header timestamp of a bundle is taken from the first packet in the bundle; segment-level Dwell/Platform Location time remains authoritative for those observations.

A bundle is flushed when packet-level context changes, including nationality, classification/system/code, Exercise Indicator, Platform ID, Mission ID, Job ID, or Edition B reference date. Packets containing other segment types are emitted without bundling and form a bundle boundary. Packet Security representations must be identical to share a bundle; one Packet Security Segment is emitted for the resulting packet.

A segment is never split merely to satisfy `--packet-max-size`. If a single bundle-eligible packet cannot fit under the requested maximum, the filter reports an error rather than changing segment semantics.

This mode is intended for archival/storage experiments and is not the default for live/low-latency streaming.

## Example

```text
stanag4607-filter source.4607 -o archival.4607 \
  --set-version 50 \
  --set-security-syntax stanag4774 \
  --set-packet-security-file marking.xml \
  --packetization bundled \
  --packet-max-size 65535
```

The filter reports bundle-eligible input packet count, bundled output packet count, and largest bundled packet size.
