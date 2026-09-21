# Coding Standards

## Common

- Treat all input as untrusted.
- Check offsets and lengths before reading or allocating.
- Use explicit integer widths for wire values.
- Document rounding and overflow behavior.
- Keep public API behavior consistent with specification and tests.
- Do not log full operational payloads by default.

## Python

Target Python 3.10 or newer until changed by ADR. Use type annotations for
public APIs, dataclasses or equivalent typed models, `pytest`, and clear custom
exceptions. Keep the reference codec dependency-light.

## C++

Target C++20. Avoid undefined behavior, unchecked pointer arithmetic, and
implicit narrowing. Prefer spans/views for bounded byte access and value types
for decoded models. Tests run through CTest.

## Java

Target Java 17. Use immutable or clearly owned value objects, explicit unsigned
handling, bounds-checked buffers, and JUnit 5.

## Formatting

Automated formatters may be introduced by ADR. Until then, preserve local style,
use readable line lengths, and avoid unrelated reformatting.

## C++ static-analysis policy and protocol-layout exceptions

The C++ implementation uses `clang-tidy` as a focused correctness and
maintainability check. The repository enables bug-prone, performance,
portability, and modernization checks, together with selected readability
checks that prevent ambiguous control flow or implicit conversions.

The following exceptions are intentional for binary protocol code:

- **Wire-format constants are not treated as arbitrary magic numbers.** Byte
  widths, bit widths, shifts, enum wire values, and byte offsets may remain as
  numeric literals when they correspond directly to a published STANAG field
  definition. Keeping values such as the 32-byte packet header, 5-byte segment
  header, and field offsets visible makes implementation review against the
  standard easier. Introduce a named constant when a value represents project
  policy, is reused outside its protocol context, or its meaning is not obvious
  from the surrounding code.
- **Short identifiers are permitted in tightly scoped protocol operations.**
  Conventional names such as `i`, `x`, or similarly short local names may be
  used where their lifetime is brief and their meaning is immediately clear.
  Public APIs, persistent state, and non-trivial algorithms should use
  descriptive names.
- **Adjacent scalar parameters may be retained when they model an established
  codec API.** For example, `(value, width)` is a conventional encoding
  signature. Such APIs must be covered by tests and documented clearly; stronger
  types should be considered when parameter order is genuinely ambiguous.

These exceptions do not waive safety requirements. Braces are required around
control-flow bodies, implicit narrowing and undefined behavior remain
prohibited, and findings from `bugprone-*`, `performance-*`, and
`portability-*` checks must be reviewed rather than suppressed globally.

The repository-level `.clang-tidy` file is the authoritative automated policy.
The repository-level `.clang-format` file defines the C++ formatting baseline.
