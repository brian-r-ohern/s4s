# Step 9 — Version-aware framing and Edition B draft support

Version 0.9 introduces per-packet framing dispatch.  Legacy Editions 1, 2, 3,
and Edition A retain the 32-byte header.  The Edition B Version 1 draft uses a
48-byte header beginning with the eight-byte `NATO4607` synchronization pattern;
the Version ID follows the synchronization pattern.

The reader therefore determines framing independently for every packet. Mixed
legacy/Edition-B-family packets may coexist in one byte stream. Segment offsets
are calculated from the selected header size, not from a file-wide assumption.

Edition B draft support includes the complete draft packet header, draft segment
registry, common 5-byte segment framing, and Edition-B wire widths for all Dwell
and Target Report fields currently decoded by the toolkit. In particular D32.6,
D32.9 and D32.18 use the wider Edition-B encodings.

The draft's `NATO4607` marker is also exposed as an opt-in recovery mechanism in
the Python stream reader (`recovery="sync"` / CLI `--recover`). This deliberately
does not perform blind legacy-header scanning.

## Tolerant decoding

Fixed-width BCS fields are decoded even when samples contain NUL padding. The
raw bytes are retained and the Python model records an `ILLEGAL_BCS_NUL` issue.
This is a decode/validation distinction: malformed content does not automatically
make a structurally trustworthy packet undecodable.

## Draft status

Edition B support is based on the 7 Aug 2026 working draft supplied for
implementation work. It is intentionally labeled draft in machine-readable
specification metadata and documentation. Final promulgation may require targeted
changes without changing the framing abstraction introduced here.
