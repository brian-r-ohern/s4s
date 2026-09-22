// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/primitives.hpp"
#include "stanag4607/segments.hpp"
#include "stanag4607/writer.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace {
template <typename T, std::size_t N>
consteval bool descending_bits(const std::array<T,N>& fields, unsigned first_bit) {
  for (std::size_t i=0;i<N;++i)
    if (fields[i] != (T{1} << (first_bit-static_cast<unsigned>(i)))) return false;
  return true;
}

template <typename F>
bool throws_invalid_argument(F&& call) {
  try { call(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

void append(std::vector<std::uint8_t>& destination,
            const std::vector<std::uint8_t>& source) {
  destination.insert(destination.end(),source.begin(),source.end());
}
}

int main() {
  using namespace stanag4607;

  constexpr std::array dwell_fields{
    dwell_mask::d2_revisit_index,dwell_mask::d3_dwell_index,dwell_mask::d4_last_dwell_of_revisit,
    dwell_mask::d5_target_report_count,dwell_mask::d6_dwell_time,dwell_mask::d7_sensor_position_latitude,
    dwell_mask::d8_sensor_position_longitude,dwell_mask::d9_sensor_position_altitude,dwell_mask::d10_latitude_scale_factor,
    dwell_mask::d11_longitude_scale_factor,dwell_mask::d12_sensor_position_uncertainty_along_track,
    dwell_mask::d13_sensor_position_uncertainty_cross_track,dwell_mask::d14_sensor_position_uncertainty_altitude,
    dwell_mask::d15_sensor_track,dwell_mask::d16_sensor_speed,dwell_mask::d17_sensor_vertical_velocity,
    dwell_mask::d18_sensor_track_uncertainty,dwell_mask::d19_sensor_speed_uncertainty,
    dwell_mask::d20_sensor_vertical_velocity_uncertainty,dwell_mask::d21_platform_orientation_heading,
    dwell_mask::d22_platform_orientation_pitch,dwell_mask::d23_platform_orientation_roll,
    dwell_mask::d24_dwell_area_center_latitude,dwell_mask::d25_dwell_area_center_longitude,
    dwell_mask::d26_dwell_area_range_half_extent,dwell_mask::d27_dwell_area_dwell_angle_half_extent,
    dwell_mask::d28_sensor_orientation_heading,dwell_mask::d29_sensor_orientation_pitch,
    dwell_mask::d30_sensor_orientation_roll,dwell_mask::d31_minimum_detectable_velocity,
    dwell_mask::d32_1_mti_report_index,dwell_mask::d32_2_target_location_hi_res_latitude,
    dwell_mask::d32_3_target_location_hi_res_longitude,dwell_mask::d32_4_target_location_delta_latitude,
    dwell_mask::d32_5_target_location_delta_longitude,dwell_mask::d32_6_target_location_geodetic_height,
    dwell_mask::d32_7_target_velocity_line_of_sight_component,dwell_mask::d32_8_target_wrap_velocity,
    dwell_mask::d32_9_target_snr,dwell_mask::d32_10_target_classification,
    dwell_mask::d32_11_target_classification_probability,dwell_mask::d32_12_target_measurement_uncertainty_slant_range,
    dwell_mask::d32_13_target_measurement_uncertainty_cross_range,dwell_mask::d32_14_target_measurement_uncertainty_height,
    dwell_mask::d32_15_target_measurement_uncertainty_radial_velocity,dwell_mask::d32_16_truth_tag_application,
    dwell_mask::d32_17_truth_tag_entity,dwell_mask::d32_18_target_radar_cross_section
  };
  static_assert(descending_bits(dwell_fields,63));
  static_assert(dwell_mask::named_fields==0xffffffffffff0000ULL);
  static_assert(dwell_mask::spare_bits==0x000000000000ffffULL);
  constexpr auto precision_targeting_v12 =
    dwell_mask::d2_revisit_index|dwell_mask::d3_dwell_index|dwell_mask::d4_last_dwell_of_revisit|
    dwell_mask::d5_target_report_count|dwell_mask::d6_dwell_time|dwell_mask::d7_sensor_position_latitude|
    dwell_mask::d8_sensor_position_longitude|dwell_mask::d9_sensor_position_altitude|
    dwell_mask::d12_sensor_position_uncertainty_along_track|dwell_mask::d13_sensor_position_uncertainty_cross_track|
    dwell_mask::d14_sensor_position_uncertainty_altitude|dwell_mask::d15_sensor_track|dwell_mask::d16_sensor_speed|
    dwell_mask::d17_sensor_vertical_velocity|dwell_mask::d18_sensor_track_uncertainty|
    dwell_mask::d19_sensor_speed_uncertainty|dwell_mask::d20_sensor_vertical_velocity_uncertainty|
    dwell_mask::d21_platform_orientation_heading|dwell_mask::d22_platform_orientation_pitch|
    dwell_mask::d23_platform_orientation_roll|dwell_mask::d24_dwell_area_center_latitude|
    dwell_mask::d25_dwell_area_center_longitude|dwell_mask::d26_dwell_area_range_half_extent|
    dwell_mask::d27_dwell_area_dwell_angle_half_extent|dwell_mask::d28_sensor_orientation_heading|
    dwell_mask::d29_sensor_orientation_pitch|dwell_mask::d30_sensor_orientation_roll|
    dwell_mask::d31_minimum_detectable_velocity|dwell_mask::d32_1_mti_report_index|
    dwell_mask::d32_2_target_location_hi_res_latitude|dwell_mask::d32_3_target_location_hi_res_longitude|
    dwell_mask::d32_6_target_location_geodetic_height|dwell_mask::d32_7_target_velocity_line_of_sight_component|
    dwell_mask::d32_8_target_wrap_velocity|dwell_mask::d32_9_target_snr|
    dwell_mask::d32_10_target_classification|dwell_mask::d32_11_target_classification_probability|
    dwell_mask::d32_12_target_measurement_uncertainty_slant_range|
    dwell_mask::d32_13_target_measurement_uncertainty_cross_range|
    dwell_mask::d32_14_target_measurement_uncertainty_height|
    dwell_mask::d32_15_target_measurement_uncertainty_radial_velocity|
    dwell_mask::d32_16_truth_tag_application|dwell_mask::d32_17_truth_tag_entity;
  static_assert(precision_targeting_v12==0xff3fffff9ffe0000ULL);
  static_assert((precision_targeting_v12|dwell_mask::d32_18_target_radar_cross_section)==0xff3fffff9fff0000ULL);
  constexpr auto situation_awareness =
    dwell_mask::d2_revisit_index|dwell_mask::d3_dwell_index|dwell_mask::d4_last_dwell_of_revisit|
    dwell_mask::d5_target_report_count|dwell_mask::d6_dwell_time|dwell_mask::d7_sensor_position_latitude|
    dwell_mask::d8_sensor_position_longitude|dwell_mask::d9_sensor_position_altitude|
    dwell_mask::d10_latitude_scale_factor|dwell_mask::d11_longitude_scale_factor|
    dwell_mask::d15_sensor_track|dwell_mask::d16_sensor_speed|dwell_mask::d17_sensor_vertical_velocity|
    dwell_mask::d21_platform_orientation_heading|dwell_mask::d22_platform_orientation_pitch|
    dwell_mask::d23_platform_orientation_roll|dwell_mask::d24_dwell_area_center_latitude|
    dwell_mask::d25_dwell_area_center_longitude|dwell_mask::d26_dwell_area_range_half_extent|
    dwell_mask::d27_dwell_area_dwell_angle_half_extent|dwell_mask::d32_1_mti_report_index|
    dwell_mask::d32_4_target_location_delta_latitude|dwell_mask::d32_5_target_location_delta_longitude|
    dwell_mask::d32_16_truth_tag_application|dwell_mask::d32_17_truth_tag_entity;
  static_assert(situation_awareness==0xffc71fc260060000ULL);

  constexpr std::array job_fields{
    job_definition_mask::j2_job_id,job_definition_mask::j3_sensor_type,job_definition_mask::j4_sensor_model,
    job_definition_mask::j5_target_filtering_flag,job_definition_mask::j6_priority,
    job_definition_mask::j7_bounding_area_latitude_1,job_definition_mask::j8_bounding_area_longitude_1,
    job_definition_mask::j9_bounding_area_latitude_2,job_definition_mask::j10_bounding_area_longitude_2,
    job_definition_mask::j11_bounding_area_latitude_3,job_definition_mask::j12_bounding_area_longitude_3,
    job_definition_mask::j13_bounding_area_latitude_4,job_definition_mask::j14_bounding_area_longitude_4,
    job_definition_mask::j15_radar_mode,job_definition_mask::j16_nominal_revisit_interval,
    job_definition_mask::j17_position_uncertainty_along_track,job_definition_mask::j18_position_uncertainty_cross_track,
    job_definition_mask::j19_position_uncertainty_altitude,job_definition_mask::j20_track_heading_uncertainty,
    job_definition_mask::j21_sensor_speed_uncertainty,job_definition_mask::j22_slant_range_standard_deviation,
    job_definition_mask::j23_cross_range_standard_deviation,job_definition_mask::j24_target_velocity_los_standard_deviation,
    job_definition_mask::j25_minimum_detectable_velocity,job_definition_mask::j26_detection_probability,
    job_definition_mask::j27_false_alarm_density,job_definition_mask::j28_terrain_elevation_model,
    job_definition_mask::j29_geoid_model
  };
  static_assert(descending_bits(job_fields,31));
  static_assert(job_definition_mask::mandatory_fields==0xfffe0000U);
  static_assert(job_definition_mask::optional_fields==0x0001fff0U);
  static_assert(job_definition_mask::spare_bits==0x0000000fU);
  static_assert((job_definition_mask::mandatory_fields&job_definition_mask::j2_job_id)!=0);
  static_assert((job_definition_mask::mandatory_fields&job_definition_mask::j16_nominal_revisit_interval)!=0);
  static_assert((job_definition_mask::mandatory_fields&job_definition_mask::j17_position_uncertainty_along_track)==0);

  constexpr std::array hrr_scalar_fields{
    hrr_mask::h2_revisit_index,hrr_mask::h3_dwell_index,hrr_mask::h4_last_dwell_of_revisit,
    hrr_mask::h5_mti_report_index,hrr_mask::h6_number_target_scatterers,hrr_mask::h7_number_range_samples,
    hrr_mask::h8_number_doppler_samples,hrr_mask::h9_mean_clutter_power,hrr_mask::h10_detection_threshold,
    hrr_mask::h11_range_resolution,hrr_mask::h12_range_bin_spacing,hrr_mask::h13_doppler_resolution,
    hrr_mask::h14_doppler_bin_spacing,hrr_mask::h15_center_frequency,hrr_mask::h16_compression_type,
    hrr_mask::h17_range_weighting_type,hrr_mask::h18_doppler_weighting_type,hrr_mask::h19_maximum_pixel_power,
    hrr_mask::h20_maximum_rcs,hrr_mask::h21_range_of_origin,hrr_mask::h22_doppler_of_origin,
    hrr_mask::h23_hrr_type,hrr_mask::h24_processing_mask,hrr_mask::h25_magnitude_bytes,
    hrr_mask::h26_phase_bytes,hrr_mask::h27_range_extent_pixels,hrr_mask::h28_range_to_nearest_edge,
    hrr_mask::h29_zero_velocity_bin_index,hrr_mask::h30_target_radial_electrical_length,
    hrr_mask::h31_electrical_length_uncertainty
  };
  constexpr std::array hrr_record_fields{hrr_mask::h34_1_magnitude,hrr_mask::h34_2_phase,
    hrr_mask::h34_3_range_index,hrr_mask::h34_4_doppler_index};
  static_assert(descending_bits(hrr_scalar_fields,39));
  static_assert(descending_bits(hrr_record_fields,9));
  static_assert(hrr_mask::h32_packet_index_edition_b==(hrr_mask::Mask{1}<<5));
  static_assert(hrr_mask::h33_total_packets_edition_b==(hrr_mask::Mask{1}<<4));
  static_assert(hrr_mask::spare_bits_legacy==0x3fULL);
  static_assert(hrr_mask::spare_bits_edition_b==0x0fULL);

  constexpr std::array maritime_fields{
    maritime_mode_mask::mm2_revisit_index,maritime_mode_mask::mm3_dwell_index,
    maritime_mode_mask::mm4_mti_report_index,maritime_mode_mask::mm5_dwell_time,
    maritime_mode_mask::mm6_target_length,maritime_mode_mask::mm7_target_width,
    maritime_mode_mask::mm8_ship_type,maritime_mode_mask::mm9_ship_type_probability,
    maritime_mode_mask::mm10_location_type,maritime_mode_mask::mm11_shoreline_database,
    maritime_mode_mask::mm12_crv_screening_enabled,maritime_mode_mask::mm13_crv_range_batches,
    maritime_mode_mask::mm14_average_crv,maritime_mode_mask::mm15_sea_state,
    maritime_mode_mask::mm16_wind_direction,maritime_mode_mask::mm17_wind_speed_code,
    maritime_mode_mask::mm18_wave_direction,maritime_mode_mask::mm19_wave_height,
    maritime_mode_mask::mm20_wave_velocity,maritime_mode_mask::mm21_extension_flag,
    maritime_mode_mask::mm22_1_report_index,maritime_mode_mask::mm22_2_range_batch_size,
    maritime_mode_mask::mm22_3_notch_half_width,maritime_mode_mask::mm22_4_radial_velocity
  };
  static_assert(descending_bits(maritime_fields,31));
  static_assert(maritime_mode_mask::named_fields==0xffffff00U);
  static_assert(maritime_mode_mask::spare_bits==0x000000ffU);

  auto selected=dwell_mask::with(dwell_mask::d5_target_report_count,dwell_mask::d32_10_target_classification);
  assert(dwell_mask::contains(selected,dwell_mask::d5_target_report_count));
  selected=dwell_mask::without(selected,dwell_mask::d5_target_report_count);
  assert(!dwell_mask::contains(selected,dwell_mask::d5_target_report_count));

  DwellSegment dwell;
  dwell.existence_mask=dwell_mask::d5_target_report_count|dwell_mask::d32_10_target_classification;
  dwell.target_report_count=2;
  dwell.target_reports={TargetReport{},TargetReport{}};
  dwell.target_reports[0].classification=3;
  dwell.target_reports[1].classification=7;
  const auto wire=encode_dwell_segment(dwell,"40",false);
  const auto decoded=decode_dwell_segment(wire,true,"40","legacy");
  assert(decoded.target_reports.size()==2);
  assert(decoded.target_reports[0].classification==3);
  assert(decoded.target_reports[1].classification==7);

  std::vector<std::uint8_t> job_payload;
  append(job_payload,encode_uint(job_definition_mask::j7_bounding_area_latitude_1|
                                 job_definition_mask::j8_bounding_area_longitude_1|
                                 job_definition_mask::j9_bounding_area_latitude_2|
                                 job_definition_mask::j10_bounding_area_longitude_2,4));
  append(job_payload,encode_int(0,4)); append(job_payload,encode_uint(0,4));
  append(job_payload,encode_int(0,4)); append(job_payload,encode_uint(0,4));
  const auto job=decode_job_definition_segment(job_payload,true,true);
  assert(job.bounding_area.size()==2);

  const auto hrr_fields = hrr_mask::h6_number_target_scatterers|hrr_mask::h23_hrr_type|
                          hrr_mask::h25_magnitude_bytes|hrr_mask::h26_phase_bytes|
                          hrr_mask::h34_1_magnitude|hrr_mask::h34_2_phase|
                          hrr_mask::h34_3_range_index|hrr_mask::h34_4_doppler_index|
                          hrr_mask::h32_packet_index_edition_b|hrr_mask::h33_total_packets_edition_b;
  std::vector<std::uint8_t> hrr_payload;
  append(hrr_payload,encode_uint(hrr_fields,5));
  append(hrr_payload,encode_uint(2,4));
  append(hrr_payload,encode_uint(3,1));
  append(hrr_payload,encode_uint(1,1));
  append(hrr_payload,encode_uint(1,1));
  append(hrr_payload,encode_uint(1,2));
  append(hrr_payload,encode_uint(1,2));
  for (unsigned i=0;i<2;++i) {
    append(hrr_payload,encode_uint(10+i,1));
    append(hrr_payload,encode_uint(20+i,1));
    append(hrr_payload,encode_uint(30+i,2));
    append(hrr_payload,encode_uint(40+i,2));
  }
  const auto hrr=decode_hrr_segment(hrr_payload,true,true);
  assert(hrr.packet_index==1&&hrr.total_packets==1&&hrr.scatterers.size()==2);
  assert(hrr.scatterers[1].phase_raw==21&&hrr.scatterers[1].range_index==31&&hrr.scatterers[1].doppler_index==41);

  std::vector<std::uint8_t> hrr_without_magnitude;
  append(hrr_without_magnitude,encode_uint(hrr_mask::h6_number_target_scatterers|
                                           hrr_mask::h23_hrr_type|
                                           hrr_mask::h34_3_range_index,5));
  append(hrr_without_magnitude,encode_uint(1,4));
  append(hrr_without_magnitude,encode_uint(3,1));
  append(hrr_without_magnitude,encode_uint(77,2));
  assert(throws_invalid_argument([&]{decode_hrr_segment(hrr_without_magnitude,true,true);}));

  std::vector<std::uint8_t> maritime_payload;
  append(maritime_payload,encode_uint(maritime_mode_mask::complete_clutter_detection_record,4));
  for (unsigned i=0;i<2;++i) {
    append(maritime_payload,encode_uint(100+i,2));
    append(maritime_payload,encode_int(10+i,2));
    append(maritime_payload,encode_int(20+i,2));
    append(maritime_payload,encode_int(30+i,2));
  }
  const auto maritime=decode_maritime_mode_segment(maritime_payload,true);
  assert(maritime.clutter_detections.size()==2);
  assert(maritime.clutter_detections[1].report_index==101);

  assert(throws_invalid_argument([&]{decode_dwell_segment(encode_uint(dwell_mask::spare_bits&1U,8),true,"40","legacy");}));
  assert(throws_invalid_argument([&]{decode_job_definition_segment(encode_uint(job_definition_mask::spare_bits&8U,4),true,true);}));
  assert(throws_invalid_argument([&]{decode_hrr_segment(encode_uint(hrr_mask::spare_bits_legacy&1U,5),true,false);}));
  assert(throws_invalid_argument([&]{decode_hrr_segment(encode_uint(hrr_mask::h32_packet_index_edition_b,5),true,false);}));
  assert(throws_invalid_argument([&]{decode_hrr_segment(encode_uint(hrr_mask::spare_bits_edition_b&1U,5),true,true);}));
  assert(throws_invalid_argument([&]{decode_maritime_mode_segment(encode_uint(maritime_mode_mask::spare_bits&1U,4),true);}));
}
