# Step 6 - Dwell and Target Report decoding

Version 0.5 now decodes the Dwell Segment fields and repeated Target Reports used by the public precision-targeting profile.

## Implemented behavior

- Reads the mandatory 64-bit existence mask in network byte order.
- Decodes every Dwell-scope field selected by the mask.
- Repeats the selected Target Report layout according to Target Report Count.
- Supports high-resolution target latitude/longitude and reduced-bandwidth delta coordinates.
- Decodes the Edition 3 D32.18 radar-cross-section extension when present.
- Converts wire values into practical units while retaining the original payload and each target's raw bytes.
- Rejects nonzero spare mask bits, invalid one-bit flags, truncated fields, and unconsumed payload bytes in strict mode.

## Public APIs

Python:

```python
from stanag4607 import parse_dwell_segment

dwell = parse_dwell_segment(segment.payload)
for target in dwell.target_reports:
    print(target.latitude_deg, target.longitude_deg)
```

C++20:

```cpp
#include <stanag4607/dwell.hpp>

auto dwell = stanag4607::decode_dwell_segment(segment.payload);
```

Java 17:

```java
DwellSegment dwell = DwellDecoder.decode(segment.payload());
```

The Python command-line inspector can display decoded values:

```bash
stanag4607-dump --decode-dwells FILE.4607
```

## Validation evidence

The Python and C++ tests decode the public Edition 1 precision-targeting sample and verify the mask, Dwell Time, sensor position, dwell area, target position, line-of-sight velocity, uncertainty, and truth-tag values. All Dwell payloads in that sample must be consumed exactly.
