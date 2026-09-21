# V1 performance and time-order review

## Scope

This review covers the C++ S4S/4607lib implementation used by the V1 RC and the standalone compliance suite v0.29.0. It is a code-path review plus a bounded release-build benchmark, not a claim of exhaustive profiler coverage on every supported platform.

## S4S / 4607lib

The core algorithms are predominantly linear in file size, packet count, segment count, and target-report count. There is no obvious corpus-scale quadratic loop in the normal reader/filter path.

The input file is physically read once by `stanag4607-filter`. `read_packets()` then walks the in-memory bytes once to frame packets and segments. The current model deliberately owns raw bytes, so memory is not zero-copy: the original input vector is retained during processing, each Packet owns `raw`, and each Segment owns both `raw` and `payload`. This improves ownership simplicity and raw-preservation behavior but duplicates payload memory. Replacing these owned copies with shared backing storage/views would be a material API/model change and is deferred beyond the V1 release gate.

Semantic segments may be decoded more than once. Source validation decodes supported segments, and filtering/conversion decodes a segment again when it must be inspected or rewritten. GeoJSON output reparses the generated binary stream before projection. These passes are linear, but they create temporary semantic objects and vectors. They are reasonable for the current corpus scale; a future cached/lazy semantic representation would reduce allocation and decode work.

The corrected V1 time-order pass is explicitly enabled with `--time-sort`. It performs an `O(N)` context/date scan followed by stable `O(Tc log Tc)` sorting within each resolved context containing `Tc` reliably timestamped packets. Untimestamped packets remain in their original ordinal slots. A sort-only invocation writes the existing raw packet bytes directly and therefore avoids semantic reserialization and an additional full output buffer.

Low-risk V1 optimizations included in this RC are sized binary file reads rather than iterator-by-byte construction, output/vector reservation, move assignment of filtered Target Reports, and direct raw packet streaming for sort-only output.

## Compliance tester v0.29.0

The compliance application reads the source file once from disk. It then makes multiple linear in-memory passes for different purposes:

1. carrier/preflight structural inspection;
2. packet/segment framing into the S4S model;
3. baseline model validation;
4. the rule-specific compliance pass, including stateful relationships/cadence;
5. file characterization for the engineering report; and
6. aggregation/rendering of findings.

Some semantic segments are consequently decoded two or three times: baseline validation, compliance evaluation, and characterization may each decode Mission/Dwell or other segment types. This is the largest avoidable CPU/object-creation cost in the current design, but combining the passes before V1 would couple validation, compliance, and reporting logic and carries more regression risk than the measured performance warrants.

Like S4S, the compliance copy of the model owns raw Packet bytes plus Segment raw/payload bytes. Findings also own strings and citations. Memory therefore grows linearly with input size plus the number of raw findings. `--max-findings` limits rendered findings, not engine detection storage. A very large highly repetitive defective file can consequently consume more memory than a clean file of the same size. Future work can aggregate/count repeated findings closer to generation while preserving raw occurrence totals.

Most stateful lookups use `std::map`/`std::set` and are `O(log N)`. Mission/Processing History cadence statistics use `O(N log N)` sorting. One pending Job Request match uses a vector `find_if` + erase and can become quadratic in a pathological stream with a very large number of unmatched simultaneous requests; normal files are expected to keep this set small. Engineering-report scope matching and map-based finding aggregation are also super-linear in finding count but operate on comparatively small grouped sets.

## Bounded benchmark

On the current Linux build environment, a synthetic 6.2 MiB Edition-B stream formed by concatenating 200 representative 32 KiB sample streams (38,800 packets) was assessed by the release-build v0.29 compliance executable in about 0.21 s user/system elapsed time with approximately 58 MiB peak RSS. This synthetic benchmark is useful only as a code-path sanity check; platform, filesystem, finding density, and corpus content materially affect results.

The same 6.2 MiB stream processed by the revised S4S filter's sort-only path completed in about 0.14 s. The concatenated stream intentionally reset time at each repeated sample, so packet reordering was expected. A normal already-time-ordered 194-packet Edition 3 sample produced zero reordered packets and an output SHA-256 identical to the input.

## V1 conclusion

The code is not aggressively zero-copy or single-pass, but its principal processing paths are bounded and predominantly linear, with no performance defect that should block V1 at the observed corpus scale. The highest-value post-V1 optimization is shared backing storage/lazy semantic decoding, followed by merging compliance characterization with the rule pass and reducing raw-finding allocation for highly repetitive defective streams.

Performance changes should preserve the more important V1 properties: deterministic interpretation, exact raw-byte preservation when requested, explicit standards findings, and understandable failure behavior.
