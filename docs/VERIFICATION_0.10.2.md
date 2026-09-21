# Verification record — v0.10.2

v0.10.2 is a maintenance and inspection-output release. It preserves the v0.10.1 Version-21 family dispatch fix and adds common CSV summary output plus CLI error handling.

The CSV summary is emitted by all three dump applications with the established columns:

`filename, start-time, end-time, length-hours, min-lat, max-lat, min-lon, max-lon, total-dwells, total-gmti, minSnr, maxSnr, avgSnr, minRdot, maxRdot, avgRdot, minXrngErr, maxXrngErr, packetCount, segmentType:count...`

Summary values are calculated from decoded Dwell/Target Reports. Legacy absolute times use the Mission reference date plus Dwell Time; Edition B uses Packet Header reference date/timestamp, with Dwell Time taking precedence when present. Longitudes are normalized to -180..+180 for geographic extrema. Segment counts are emitted by numeric wire type.

Cross-language CSV output is required to be byte-for-byte identical for the controlled binary corpus and is compared against the independent `.info` summaries where the reference contains meaningful extrema. Some Situation Awareness `.info` files contain floating-point sentinel values for absent cross-range uncertainty; the toolkit emits empty fields instead of reproducing those sentinel artifacts.

Routine CLI failures such as a missing file are reported as concise user-facing errors in Python and Java rather than uncaught stack traces.
