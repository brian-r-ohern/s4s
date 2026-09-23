# Supported Segments and Registered Extensions by Edition and S4S V1 Coverage

*Brian R. O’Hern, AFRL Emeritus, NATO STANAG 4607 Custodial Support Team*

This matrix separates baseline segment availability in the reviewed STANAG 4607 editions, registered extensions in the 2010 Compendium of Registered Extensions as amended 13 July 2015 and the newer Register of Registered Extensions, and the support claimed for the S4S Toolkit V1. Typed support means that the toolkit interprets defined fields rather than merely retaining segment bytes. Read/preserve means that a typed segment can be decoded and safely retained during rewriting, but the V1 claim does not promise unrestricted construction of every valid form.

| Segment | Ed1 | Ed2 | Ed3 | EdA | EdB draft |
| --- | --- | --- | --- | --- | --- |
| Packet Header | ✓ | ✓ | ✓ | ✓ | ✓ |
| Mission | ✓ | ✓ | ✓ | ✓ | ✓ |
| Dwell and Target Report | ✓ | ✓ | ✓ | ✓ | ✓ |
| HRR | ✓ | ✓ | ✓ | ✓ | ✓ |
| Maritime Mode | — | — | — | — | ✓ |
| Job Definition | ✓ | ✓ | ✓ | ✓ | ✓ |
| Free Text | ✓ | ✓ | ✓ | ✓ | ✓ |
| Test and Status | ✓ | ✓ | ✓ | ✓ | ✓ |
| Processing History | ✓ | ✓ | ✓ | ✓ | ✓ |
| Platform Location | ✓ | ✓ | ✓ | ✓ | ✓ |
| Job Request | ✓ | ✓ | ✓ | ✓ | ✓ |
| Job Acknowledge | ✓ | ✓ | ✓ | ✓ | ✓ |
| Packet Security Segment | — | — | — | — | ✓ |

Edition B support reflects the reviewed draft profile. Registered extensions are not baseline Edition B segments. Registration permits implementation, test, and validation; it does not by itself establish incorporation into a promulgated edition or movement into the Registry of Controlled Extensions.

## S4S V1 Segment Treatment

| Segment or model | Editions 1–A | Edition B draft | V1 treatment |
| --- | --- | --- | --- |
| Packet Header | Typed | Typed | Read/write; raw bytes retained |
| Mission | Typed | Typed | Read/write |
| Dwell and Target Report | Typed | Typed | Read/write/filter; existence-mask aware |
| HRR | Typed | Typed | Read; preserve; explicit conversion policy |
| Maritime Mode | Not defined | Typed | Read; explicit conversion policy |
| Job Definition | Typed | Typed | Read/write |
| Free Text | Typed | Typed | Read/write |
| Test and Status | Typed | Typed | Read/preserve |
| Processing History | Typed | Typed | Read/preserve |
| Platform Location | Typed | Typed | Read/preserve; NAV GeoJSON source |
| Job Request and Acknowledge | Typed | Typed | Read/preserve |
| Packet Security Segment | Not defined | Typed | Read/write; explicit down-conversion policy |
| Undefined, reserved, or extension-controlled values | Framed/preserved | Framed/preserved | No invented semantic model |

The semantic segment set is unchanged from v0.17.0. Version 0.17.2 corrects the C++ filter's time sorting so that ordering remains within the same framing, platform, mission, job, and resolved date context; Edition B ordering prefers recognized segment time when it differs from Packet Header time. Time sorting is explicitly opt-in.

Typed read: Decodes the segment into named, edition-aware fields and appropriate data types; the original bytes remain available where required.

## Application and Language Coverage

| Capability | Python | C++ | Java | Notes |
| --- | --- | --- | --- | --- |
| Packet and segment dump and summary | ✓ | ✓ | ✓ | Shared application capability |
| Dwell-mask corpus distribution | ✓ | ✓ | ✓ | Structural mask extraction and reporting |
| Filtering and metadata editing | ✓ | ✓ | ✓ | Shared selection and editing semantics |
| Legacy-to-Edition-B conversion | ✓ | ✓ | ✓ | Requires a known reference-date policy |
| GeoJSON terminal export | ✓ | ✓ | ✓ | Job, NAV, Dwell, and detection geometry |
| Bundled Edition B packetization | — | ✓ | — | C++-only capability |
| Edition-B-to-V40 down-conversion with ledger | — | ✓ | — | C++-only conservative conversion utility |
| Unknown or unsupported segment retention | ✓ | ✓ | ✓ | Raw bytes retained or preserved where safe |
| Registered-extension framing and raw retention | ✓ | ✓ | ✓ | No typed interpretation of 128-132 or proposed 134; Maritime capability is handled as Edition B Maritime Mode |

Python, C++20, and Java 17 provide equivalent packet and segment inspection paths and have been used for cross-language comparisons of decoded packet, segment, Dwell, and Target Report meaning. Independently derived CSV field-value references provide a separate comparison path. The conservative Edition-B-to-V40 converter remains a native C++ utility because it applies explicit loss accounting and Packet Security preservation policy.

Evidence boundary. Edition B draft framing and declared semantic segments are supported by synthetic fixtures and cross-language conversion tests. No independent public Edition B binary corpus was available for the V1 release-candidate evidence set.

## Registered Extensions and Pending Segment 134

The amended compendium assigns Segment Header designation values 128 through 132 to five registered extensions. The newer register repeats those five names and lists Maritime MTI Extension without a separate designation; that capability was later incorporated into Edition B as Maritime Mode. Proposed Segment 134, Sensor Measurement Dwell Segment, is included below for planning and traceability only. It is pending definition and registration, is absent from both cited registers, and is not implemented in S4S V1.

| Designation | Registered extension | Submitted / approved | Relationship to baseline data | S4S V1 treatment |
| --- | --- | --- | --- | --- |
| 128 | Advanced Dwell Segment Extension | 16 Oct 2006<br>17 Jun 2008 | Supplements and links to the baseline Dwell Segment; it is not a complete standalone segment. | Framed and raw bytes retained or preserved where safe; no typed semantic model in V1. |
| 129 | Advanced Job Definition Extension | 16 Oct 2006<br>17 Jun 2008 | Supplements the parent Job Definition Segment and provides advanced sensor-job and location-model information. | Framed and raw bytes retained or preserved where safe; no typed semantic model in V1. |
| 130 | Advanced Platform Location Extension | 16 Oct 2006<br>17 Jun 2008 | Supplements Platform Location for periods when the sensor is not collecting, including idle, transit, or slewing. | Framed and raw bytes retained or preserved where safe; no typed semantic model in V1. |
| 131 | Target Centroid Extension | 30 Sep 2009<br>17 Mar 2010 | Links to a corresponding Dwell Target Report by revisit, dwell, and MTI report identity. | Framed and raw bytes retained or preserved where safe; no typed semantic model in V1. |
| 132 | Releasability Extension | 30 Sep 2009<br>17 Apr 2010 | Packet-level releasability information sent once per packet, immediately after the Packet Header and before other segment types. | Framed and raw bytes retained or preserved where safe; no typed semantic model in V1. |
| 134<br>(pending) | Sensor Measurement Dwell Segment | Pending<br>Pending | Proposed standalone segment for native sensor measurement-space data; extending baseline Dwell remains under evaluation. | Pending definition and registration; not implemented in S4S V1. No typed semantic model. |
| Not recorded | Maritime MTI Extension | Not recorded<br>Not recorded | Historical register entry incorporated into the Edition B baseline as the Maritime Mode segment; the register does not assign it a separate designation. | Incorporated Edition B capability: typed Maritime Mode read support with explicit conversion policy. |

Advanced Dwell is therefore an extension, not an Edition B baseline segment. The compendium states that it is incomplete by itself and must be accompanied by a baseline Dwell Segment. The remaining registered extensions likewise supplement or link to baseline packet, job, platform-location, dwell, or target-report content.

**Maritime lineage.** The Maritime MTI Extension was incorporated into Edition B as the Maritime Mode segment. It is therefore represented in the baseline Edition B table rather than treated as a separate designation 133 extension. S4S provides typed read support for Edition B Maritime Mode with an explicit conversion policy.

**Implementation boundary.** S4S may walk and preserve an unrecognized extension-controlled segment when its framing is structurally safe, but that behavior is not equivalent to decoding, validating, converting, filtering by extension fields, or generating the registered extension.
