# V1 API and compatibility policy

## Stable surface

Beginning with V1.0.0, the following are public, supported interfaces:

- Python names exported by `stanag4607.__all__`, documented reader/writer functions, canonical dataclasses/enums, and installed console applications;
- installed C++ headers under `cpp/include/stanag4607/`, their public types and functions, and the documented native applications;
- public Java classes and records under `org.stanag4607` and the documented JAR applications;
- documented CLI option names, exit-status meanings, and default behaviors;
- documented JSON/CSV summary fields, conversion ledgers, and GeoJSON feature types/properties; and
- declared wire parsing/writing behavior in the V1 support matrix.

Tests, private/internal helpers, undocumented implementation details, build directory layouts, diagnostic prose, whitespace, and feature ordering where no order is documented are not stable APIs.

## Semantic Versioning contract

- `1.x` minor releases may add backward-compatible types, fields, overloads, options, output fields, editions, and capabilities.
- `1.x` patch releases may fix defects, security issues, validation gaps, and incorrect standard interpretation without intentionally breaking a supported API.
- Removing or renaming a supported API, changing a documented default, or making an accepted input intentionally invalid requires a major release unless necessary to correct a security vulnerability or prevent silent data corruption.
- Additive JSON, CSV, and GeoJSON properties may appear in minor releases; consumers must ignore unknown fields. Existing documented fields retain their names and meanings throughout 1.x.

## Deprecation

Where practical, a supported API scheduled for removal is documented as deprecated for at least one minor release before removal in the next major version. A changelog entry states the replacement and migration path.

Compatibility aliases already documented at V1—such as the prior `edition4` profile alias and legacy Exercise Indicator names—remain available throughout 1.x unless retaining one would create a security or data-integrity defect.

## Wire-format correctness

Wire correctness takes precedence over reproducing an erroneous encoding. A fix that changes bytes or decoded values must include regression evidence and a changelog compatibility note. Lossy edition conversion remains explicit and auditable; the toolkit does not silently invent mappings.

Unknown or unsupported segments remain preservable when framing permits. A minor release may add a typed interpretation without changing the preserved raw bytes or the behavior of callers that do not request that interpretation.

## Draft Edition B boundary

Edition B support in V1 is explicitly a draft profile. Adjustments needed for a later promulgated publication may be introduced as a new profile in a minor release. Existing draft identifiers and behavior will not be silently redefined. An unavoidable incompatible correction will be isolated, documented, and versioned under this policy.

## Language parity

Shared declared capabilities must agree semantically across Python, C++, and Java within documented numeric tolerances. Language-specific idioms are permitted. C++-only packetization and down-conversion tools are explicitly identified in `../SUPPORTED_EDITIONS.md` and are not implied to exist in the other languages.

## Runtime dependencies

The V1 runtime dependency contract is:

- Python: Python 3.10+ standard library only;
- Java: Java 17+ standard library only; and
- native C++ release executables: no separately installed C++ runtime or third-party application library on the declared release platforms.

Development/test dependencies are outside the runtime contract. Adding a mandatory third-party runtime dependency in 1.x requires explicit documentation, support-policy review, and a compatibility assessment.
