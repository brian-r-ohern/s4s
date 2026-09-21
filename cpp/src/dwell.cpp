// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/dwell.hpp"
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

bool present(std::uint64_t mask, unsigned bit) { return get_bit(mask, bit); }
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
  if (strict && (d.existence_mask & 0xffffU) != 0U) {
    throw std::invalid_argument("Dwell existence-mask spare bits must be zero");
  }
  const auto m = d.existence_mask;
  if (present(m,63)) d.revisit_index=static_cast<std::uint16_t>(c.u(2));
  if (present(m,62)) d.dwell_index=static_cast<std::uint16_t>(c.u(2));
  if (present(m,61)) { const auto v=c.u(1); if(strict && v>1) throw std::invalid_argument("invalid last-dwell flag"); d.last_dwell_of_revisit=(v!=0); }
  if (present(m,60)) d.target_report_count=static_cast<std::uint16_t>(c.u(2));
  if (present(m,59)) d.dwell_time_ms=static_cast<std::uint32_t>(c.u(4));
  if (present(m,58)) d.sensor_latitude_deg=sa32(c.s(4));
  if (present(m,57)) d.sensor_longitude_deg=ba32(c.u(4));
  if (present(m,56)) d.sensor_altitude_m=static_cast<double>(c.s(4))/100.0;
  if (present(m,55)) d.latitude_scale_deg=sa32(c.s(4));
  if (present(m,54)) d.longitude_scale_deg=ba32(c.u(4));
  if (present(m,53)) d.sensor_position_uncertainty_along_track_m=static_cast<double>(c.u(4))/100.0;
  if (present(m,52)) d.sensor_position_uncertainty_cross_track_m=static_cast<double>(c.u(4))/100.0;
  if (present(m,51)) d.sensor_position_uncertainty_altitude_m=static_cast<double>(c.u(2))/10.0;
  if (present(m,50)) d.sensor_track_deg=ba16(c.u(2));
  if (present(m,49)) d.sensor_speed_mps=static_cast<double>(c.u(4))/1000.0;
  if (present(m,48)) d.sensor_vertical_velocity_mps=static_cast<double>(c.s(1))/10.0;
  if (present(m,47)) d.sensor_track_uncertainty_deg=static_cast<std::uint8_t>(c.u(1));
  if (present(m,46)) d.sensor_speed_uncertainty_mps=static_cast<double>(c.u(2))/1000.0;
  if (present(m,45)) d.sensor_vertical_velocity_uncertainty_mps=static_cast<double>(c.u(2))/100.0;
  if (present(m,44)) d.platform_heading_deg=ba16(c.u(2));
  if (present(m,43)) d.platform_pitch_deg=sa16(c.s(2));
  if (present(m,42)) d.platform_roll_deg=sa16(c.s(2));
  if (present(m,41)) d.dwell_area_center_latitude_deg=sa32(c.s(4));
  if (present(m,40)) d.dwell_area_center_longitude_deg=ba32(c.u(4));
  if (present(m,39)) d.dwell_area_range_half_extent_km=static_cast<double>(c.u(2))/128.0;
  if (present(m,38)) d.dwell_area_angle_half_extent_deg=ba16(c.u(2));
  if (present(m,37)) d.sensor_orientation_heading_deg=ba16(c.u(2));
  if (present(m,36)) d.sensor_orientation_pitch_deg=sa16(c.s(2));
  if (present(m,35)) d.sensor_orientation_roll_deg=sa16(c.s(2));
  if (present(m,34)) d.minimum_detectable_velocity_mps=static_cast<double>(c.u(1))/10.0;

  const auto count=d.target_report_count.value_or(0);
  d.target_reports.reserve(count);
  for (std::uint16_t index=0; index<count; ++index) {
    const auto start=c.position(); TargetReport t;
    if (present(m,33)) t.mti_report_index=static_cast<std::uint16_t>(c.u(2));
    if (present(m,32)) t.latitude_deg=sa32(c.s(4));
    if (present(m,31)) t.longitude_deg=ba32(c.u(4));
    if (present(m,30)) t.delta_latitude=static_cast<std::int16_t>(c.s(2));
    if (present(m,29)) t.delta_longitude=static_cast<std::int16_t>(c.s(2));
    if (present(m,28)) t.geodetic_height_m=edition_b ? static_cast<double>(c.s(4))/100.0 : static_cast<double>(c.s(2));
    if (present(m,27)) t.line_of_sight_velocity_mps=static_cast<double>(c.s(2))/100.0;
    if (present(m,26)) t.wrap_velocity_mps=static_cast<double>(c.u(2))/100.0;
    if (present(m,25)) t.snr_db=edition_b ? static_cast<double>(c.s(2))/100.0 : static_cast<double>(c.s(1));
    if (present(m,24)) t.classification=static_cast<std::uint8_t>(c.u(1));
    if (present(m,23)) t.classification_probability_pct=static_cast<std::uint8_t>(c.u(1));
    if (present(m,22)) t.slant_range_uncertainty_m=static_cast<double>(c.u(2))/100.0;
    if (present(m,21)) t.cross_range_uncertainty_m=static_cast<double>(c.u(2))/10.0;
    if (present(m,20)) t.height_uncertainty_m=static_cast<std::uint8_t>(c.u(1));
    if (present(m,19)) t.radial_velocity_uncertainty_mps=static_cast<double>(c.u(2))/100.0;
    if (present(m,18)) t.truth_tag_application=static_cast<std::uint8_t>(c.u(1));
    if (present(m,17)) t.truth_tag_entity=static_cast<std::uint32_t>(c.u(4));
    if (present(m,16)) t.radar_cross_section_dbsm=edition_b ? static_cast<double>(c.s(2))/100.0 : static_cast<double>(c.s(1))/2.0;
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
