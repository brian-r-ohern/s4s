// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include <array>
#include <cassert>
#include <variant>
#include <vector>
int main() {
  const std::array<std::uint8_t,32> raw = {0x31,0x31,0,0,0,127,0x55,0x53,5,0x55,0x53,0,0,129,0x54,0x65,0x73,0x74,0x20,0x44,0x61,0x74,0x61,0,0,0,0,1,0,0,0,1};
  auto h = stanag4607::PacketHeader::decode(raw);
  assert(h.version_id == "11"); assert(h.packet_size == 127); assert(h.nationality == "US");
  assert(h.security_classification_wire_value() == 5); assert(h.security_classification_system == "US");
  assert(h.security_code == 0); assert(h.exercise_indicator_wire_value() == 129);
  assert(h.platform_id == "Test Data"); assert(h.mission_id == 1); assert(h.job_id == 1); assert(h.raw == std::vector<std::uint8_t>(raw.begin(), raw.end()));
  auto unknown = raw; unknown[8]=250; unknown[13]=7;
  auto u = stanag4607::PacketHeader::decode(unknown);
  assert(std::holds_alternative<stanag4607::UnknownEnumValue>(u.security_classification));
  assert(u.security_classification_wire_value()==250); assert(u.exercise_indicator_wire_value()==7);
  assert(stanag4607::security_code_without_packet_security_indicator(0x0000u) == 0x0000u);
  assert(stanag4607::security_code_without_packet_security_indicator(0x8000u) == 0x0000u);
  assert(stanag4607::security_code_without_packet_security_indicator(0x8123u) == 0x0123u);
  assert(stanag4607::security_code_without_packet_security_indicator(0xC002u) == 0x4002u);
  auto embedded_nul = raw; embedded_nul[15]=0; embedded_nul[16]='X';
  auto normalized = stanag4607::PacketHeader::decode(embedded_nul);
  assert(normalized.platform_id == "T Xt Data");
}
