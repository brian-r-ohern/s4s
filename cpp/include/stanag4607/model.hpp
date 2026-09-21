// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace stanag4607 {
inline constexpr std::size_t legacy_packet_header_size = 32;
inline constexpr std::size_t edition_b_packet_header_size = 48;
inline constexpr std::size_t segment_header_size = 5;
inline constexpr std::uint16_t packet_security_indicator_mask = 0x8000u;
[[nodiscard]] inline constexpr std::uint16_t security_code_without_packet_security_indicator(std::uint16_t code) noexcept { return static_cast<std::uint16_t>(code & static_cast<std::uint16_t>(~packet_security_indicator_mask)); }

enum class SecurityClassification : std::uint8_t { TopSecret=1, Secret=2, Confidential=3, Restricted=4, Unclassified=5 };
enum class ExerciseIndicator : std::uint8_t {
  OperationReal=0, OperationSimulated=1, OperationSynthesized=2,
  ExerciseReal=128, ExerciseSimulated=129, ExerciseSynthesized=130,
  Operational=128, Exercise=129 // compatibility aliases retained throughout the V1 line
};
enum class SegmentType : std::uint8_t {
  Mission=1,Dwell=2,Hrr=3,RangeDoppler=4,JobDefinition=5,FreeText=6,
  LowReflectivityIndex=7,Group=8,AttachedTarget=9,TestAndStatus=10,SystemSpecific=11,
  ProcessingHistory=12,PlatformLocation=13,JobRequest=101,JobAcknowledge=102,PacketSecurity=103
};
struct UnknownEnumValue { std::uint8_t value{}; };
using SecurityClassificationValue=std::variant<SecurityClassification,UnknownEnumValue>;
using ExerciseIndicatorValue=std::variant<ExerciseIndicator,UnknownEnumValue>;
using SegmentTypeValue=std::variant<SegmentType,UnknownEnumValue>;

struct DecodeIssue { std::string severity; std::string code; std::string message; std::uint64_t offset{}; };

struct PacketHeader {
  std::string version_id; std::uint32_t packet_size{}; std::string nationality;
  SecurityClassificationValue security_classification; std::string security_classification_system;
  std::uint16_t security_code{}; ExerciseIndicatorValue exercise_indicator; std::string platform_id;
  std::uint32_t mission_id{}; std::uint32_t job_id{};
  std::string framing_family{"legacy"}; std::size_t header_size{legacy_packet_header_size};
  std::optional<std::uint16_t> reference_year; std::optional<std::uint8_t> reference_month;
  std::optional<std::uint8_t> reference_day; std::optional<std::uint32_t> timestamp_ms;
  std::vector<std::uint8_t> raw; std::vector<DecodeIssue> issues;
  static PacketHeader decode(std::span<const std::uint8_t> bytes);
  [[nodiscard]] std::uint8_t security_classification_wire_value() const;
  [[nodiscard]] std::uint8_t exercise_indicator_wire_value() const;
};

struct SegmentHeader {
  SegmentTypeValue segment_type; std::uint32_t segment_size{}; std::vector<std::uint8_t> raw;
  static SegmentHeader decode(std::span<const std::uint8_t> bytes);
  [[nodiscard]] std::uint8_t segment_type_wire_value() const;
};
struct Segment { SegmentHeader header; std::vector<std::uint8_t> payload; std::uint64_t offset{}; std::vector<std::uint8_t> raw; [[nodiscard]] std::uint64_t end_offset() const{return offset+header.segment_size;} };
struct Packet { PacketHeader header; std::vector<Segment> segments; std::uint64_t offset{}; std::vector<std::uint8_t> raw; std::string decode_status{"complete"}; std::vector<DecodeIssue> issues; [[nodiscard]] std::uint64_t end_offset() const{return offset+header.packet_size;} };

[[nodiscard]] bool has_edition_b_sync(std::span<const std::uint8_t> bytes);
[[nodiscard]] std::string segment_type_name(const std::string& version_id, std::uint8_t type, const std::string& framing_family);
std::vector<Segment> walk_segments(std::span<const std::uint8_t> body,std::uint64_t packet_offset=0,std::size_t header_size=legacy_packet_header_size);
std::vector<Packet> read_packets(std::span<const std::uint8_t> bytes);
}
