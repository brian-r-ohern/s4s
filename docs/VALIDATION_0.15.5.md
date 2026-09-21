# v0.15.5 mandatory-field validation and Exercise Indicator reporting

v0.15.5 hardens diagnostics discovered during large-corpus conversion testing.
It does not change the v0.15.3 conversion policy or add Edition B down-conversion.

## Exercise Indicator summary

Text summaries now include a packet-level Exercise Indicator distribution. Recognized
wire values are:

| Wire | Hex | Meaning |
|---:|---:|---|
| 0 | 0x00 | Operation - Real |
| 1 | 0x01 | Operation - Simulated |
| 2 | 0x02 | Operation - Synthesized |
| 128 | 0x80 | Exercise - Real |
| 129 | 0x81 | Exercise - Simulated |
| 130 | 0x82 | Exercise - Synthesized |

The value comes from the Packet Header and is counted for every packet. A file may
therefore report more than one value. Unknown/reserved values remain preserved as raw
E8 values and are reported as validation warnings.

Example:

```text
Exercise Indicator:
  Exercise - Simulated (129, 0x81): 194 packets
Validation:
  issues: 0
  errors: 0
```

## Mandatory-field validation

The C++ validation layer is shared by the dump and filter applications. It reports a
structured diagnostic with severity, packet index, segment index when applicable,
field identifier, field name, offset, diagnostic code, and message.

Current v0.15.5 coverage includes:

- Packet and Segment Header mandatory framing (a truncated fixed header cannot be parsed).
- Packet Header Exercise Indicator enumeration; unknown raw values are preserved but warned.
- Edition B mandatory reference date/time availability.
- Dwell D1 structural presence (eight-byte existence mask).
- Dwell D2 Revisit Index, D3 Dwell Index, D4 Last Dwell of Revisit, and D5 Target Report Count existence-mask presence.
- Legacy D6 Dwell Time existence-mask presence. Edition B D6 is not treated as mandatory.
- Implemented fixed-layout semantic segments are decoded during validation so truncated mandatory structures are diagnosed.

The specification inventory does not yet encode every edition/profile-specific
Conditional/Mandatory dependency for every existence-mask-controlled field. v0.15.5
does not invent those rules. Additional rules should be added only when they are
explicitly represented in the versioned specification metadata.

## Dump behavior

`stanag4607-dump --summary` always includes aggregate validation results. Validation
issues do not make an otherwise readable file fail unless normal packet/segment decoding
cannot establish trustworthy boundaries.

## Filter behavior

`stanag4607-filter` validates the source before processing. It prints the first 20
validation diagnostics to stderr, reports how many additional diagnostics were
suppressed, and prints aggregate validation issue/error counts at completion.

Validation is diagnostic in v0.15.5. An unknown enumerated value is preserved; the
converter does not replace it with a guessed meaning. Existing range-error packet-drop
behavior from v0.15.2/v0.15.3 is unchanged.

## Important distinction

The Exercise Indicator is a fixed one-byte Packet Header field. Therefore, for a packet
whose header was successfully decoded, the wire byte itself is present. The validation
question is whether its value is recognized/valid for the applicable profile, not whether
there is physically room for the byte. By contrast, Dwell fields controlled by the
existence mask can actually be omitted and are diagnosed as missing when the applicable
rule marks them mandatory.
