// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/dwell.hpp"
#include "stanag4607/model.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iterator>
#include <vector>

int main() {
  std::ifstream input("test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607", std::ios::binary);
  std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
  auto packets=stanag4607::read_packets(bytes);
  bool first=true, found_targets=false;
  for (const auto& packet: packets) for (const auto& segment: packet.segments) {
    if (segment.header.segment_type_wire_value()!=2) continue;
    auto dwell=stanag4607::decode_dwell_segment(segment.payload);
    if (first) {
      assert(dwell.existence_mask==0xff3fffff9ffe0000ULL);
      assert(dwell.dwell_time_ms==28802150U);
      assert(std::abs(*dwell.sensor_latitude_deg-40.211052)<1e-6);
      assert(std::abs(*dwell.sensor_altitude_m-4266.88)<1e-6);
      first=false;
    }
    if (!found_targets && !dwell.target_reports.empty()) {
      const auto& target=dwell.target_reports.front();
      assert(std::abs(*target.latitude_deg-40.704068)<1e-6);
      assert(std::abs(*target.line_of_sight_velocity_mps-14.12)<1e-6);
      found_targets=true;
    }
  }
  assert(found_targets);
}
