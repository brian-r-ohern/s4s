# Edition B Packet Timestamp Derivation (v0.17.3)

Edition B makes the Packet Header reference date and timestamp mandatory. Legacy packets do not have those header fields, and a packet may contain only Mission, Job Definition, Free Text, HRR-supporting, or other untimed context. Earlier S4S conversion initialized such P15 values to zero and replaced zero only when the same packet contained a Dwell Time. That produced a legal field value but an inaccurate appearance of zero packet-header cadence.

During legacy-to-Edition-B conversion, `stanag4607-filter` now applies this policy:

1. Resolve the applicable Mission reference-date epoch for each packet. A reused Platform/Mission identifier with multiple dates is not collapsed into a single global date.
2. Prefer a recognized time-bearing segment in the packet. Current decoded legacy sources are Dwell Time, Test/Status Dwell Time, and Platform Location Time. If more than one recognized time is present and the values differ, use the earliest value and report a conflict count.
3. For a packet without its own recognized time, inherit the nearest directly timed packet only when framing family, Platform ID, Mission ID, Job ID, and resolved date all match. The earlier packet wins an equal-distance tie.
4. Do not infer across a missing/ambiguous date or a Platform, Mission, Job, or date boundary. Because Edition B P15 is mandatory, an unresolved packet is encoded with zero and counted as `unresolved-default` in the conversion summary.
5. Preserve native Edition B Packet Header timestamps unchanged.

Repeated Packet Header timestamps are expected for Mission/Job/context packets associated with the same observation time. They mean “co-timed or inherited context,” not a measured zero-millisecond refresh interval. Cadence calculations should use positive timestamp advances and separately report repeated header timestamps. If no positive Packet Header interval exists while a time-bearing segment advances, report that cadence is unavailable from Packet Header timing.

HRR and other structures that do not carry an independently decoded legacy time obtain a timestamp only through the conservative context rule. Future support for additional time-bearing schemas should add a direct provenance category rather than broadening contextual assumptions.
