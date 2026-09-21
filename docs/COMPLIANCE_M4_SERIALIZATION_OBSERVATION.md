# Mission M4 serialization observation

The compliance-test sample conversion exercise identified a repeatable difference in Mission field M4 (Platform Configuration) when legacy Edition 1/2/3 sample data is serialized as Version 40 and Version 50.

Across the six Edition 1-3 public sample files used in the exercise, the source data produced 20 Mission M4 BCS/padding findings per file. Version 40 serialization retained those 20 M4 findings, while Version 50 serialization removed them. This is distinct from P8 Platform ID: the 194 P8 padding findings per source file were removed by the first Version 40 rewrite.

The S4S `stanag4607-dump --raw` wire-byte output provides direct evidence for the M4 behavior. For the Edition 3 precision-targeting + RCS sample, the first Mission M4 field is:

```text
source V30: M4 "Test M"  [wire: 54 65 73 74 00 4D 20 20 20 20]
V40 output : M4 "Test M"  [wire: 54 65 73 74 00 4D 20 20 20 20]
V50 output : M4 "Test M"  [wire: 54 65 73 74 20 4D 20 20 20 20]
```

Thus, the source contains an embedded NUL byte between `Test` and `M`. The Version 40 writer preserves/recreates that byte sequence, while the Version 50 writer canonicalizes the embedded NUL to BCS space (`0x20`). The decoded semantic value remains `"Test M"` in all three files, so the difference is visible only when the wire representation is retained in the diagnostic output.

This note records observed toolkit behavior and compliance-test evidence; it is not a normative standards interpretation.
