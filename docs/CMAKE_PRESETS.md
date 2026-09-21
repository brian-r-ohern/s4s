# CMake presets

v0.11.3 adds optional CMake presets. They do **not** replace the existing manual CMake workflow.

From `cpp/`:

```sh
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

or, in an MSYS2 UCRT64 shell:

```sh
cmake --preset windows-ucrt64-debug
cmake --build --preset windows-ucrt64-debug
ctest --preset windows-ucrt64-debug
```

The original root-level Windows workflow remains supported unchanged:

```sh
cmake -S cpp -B build/cpp \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/cpp
ctest --test-dir build/cpp --output-on-failure
```
