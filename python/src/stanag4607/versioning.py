# SPDX-License-Identifier: Apache-2.0
from __future__ import annotations
from dataclasses import dataclass

LEGACY_HEADER_SIZE = 32
EDITION_B_HEADER_SIZE = 48
SYNC_PATTERN = b"NATO4607"

@dataclass(frozen=True, slots=True)
class VersionInfo:
    version_id: str
    edition_number: int | None
    edition_name: str
    version_number: int | None
    framing_family: str
    supported: bool


def identify_version(version_id: str, *, framing_family: str | None = None) -> VersionInfo:
    if len(version_id) == 2 and version_id.isdigit():
        edition = int(version_id[0])
        version = int(version_id[1])
    else:
        edition = version = None
    if framing_family is None:
        framing_family = "edition-b" if edition is not None and edition >= 5 else "legacy"
    names = {1: "Edition 1", 2: "Edition 2", 3: "Edition 3", 4: "Edition A", 5: "Edition B"}
    name = names.get(edition, f"Edition {edition}" if edition is not None else "Unknown edition")
    supported = (framing_family == "legacy" and edition in {1,2,3,4}) or (framing_family == "edition-b" and edition == 5)
    return VersionInfo(version_id, edition, name, version, framing_family, supported)


def segment_type_name(version_id: str, value: int, framing_family: str = "legacy") -> str:
    if framing_family == "edition-b" or version_id.startswith("5"):
        names = {
            1:"MISSION",2:"DWELL",3:"HRR",4:"MARITIME_MODE",5:"JOB_DEFINITION",
            6:"FREE_TEXT",7:"TEST_AND_STATUS",8:"PROCESSING_HISTORY",9:"PLATFORM_LOCATION",
            101:"JOB_REQUEST",102:"JOB_ACKNOWLEDGE",103:"PACKET_SECURITY",
        }
    else:
        names = {
            1:"MISSION",2:"DWELL",3:"HRR",4:"RANGE_DOPPLER",5:"JOB_DEFINITION",6:"FREE_TEXT",
            7:"LOW_REFLECTIVITY_INDEX",8:"GROUP",9:"ATTACHED_TARGET",10:"TEST_AND_STATUS",
            11:"SYSTEM_SPECIFIC",12:"PROCESSING_HISTORY",13:"PLATFORM_LOCATION",
            101:"JOB_REQUEST",102:"JOB_ACKNOWLEDGE",
        }
    return names.get(value, str(value))
