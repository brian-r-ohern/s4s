# Step 7 — Cross-language dump and parity testing

Version 0.6 adds a common JSON inspection schema and runnable dump programs for Python, C++20, and Java 17. Each implementation walks the same packets and segments and decodes Dwell and Target Report fields into the same names and units.

## Build

```sh
cmake -S cpp -B build/cpp -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/cpp
javac -d build/java $(find java/src/main/java -name '*.java')
```

The Python command can run directly from source and does not require pip:

```sh
PYTHONPATH=python/src python -m stanag4607.cli --format json FILE.4607
```

## Equivalent commands

```sh
PYTHONPATH=python/src python -m stanag4607.cli --format json FILE.4607 > python.json
build/cpp/stanag4607-dump --format json FILE.4607 > cpp.json
java -cp build/java org.stanag4607.Dump --format json FILE.4607 > java.json
```

Add `--summary` to omit the packet array and compare only inventory totals.

## Automated parity test

```sh
python tools/cross_language_parity.py FILE.4607
```

The parity runner executes all three implementations, parses their JSON, ignores only the platform-specific input path string, and recursively compares every other value. Floating-point values use a configurable tolerance (default `1e-12`). Use `--write-results DIR` to retain normalized JSON from each implementation.

The v0.6 release was validated against the precision-targeting samples for Editions 1, 2, and 3. Each produced 194 packets, 154 Dwell segments, and 218 Target Reports with full cross-language agreement.
