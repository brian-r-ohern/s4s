# Verification record — v0.11.3

Maintenance release focused on C++ multi-file/glob processing.

Regression targets:

- one C++ input file;
- multiple explicit C++ input files;
- shell-expanded wildcard inputs;
- quoted wildcard expanded inside the application;
- input paths containing spaces;
- multi-file CSV output with exactly one header;
- existing Python/Java/C++ tests and cross-language semantic/reference checks.

The C++ implementation processes all files in-process and does not invoke itself through a shell.
