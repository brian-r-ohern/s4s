// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace stanag4607 {

struct TargetReport {
  std::optional<std::uint16_t> mti_report_index;
  std::optional<double> latitude_deg;
  std::optional<double> longitude_deg;
  std::optional<std::int16_t> delta_latitude;
  std::optional<std::int16_t> delta_longitude;
  std::optional<double> geodetic_height_m;
  std::optional<double> line_of_sight_velocity_mps;
  std::optional<double> wrap_velocity_mps;
  std::optional<double> snr_db;
  std::optional<std::uint8_t> classification;
  std::optional<std::uint8_t> classification_probability_pct;
  std::optional<double> slant_range_uncertainty_m;
  std::optional<double> cross_range_uncertainty_m;
  std::optional<std::uint8_t> height_uncertainty_m;
  std::optional<double> radial_velocity_uncertainty_mps;
  std::optional<std::uint8_t> truth_tag_application;
  std::optional<std::uint32_t> truth_tag_entity;
  std::optional<double> radar_cross_section_dbsm;
  std::vector<std::uint8_t> raw;
};

struct DwellSegment {
  std::uint64_t existence_mask{};
  std::optional<std::uint16_t> revisit_index;
  std::optional<std::uint16_t> dwell_index;
  std::optional<bool> last_dwell_of_revisit;
  std::optional<std::uint16_t> target_report_count;
  std::optional<std::uint32_t> dwell_time_ms;
  std::optional<double> sensor_latitude_deg;
  std::optional<double> sensor_longitude_deg;
  std::optional<double> sensor_altitude_m;
  std::optional<double> latitude_scale_deg;
  std::optional<double> longitude_scale_deg;
  std::optional<double> sensor_position_uncertainty_along_track_m;
  std::optional<double> sensor_position_uncertainty_cross_track_m;
  std::optional<double> sensor_position_uncertainty_altitude_m;
  std::optional<double> sensor_track_deg;
  std::optional<double> sensor_speed_mps;
  std::optional<double> sensor_vertical_velocity_mps;
  std::optional<std::uint8_t> sensor_track_uncertainty_deg;
  std::optional<double> sensor_speed_uncertainty_mps;
  std::optional<double> sensor_vertical_velocity_uncertainty_mps;
  std::optional<double> platform_heading_deg;
  std::optional<double> platform_pitch_deg;
  std::optional<double> platform_roll_deg;
  std::optional<double> dwell_area_center_latitude_deg;
  std::optional<double> dwell_area_center_longitude_deg;
  std::optional<double> dwell_area_range_half_extent_km;
  std::optional<double> dwell_area_angle_half_extent_deg;
  std::optional<double> sensor_orientation_heading_deg;
  std::optional<double> sensor_orientation_pitch_deg;
  std::optional<double> sensor_orientation_roll_deg;
  std::optional<double> minimum_detectable_velocity_mps;
  std::vector<TargetReport> target_reports;
  std::vector<std::uint8_t> raw;
};

DwellSegment decode_dwell_segment(std::span<const std::uint8_t> payload,
                                  bool strict = true,
                                  const std::string& version_id = "",
                                  const std::string& framing_family = "legacy");

} // namespace stanag4607
