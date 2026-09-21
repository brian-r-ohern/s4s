# Step 1 — Repository and framing skeleton

## Objective

Establish a multi-language repository and prove that packet and segment boundaries can be traversed without decoding payloads.

## Acceptance criteria

- Python package installs and its tests pass.
- The Python reader walks all supplied sample files without crossing packet boundaries.
- Every segment length is at least five bytes and remains within its parent packet.
- Unknown segment payloads are retained.
- C++ and Java projects compile with basic model tests.
- Sample inventory records editions, file sizes, packet counts, segment counts, and segment types.

## Deferred work

- complete edition-difference matrix;
- primitive binary encodings;
- mission, job, free-text, dwell, and target-report payload codecs;
- writers and byte-for-byte round trips;
- validation profiles and edition conversion.
