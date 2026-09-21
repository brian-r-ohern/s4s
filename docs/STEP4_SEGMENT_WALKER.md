# Step 4 — Declared-size segment walker

Version 0.5.0 walks every packet body using the total size declared in each
five-byte Segment Header. The segment size includes the Segment Header.

The walker does not decode segment payloads. This deliberate separation lets it
frame known, reserved, extension, and unknown segment types identically and
preserve their exact bytes for future codecs or round-trip writing.

## Invariants

- A Segment Header is exactly 5 bytes.
- A declared segment size is at least 5 bytes.
- A segment may not extend beyond its containing packet.
- The sum of declared segment sizes must equal the packet body size exactly.
- Trailing bytes that cannot form a complete segment are rejected.
- Packet Header, Segment Header, complete Segment, payload, and complete Packet
  wire bytes are retained.
- Segment and packet offsets are absolute offsets from the beginning of the
  input stream.
- Unknown segment-type values are retained rather than rejected.

The Python reader remains streaming. The initial C++ and Java public functions
accept byte buffers; streaming front ends can be added without changing the
framing model.
