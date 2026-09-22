// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/primitives.hpp"

#include <stdexcept>

namespace stanag4607 {
namespace {
class Cursor {
 public:
  explicit Cursor(std::span<const std::uint8_t> data) : data_(data) {}
  std::span<const std::uint8_t> take(std::size_t width) {
    if (position_ + width > data_.size()) {
      throw std::invalid_argument("truncated Dwell Segment field");
    }
    auto result = data_.subspan(position_, width);
    position_ += width;
    return result;
  }
  std::uint64_t u(std::size_t width) { return decode_uint(take(width)); }
  std::int64_t s(std::size_t width) { return decode_int(take(width)); }
  [[nodiscard]] std::size_t position() const { return position_; }
 private:
  std::span<const std::uint8_t> data_;
  std::size_t position_{};
};

bool present(dwell_mask::Mask mask, dwell_mask::Mask field) {
  return dwell_mask::contains(mask, field);
}
double sa32(std::int64_t raw) { return decode_signed_binary_angle(raw, 32) / 2.0; }
double sa16(std::int64_t raw) { return decode_signed_binary_angle(raw, 16) / 2.0; }
double ba32(std::uint64_t raw) { return decode_unsigned_binary_angle(raw, 32); }
double ba16(std::uint64_t raw) { return decode_unsigned_binary_angle(raw, 16); }
} // namespace

DwellSegment decode_dwell_segment(std::span<const std::uint8_t> payload,
                                  bool strict, const std::string& version_id,
                                  const std::string& framing_family) {
  const bool edition_b = (!version_id.empty() && version_id[0] == '5') || (version_id.empty() && framing_family == "edition-b");
  if (payload.size() < 8) {
    throw std::invalid_argument("Dwell Segment requires an eight-byte existence mask");
  }
  Cursor c(payload);
  DwellSegment d;
  d.raw.assign(payload.begin(), payload.end());
  d.existence_mask = c.u(8);
  if (strict && (d.existence_mask & dwell_mask::spare_bits) != 0U) {
    throw std::invalid_argument("Dwell existence-mask spare bits must be zero");
  }
  const auto m = d.existence_mask;
  if (present(m,dwell_mask::d2_revisit_index)) d.revisit_index=static_cast<std::uint16_t>(c.u(2));
  if (present(m,dwell_mask::d3_dwell_index)) d.dwell_index=static_cast<std::uint16_t>(c.u(2));
  if (present(m,dwell_mask::d4_last_dwell_of_revisit)) { const auto v=c.u(1); if(strict && v>1) throw std::invalid_argument("invalid last-dwell flag"); d.last_dwell_of_revisit=(v!=0); }
  if (present(m,dwell_mask::d5_target_report_count)) d.target_report_count=static_cast<std::uint16_t>(c.u(2));
  if (present(m,dwell_mask::d6_dwell_time)) d.dwell_time_ms=static_cast<std::uint32_t>(c.u(4));
  if (present(m,dwell_mask::d7_sensor_position_latitude)) d.sensor_latitude_deg=sa32(c.s(4));
  if (present(m,dwell_mask::d8_sensor_position_longitude)) d.sensor_longitude_deg=ba32(c.u(4));
  if (present(m,dwell_mask::d9_sensor_position_altitude)) d.sensor_altitude_m=static_cast<double>(c.s(4))/100.0;
  if (present(m,dwell_mask::d10_latitude_scale_factor)) d.latitude_scale_deg=sa32(c.s(4));
  if (present(m,dwell_mask::d11_longitude_scale_factor)) d.longitude_scale_deg=ba32(c.u(4));
  if (present(m,dwell_mask::d12_sensor_position_uncertainty_along_track)) d.sensor_position_uncertainty_along_track_m=static_cast<double>(c.u(4))/100.0;
  if (present(m,dwell_mask::d13_sensor_position_uncertainty_cross_track)) d.sensor_position_uncertainty_cross_track_m=static_cast<double>(c.u(4))/100.0;
  if (present(m,dwell_mask::d14_sensor_position_uncertainty_altitude)) d.sensor_position_uncertainty_altitude_m=static_cast<double>(c.u(2))/10.0;
  if (present(m,dwell_mask::d15_sensor_track)) d.sensor_track_deg=ba16(c.u(2));
  if (present(m,dwell_mask::d16_sensor_speed)) d.sensor_speed_mps=static_cast<double>(c.u(4))/1000.0;
  if (present(m,dwell_mask::d17_sensor_vertical_velocity)) d.sensor_vertical_velocity_mps=static_cast<double>(c.s(1))/10.0;
  if (present(m,dwell_mask::d18_sensor_track_uncertainty)) d.sensor_track_uncertainty_deg=static_cast<std::uint8_t>(c.u(1));
  if (present(m,dwell_mask::d19_sensor_speed_uncertainty)) d.sensor_speed_uncertainty_mps=static_cast<double>(c.u(2))/1000.0;
  if (present(m,dwell_mask::d20_sensor_vertical_velocity_uncertainty)) d.sensor_vertical_velocity_uncertainty_mps=static_cast<double>(c.u(2))/100.0;
  if (present(m,dwell_mask::d21_platform_orientation_heading)) d.platform_heading_deg=ba16(c.u(2));
  if (present(m,dwell_mask::d22_platform_orientation_pitch)) d.platform_pitch_deg=sa16(c.s(2));
  if (present(m,dwell_mask::d23_platform_orientation_roll)) d.platform_roll_deg=sa16(c.s(2));
  if (present(m,dwell_mask::d24_dwell_area_center_latitude)) d.dwell_area_center_latitude_deg=sa32(c.s(4));
  if (present(m,dwell_mask::d25_dwell_area_center_longitude)) d.dwell_area_center_longitude_deg=ba32(c.u(4));
  if (present(m,dwell_mask::d26_dwell_area_range_half_extent)) d.dwell_area_range_half_extent_km=static_cast<double>(c.u(2))/128.0;
  if (present(m,dwell_mask::d27_dwell_area_dwell_angle_half_extent)) d.dwell_area_angle_half_extent_deg=ba16(c.u(2));
  if (present(m,dwell_mask::d28_sensor_orientation_heading)) d.sensor_orientation_heading_deg=ba16(c.u(2));
  if (present(m,dwell_mask::d29_sensor_orientation_pitch)) d.sensor_orientation_pitch_deg=sa16(c.s(2));
  if (present(m,dwell_mask::d30_sensor_orientation_roll)) d.sensor_orientation_roll_deg=sa16(c.s(2));
  if (present(m,dwell_mask::d31_minimum_detectable_velocity)) d.minimum_detectable_velocity_mps=static_cast<double>(c.u(1))/10.0;

  const auto count=d.target_report_count.value_or(0);
  d.target_reports.reserve(count);
  for (std::uint16_t index=0; index<count; ++index) {
    const auto start=c.position(); TargetReport t;
    if (present(m,dwell_mask::d32_1_mti_report_index)) t.mti_report_index=static_cast<std::uint16_t>(c.u(2));
    if (present(m,dwell_mask::d32_2_target_location_hi_res_latitude)) t.latitude_deg=sa32(c.s(4));
    if (present(m,dwell_mask::d32_3_target_location_hi_res_longitude)) t.longitude_deg=ba32(c.u(4));
    if (present(m,dwell_mask::d32_4_target_location_delta_latitude)) t.delta_latitude=static_cast<std::int16_t>(c.s(2));
    if (present(m,dwell_mask::d32_5_target_location_delta_longitude)) t.delta_longitude=static_cast<std::int16_t>(c.s(2));
    if (present(m,dwell_mask::d32_6_target_location_geodetic_height)) t.geodetic_height_m=edition_b ? static_cast<double>(c.s(4))/100.0 : static_cast<double>(c.s(2));
    if (present(m,dwell_mask::d32_7_target_velocity_line_of_sight_component)) t.line_of_sight_velocity_mps=static_cast<double>(c.s(2))/100.0;
    if (present(m,dwell_mask::d32_8_target_wrap_velocity)) t.wrap_velocity_mps=static_cast<double>(c.u(2))/100.0;
    if (present(m,dwell_mask::d32_9_target_snr)) t.snr_db=edition_b ? static_cast<double>(c.s(2))/100.0 : static_cast<double>(c.s(1));
    if (present(m,dwell_mask::d32_10_target_classification)) t.classification=static_cast<std::uint8_t>(c.u(1));
    if (present(m,dwell_mask::d32_11_target_classification_probability)) t.classification_probability_pct=static_cast<std::uint8_t>(c.u(1));
    if (present(m,dwell_mask::d32_12_target_measurement_uncertainty_slant_range)) t.slant_range_uncertainty_m=static_cast<double>(c.u(2))/100.0;
    if (present(m,dwell_mask::d32_13_target_measurement_uncertainty_cross_range)) t.cross_range_uncertainty_m=static_cast<double>(c.u(2))/10.0;
    if (present(m,dwell_mask::d32_14_target_measurement_uncertainty_height)) t.height_uncertainty_m=static_cast<std::uint8_t>(c.u(1));
    if (present(m,dwell_mask::d32_15_target_measurement_uncertainty_radial_velocity)) t.radial_velocity_uncertainty_mps=static_cast<double>(c.u(2))/100.0;
    if (present(m,dwell_mask::d32_16_truth_tag_application)) t.truth_tag_application=static_cast<std::uint8_t>(c.u(1));
    if (present(m,dwell_mask::d32_17_truth_tag_entity)) t.truth_tag_entity=static_cast<std::uint32_t>(c.u(4));
    if (present(m,dwell_mask::d32_18_target_radar_cross_section)) t.radar_cross_section_dbsm=edition_b ? static_cast<double>(c.s(2))/100.0 : static_cast<double>(c.s(1))/2.0;
    if (!t.latitude_deg && t.delta_latitude && d.latitude_scale_deg && d.dwell_area_center_latitude_deg)
      t.latitude_deg=*d.dwell_area_center_latitude_deg + static_cast<double>(*t.delta_latitude)*(*d.latitude_scale_deg);
    if (!t.longitude_deg && t.delta_longitude && d.longitude_scale_deg && d.dwell_area_center_longitude_deg) {
      auto value=*d.dwell_area_center_longitude_deg + static_cast<double>(*t.delta_longitude)*(*d.longitude_scale_deg);
      while(value<0) value+=360.0; while(value>=360.0) value-=360.0; t.longitude_deg=value;
    }
    t.raw.assign(payload.begin()+static_cast<std::ptrdiff_t>(start), payload.begin()+static_cast<std::ptrdiff_t>(c.position()));
    d.target_reports.push_back(std::move(t));
  }
  if (strict && c.position()!=payload.size()) throw std::invalid_argument("unconsumed Dwell Segment payload bytes");
  return d;
}
} // namespace stanag4607
