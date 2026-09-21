# Edition B down-conversion — v0.16.1

`stanag4607-downconvert` provides a conservative Edition B (5x) to Edition A V40 path intended for interoperability and round-trip engineering analysis.

```text
stanag4607-downconvert input.4607 -o output.4607
```

By default it also writes `output.4607.pss.utf8` and `output.4607.conversion.txt`.

## Policy

* Packet Security is not representable as an Edition A Packet Security Segment. Every unique Packet Security syntax+content representation is removed from the 4607 stream and preserved once in the UTF-8 companion.
* When a Packet Security Segment is removed from a packet, the down-converter clears only the associated combinable `0x8000` Packet Header Security Code indicator bit. All other Security Code bits are retained unchanged.
* Edition-B HRR is intentionally dropped when it cannot be represented safely by the V40 HRR structure. The action and count are recorded.
* Edition-B Maritime Mode is intentionally dropped. The converter does not reinterpret it as legacy segment type 4 (Range/Doppler).
* Common Edition-B segment numbers are mapped back to their legacy wire numbers: Test/Status 7->10, Processing History 8->12, Platform Location 9->13.
* Platform and sensor enumeration values are left unchanged where representable. No speculative mapping is performed.
* Dwell and Target Reports are semantically decoded and re-encoded using V40 widths/scales. Expanded Edition-B geodetic-height, SNR, and radar-cross-section precision is quantized to V40 precision and counted in the conversion report.
* Mission reference dates required by V40 are reconstructed from the Edition-B packet-header reference date.

The `.conversion.txt` file is intended as an auditable ledger of lossy or exceptional actions, not as a claim that every Edition-B construct is reversible.
