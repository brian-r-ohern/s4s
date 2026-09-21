# Step 12 — Writers, conversion, and time sorting

Version 0.12 adds the first complete write-side architecture to the toolkit.

## Writer model

All three language implementations now expose packet and segment writers that:

- emit big-endian STANAG 4607 wire data;
- recalculate packet and segment sizes instead of trusting stale declared sizes;
- preserve raw packet/segment bytes when requested for lossless rewrite workflows;
- provide typed semantic writers for the high-use Dwell/Target Report, Mission, and Free Text models; and
- preserve decoded raw payloads for complex semantic segments so those records can still be emitted losslessly without inventing values.

Python additionally exposes semantic writers for Test/Status, Processing History,
Platform Location, Job Request, Job Acknowledge, and Packet Security. Mask-driven
Job Definition, HRR, and Maritime Mode objects can be rewritten losslessly after
decode; constructed-object canonical serialization for those three requires an
explicit profile/mask and is intentionally rejected rather than guessed.

## Two write modes

`preserve_raw=True` is the archival/reorder mode. When objects originated from a
decoder, the original packet bytes are emitted byte-for-byte.

Canonical mode reconstructs headers and supported semantic payloads. Fixed-width
BCS strings are space padded. As a result, technically non-conformant NUL padding
in the public samples is normalized and canonical output is not expected to be
byte-identical at those header/string positions.

## Legacy edition conversion

`tools/stanag4607_convert.py` converts among the wire-compatible legacy framing
families (1x, 2x, 3x, and 4x). It rewrites the per-packet Version ID and preserves
segment payloads. The tool explicitly rejects automatic Edition-B conversion.
Edition B changes packet framing, reference-time context, and selected field widths,
so silent lossless conversion cannot be guaranteed without a caller-selected policy.

Example:

```sh
PYTHONPATH=python/src python tools/stanag4607_convert.py \
  input.4607 --to 41 -o output-edA.4607
```

## Stable time sorter

`tools/stanag4607_sort.py` performs a stable time ordering of packets and writes the
same packet bytes in the new order. Effective time is derived from Dwell Time when
available, then Platform Location time, with Edition-B packet time as a fallback.
Packets without usable time are kept in original relative order after timed packets.

```sh
PYTHONPATH=python/src python tools/stanag4607_sort.py \
  input.4607 -o sorted.4607
```

The sorter does not rewrite packet contents. Its validation compares the multiset of
input and output packet bytes to prove that only ordering changed.
