# Validation notes — v0.16.1

The Edition B down-converter was exercised against the repository Edition-B synthetic sample and against an Edition-3 sample up-converted to V50 with human-readable Packet Security.

Observed smoke-test properties:

- V51 synthetic Dwell converted to V40 and the resulting file parsed with zero validation issues/errors.
- Mandatory legacy Dwell Time was reconstructed from the Edition-B packet timestamp when D6 was not carried in the Edition-B Dwell existence mask.
- A 194-packet V50 sample carrying the same human-readable Packet Security marking in every packet produced one unique companion representation, demonstrating de-duplication by syntax+content.
- The resulting V40 sample preserved 194 packets, 154 Dwells and 218 Target Reports and parsed with zero validation issues/errors.
- C++ test suite: 8/8 passed.
- Python regression suite: 89/89 passed with `PYTHONPATH=python/src`.

These smoke tests validate the implemented conversion mechanics; they are not NATO conformance or certification testing.

## v0.16.1 Packet Security indicator regression

The down-converter now removes only the `0x8000` Packet Security indicator when the corresponding Packet Security Segment is dropped. Regression checks verify that combined Security Code bits survive (`0x8123 -> 0x0123`, `0xC002 -> 0x4002`).
