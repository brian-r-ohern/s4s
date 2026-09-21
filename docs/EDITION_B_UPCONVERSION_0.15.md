# One-way Edition B up-conversion — v0.15.5

v0.15.5 intentionally supports **one-way** conversion from legacy 1x/2x/3x/4x framing to Edition B (`5x`). Edition B down-conversion is rejected.

Use any filter implementation with `--set-version 50`, or use the Python converter:

```bash
PYTHONPATH=python/src python tools/stanag4607_convert.py input.4607 --to 50 -o output-edb.4607
```

## Conversion policy

The up-converter performs semantic reconstruction where Edition B changes the wire representation:

- adds the 8-byte `NATO4607` synchronization pattern;
- changes the Packet Header from 32 to 48 bytes;
- moves the Mission reference date into the Packet Header;
- supplies a packet timestamp from the first Dwell/Platform Location time available in that packet; context-only packets use timestamp zero on the Mission reference date;
- removes legacy Mission reference-date bytes from Mission Segment payloads;
- rewrites Dwell/Target Reports with Edition B target-field widths;
- rewrites Job Definition using its Edition B mandatory existence mask;
- maps legacy Test/Status 10 -> Edition B 7;
- maps Processing History 12 -> Edition B 8;
- maps Platform Location 13 -> Edition B 9;
- preserves unrecognized/extension segment numbers and opaque payloads when no Edition B semantic rewrite is defined.

The packet and segment declared sizes are recalculated after conversion.

## Packet Security during conversion

Packet Security is not automatically invented. To exercise the new Edition B mechanism, supply marking text while up-converting:

```bash
stanag4607-filter input.4607 -o edb-marked.4607 \
  --set-version 50 \
  --set-security-syntax human-readable \
  --set-packet-security-text "UNCLASSIFIED//TEST"
```

The writer sets P7 `0x8000`, adds a Packet Security Segment, and accounts for its variable UTF-8 length in Packet Size.

## Deliberate limitations

Edition B -> legacy down-conversion is not implemented in v0.15.5. It will be evaluated only after the one-way output is tested against real data and independent tools.

Legacy standard HRR segment type 3 is also deliberately rejected by the v0.15 native up-converters rather than silently emitting an invalid Edition B HRR payload. The toolkit preserves opaque non-standard/extension segments such as observed segment 32, but semantic conversion of those extensions requires their registered/profile definition.

This conservative behavior is intentional: unsupported semantic transformations fail rather than being guessed.


## Reference-date discovery in v0.15

The converter/filter performs a full legacy Mission pre-scan before emitting any Edition B packet. The reference date is keyed by the source packet's Platform ID and Mission ID. This permits valid conversion when data packets precede the Mission packet in file/stream order, provided a matching Mission reference date exists somewhere in the supplied input.


### v0.15.5 Packet Security file input

Use `--set-packet-security-file FILE` to read PS2 content from a UTF-8 file. This is recommended for STANAG 4774 XML and avoids shell quoting problems. It is mutually exclusive with `--set-packet-security-text` and `--set-text-classification`. Empty, unreadable, or invalid UTF-8 files are rejected. Example:

```bash
stanag4607-filter input.4607 -o edb.4607 --set-version 50 --set-security-syntax stanag-4774 --set-packet-security-file nato-label.xml
```
