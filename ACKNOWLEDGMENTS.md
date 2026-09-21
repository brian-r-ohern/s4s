# Acknowledgments

## Development assistance

ChatGPT by OpenAI was used as a development assistant for portions of code
generation, code review, documentation, test development, and analysis.

Technical decisions, integration, testing, validation against independently
obtained STANAG 4607 source material, and release responsibility remain with
the project maintainer.

## Independent provenance

The toolkit began as a fresh implementation based on publicly obtainable
standards and other lawfully available reference material. No source code,
software development kit, or library from a prior STANAG 4607 implementation
was reused or incorporated.

## Runtime libraries

The toolkit has no third-party runtime package dependencies. Python uses the
Python standard library, Java uses the Java standard library, and the native
release executables are built to avoid a separately installed C++ runtime or
third-party application library on the declared release platforms.

Compilers, CMake, Ninja, Maven, JUnit, and pytest are development or test tools,
not runtime dependencies and are not incorporated into the toolkit source.

## License

Copyright 2026 Brian R. O'Hern.

Licensed under the Apache License, Version 2.0. See `LICENSE` and
`LICENSE_POLICY.md`.
