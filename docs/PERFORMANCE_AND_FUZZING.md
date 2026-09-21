# Performance and fuzz testing

`tools/benchmark_decode.py` measures repeatable Python packet+Dwell decode
throughput over the public corpus. It is informational rather than a hard CI gate
because host hardware and runtime versions vary.

`tools/fuzz_smoke.py` performs deterministic byte mutation of the public corpus and
the Edition-B synthetic fixture. The acceptance criterion is bounded behavior:
each mutation either decodes or terminates with a recognized format/truncation
failure; it must not hang or raise an unexpected exception.

For deeper native fuzzing, the C++ library is structured so `read_packets` and
`decode_dwell_segment` can be wrapped by libFuzzer/AFL++ harnesses without CLI
state. Native sanitizer/fuzzer jobs are a post-v0.9 CI enhancement.
