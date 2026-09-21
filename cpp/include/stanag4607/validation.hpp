// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "stanag4607/model.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace stanag4607 {
struct ValidationIssue {
  std::string severity{"warning"};
  std::string code;
  std::string field_id;
  std::string field_name;
  std::string message;
  std::size_t packet_index{};
  std::size_t segment_index{};
  std::uint64_t offset{};
};

std::vector<ValidationIssue> validate_packet(const Packet& packet, std::size_t packet_index = 0);
std::vector<ValidationIssue> validate_packets(const std::vector<Packet>& packets);
std::string exercise_indicator_name(std::uint8_t value);
}
