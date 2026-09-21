# Security Policy

## Supported versions

For the V1 line, the latest 1.x minor release receives security fixes. When a
new minor release is published, the previous minor normally receives only a
short migration window unless a separate extended-support commitment is stated.
Pre-V1 versions are unsupported after V1.0.0 is released. See
`SUPPORTED_EDITIONS.md` for protocol coverage; protocol support is separate
from software security support.

## Reporting a vulnerability

Do not open a public issue for an unpatched vulnerability. Report it privately
to the maintainers using the repository's private vulnerability-reporting
feature or the contact in `MAINTAINERS.md`. Include:

- affected version and language implementation;
- reproduction input or minimal generator, when safe to share;
- impact, including denial of service, memory safety, data corruption, or
  validation bypass;
- suggested remediation, if known.

Do not include classified, controlled, proprietary, or unauthorized operational
data. Create a synthetic reproducer whenever possible.

## Security priorities

Parsers must treat input as hostile. Implementations should enforce declared
lengths, prevent integer overflow, bound allocation, reject truncation, avoid
uncontrolled recursion, and preserve diagnostic context without exposing
sensitive payloads.

## Disclosure

Maintainers will acknowledge valid reports, assess severity, prepare fixes and
tests, and coordinate disclosure. Timelines depend on complexity and affected
languages. Credit is offered unless the reporter prefers anonymity.
