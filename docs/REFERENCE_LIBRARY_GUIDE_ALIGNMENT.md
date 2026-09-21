# Alignment with the Edition A Reference Library Programming Guide

Annex I of AEDP-4607.1 Edition A Version 1 describes the intent and use of the historical STANAG 4607 reference libraries. The toolkit does not attempt to reproduce the C reference implementation API or source-file layout verbatim. Instead, it follows the same architectural intent in C++20, Java 17, and Python.

## Areas of alignment

- **Binary buffer to typed structures.** The packet readers consume binary STANAG 4607 data and expose typed packet, segment, Dwell, Target Report, and other supported semantic objects.
- **Primitive conversion layer.** Each language separates wire-format primitive decoding/encoding from higher-level packet and segment interpretation.
- **Packet-first, then segment dispatch.** Readers decode the packet header, walk segment headers using declared sizes, select the decoder based on segment type and edition/version context, and continue until the packet boundary is consumed.
- **Multiple segments per packet.** Segment walking is bounded by the declared packet and segment sizes rather than assuming one segment per packet.
- **Human-readable inspection.** The dump applications provide text, JSON, CSV-summary, and debugging/verification output analogous in purpose to the reference library's human-readable debug facilities.
- **Cross-platform representation.** C++, Java, and Python expose platform-native typed objects while preserving wire-level information needed for diagnostics and compatibility.

## Deliberate modernizations

- Edition-aware framing and semantic dispatch support mixed-version streams and the Edition B draft's `NATO4607` framing.
- Tolerant decoding records recoverable defects rather than requiring perfectly conformant input.
- Unknown/reserved segments are preserved and reported by their numeric wire type instead of being discarded.
- The public API is idiomatic to each language rather than cloning the historical C function names and pointer-advancing API.

## Remaining gap relative to the full Annex I intent

Annex I describes both **reading** and **writing** STANAG 4607. The current toolkit has primitive binary encoders, but it does **not yet provide complete packet/segment semantic writers in all three languages**. Therefore the reader architecture and inspection/debugging intent are closely aligned with Annex I, while the full input/output intent will not be complete until typed packet and segment writers and encode/decode round-trip tests are implemented.

This distinction is intentional: semantic writing will be added only with edition-aware size calculation, existence-mask handling, BCS padding, and round-trip verification rather than by exposing a partial writer as complete.
