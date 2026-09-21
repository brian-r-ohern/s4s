// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "stanag4607/model.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace stanag4607 {
struct PacketTimeOrderStats {
  std::size_t packets{};
  std::size_t timestamped_packets{};
  std::size_t untimestamped_packets{};
  std::size_t reordered_packets{};
  bool changed{};
};

struct PacketReferenceDate { int year{}; unsigned month{}; unsigned day{}; };

enum class PacketTimestampProvenance {
  explicit_header, dwell, test_status, platform_location, maritime_mode,
  inherited_context, unresolved_default
};

struct PacketTimestampDerivationStats {
  std::size_t packets{}, explicit_headers{}, from_dwell{}, from_test_status{};
  std::size_t from_platform_location{}, from_maritime_mode{};
  std::size_t inherited_context{}, unresolved_default{}, conflicting_segment_times{};
};

std::vector<std::optional<PacketReferenceDate>> resolve_packet_reference_dates(
    const std::vector<Packet>& packets);

// A directly timestamped segment is authoritative. Untimed legacy packets
// inherit the nearest timestamp only within the same resolved
// Platform/Mission/Job/date context. Zero is used for unresolved packets only
// because Edition-B P15 is mandatory; provenance makes that explicit.
std::vector<std::uint32_t> derive_edition_b_packet_timestamps(
    const std::vector<Packet>& packets,
    std::vector<PacketTimestampProvenance>* provenance=nullptr,
    PacketTimestampDerivationStats* stats=nullptr);

std::string packet_timestamp_provenance_name(PacketTimestampProvenance value);

// Return packet indices in conservative, context-aware chronological order.
// Packets are reordered only among slots with the same framing, Platform ID,
// Mission ID, Job ID, and resolved date. Edition B prefers segment-level time
// and falls back to Packet Header time. Legacy editions use the applicable
// Mission epoch date plus segment-level time. Untimestamped packets retain their
// ordinal positions. The function never creates or splits segments.
std::vector<std::size_t> chronological_packet_order(const std::vector<Packet>& packets,
                                                    PacketTimeOrderStats* stats=nullptr);
}
