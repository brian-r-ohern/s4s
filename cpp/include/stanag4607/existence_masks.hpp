// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>

namespace stanag4607::dwell_mask {

using Mask = std::uint64_t;

inline constexpr Mask d2_revisit_index = Mask{1} << 63;
inline constexpr Mask d3_dwell_index = Mask{1} << 62;
inline constexpr Mask d4_last_dwell_of_revisit = Mask{1} << 61;
inline constexpr Mask d5_target_report_count = Mask{1} << 60;
inline constexpr Mask d6_dwell_time = Mask{1} << 59;
inline constexpr Mask d7_sensor_position_latitude = Mask{1} << 58;
inline constexpr Mask d8_sensor_position_longitude = Mask{1} << 57;
inline constexpr Mask d9_sensor_position_altitude = Mask{1} << 56;
inline constexpr Mask d10_latitude_scale_factor = Mask{1} << 55;
inline constexpr Mask d11_longitude_scale_factor = Mask{1} << 54;
inline constexpr Mask d12_sensor_position_uncertainty_along_track = Mask{1} << 53;
inline constexpr Mask d13_sensor_position_uncertainty_cross_track = Mask{1} << 52;
inline constexpr Mask d14_sensor_position_uncertainty_altitude = Mask{1} << 51;
inline constexpr Mask d15_sensor_track = Mask{1} << 50;
inline constexpr Mask d16_sensor_speed = Mask{1} << 49;
inline constexpr Mask d17_sensor_vertical_velocity = Mask{1} << 48;
inline constexpr Mask d18_sensor_track_uncertainty = Mask{1} << 47;
inline constexpr Mask d19_sensor_speed_uncertainty = Mask{1} << 46;
inline constexpr Mask d20_sensor_vertical_velocity_uncertainty = Mask{1} << 45;
inline constexpr Mask d21_platform_orientation_heading = Mask{1} << 44;
inline constexpr Mask d22_platform_orientation_pitch = Mask{1} << 43;
inline constexpr Mask d23_platform_orientation_roll = Mask{1} << 42;
inline constexpr Mask d24_dwell_area_center_latitude = Mask{1} << 41;
inline constexpr Mask d25_dwell_area_center_longitude = Mask{1} << 40;
inline constexpr Mask d26_dwell_area_range_half_extent = Mask{1} << 39;
inline constexpr Mask d27_dwell_area_dwell_angle_half_extent = Mask{1} << 38;
inline constexpr Mask d28_sensor_orientation_heading = Mask{1} << 37;
inline constexpr Mask d29_sensor_orientation_pitch = Mask{1} << 36;
inline constexpr Mask d30_sensor_orientation_roll = Mask{1} << 35;
inline constexpr Mask d31_minimum_detectable_velocity = Mask{1} << 34;
inline constexpr Mask d32_1_mti_report_index = Mask{1} << 33;
inline constexpr Mask d32_2_target_location_hi_res_latitude = Mask{1} << 32;
inline constexpr Mask d32_3_target_location_hi_res_longitude = Mask{1} << 31;
inline constexpr Mask d32_4_target_location_delta_latitude = Mask{1} << 30;
inline constexpr Mask d32_5_target_location_delta_longitude = Mask{1} << 29;
inline constexpr Mask d32_6_target_location_geodetic_height = Mask{1} << 28;
inline constexpr Mask d32_7_target_velocity_line_of_sight_component = Mask{1} << 27;
inline constexpr Mask d32_8_target_wrap_velocity = Mask{1} << 26;
inline constexpr Mask d32_9_target_snr = Mask{1} << 25;
inline constexpr Mask d32_10_target_classification = Mask{1} << 24;
inline constexpr Mask d32_11_target_classification_probability = Mask{1} << 23;
inline constexpr Mask d32_12_target_measurement_uncertainty_slant_range = Mask{1} << 22;
inline constexpr Mask d32_13_target_measurement_uncertainty_cross_range = Mask{1} << 21;
inline constexpr Mask d32_14_target_measurement_uncertainty_height = Mask{1} << 20;
inline constexpr Mask d32_15_target_measurement_uncertainty_radial_velocity = Mask{1} << 19;
inline constexpr Mask d32_16_truth_tag_application = Mask{1} << 18;
inline constexpr Mask d32_17_truth_tag_entity = Mask{1} << 17;
inline constexpr Mask d32_18_target_radar_cross_section = Mask{1} << 16;

inline constexpr Mask named_fields = 0xffffffffffff0000ULL;
inline constexpr Mask spare_bits = 0x000000000000ffffULL;

[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept { return (mask & field) != 0; }
[[nodiscard]] constexpr Mask with(Mask mask, Mask field) noexcept { return mask | field; }
[[nodiscard]] constexpr Mask without(Mask mask, Mask field) noexcept { return mask & ~field; }

} // namespace stanag4607::dwell_mask

namespace stanag4607::job_definition_mask {

using Mask = std::uint32_t;

inline constexpr Mask j2_job_id = Mask{1} << 31;
inline constexpr Mask j3_sensor_type = Mask{1} << 30;
inline constexpr Mask j4_sensor_model = Mask{1} << 29;
inline constexpr Mask j5_target_filtering_flag = Mask{1} << 28;
inline constexpr Mask j6_priority = Mask{1} << 27;
inline constexpr Mask j7_bounding_area_latitude_1 = Mask{1} << 26;
inline constexpr Mask j8_bounding_area_longitude_1 = Mask{1} << 25;
inline constexpr Mask j9_bounding_area_latitude_2 = Mask{1} << 24;
inline constexpr Mask j10_bounding_area_longitude_2 = Mask{1} << 23;
inline constexpr Mask j11_bounding_area_latitude_3 = Mask{1} << 22;
inline constexpr Mask j12_bounding_area_longitude_3 = Mask{1} << 21;
inline constexpr Mask j13_bounding_area_latitude_4 = Mask{1} << 20;
inline constexpr Mask j14_bounding_area_longitude_4 = Mask{1} << 19;
inline constexpr Mask j15_radar_mode = Mask{1} << 18;
inline constexpr Mask j16_nominal_revisit_interval = Mask{1} << 17;
inline constexpr Mask j17_position_uncertainty_along_track = Mask{1} << 16;
inline constexpr Mask j18_position_uncertainty_cross_track = Mask{1} << 15;
inline constexpr Mask j19_position_uncertainty_altitude = Mask{1} << 14;
inline constexpr Mask j20_track_heading_uncertainty = Mask{1} << 13;
inline constexpr Mask j21_sensor_speed_uncertainty = Mask{1} << 12;
inline constexpr Mask j22_slant_range_standard_deviation = Mask{1} << 11;
inline constexpr Mask j23_cross_range_standard_deviation = Mask{1} << 10;
inline constexpr Mask j24_target_velocity_los_standard_deviation = Mask{1} << 9;
inline constexpr Mask j25_minimum_detectable_velocity = Mask{1} << 8;
inline constexpr Mask j26_detection_probability = Mask{1} << 7;
inline constexpr Mask j27_false_alarm_density = Mask{1} << 6;
inline constexpr Mask j28_terrain_elevation_model = Mask{1} << 5;
inline constexpr Mask j29_geoid_model = Mask{1} << 4;

inline constexpr Mask mandatory_fields = 0xfffe0000U;
inline constexpr Mask optional_fields = 0x0001fff0U;
inline constexpr Mask named_fields = mandatory_fields | optional_fields;
inline constexpr Mask spare_bits = 0x0000000fU;

[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept { return (mask & field) != 0; }
[[nodiscard]] constexpr Mask with(Mask mask, Mask field) noexcept { return mask | field; }
[[nodiscard]] constexpr Mask without(Mask mask, Mask field) noexcept { return mask & ~field; }

} // namespace stanag4607::job_definition_mask

namespace stanag4607::hrr_mask {

using Mask = std::uint64_t; // Only the low 40 bits are serialized.

inline constexpr Mask h2_revisit_index = Mask{1} << 39;
inline constexpr Mask h3_dwell_index = Mask{1} << 38;
inline constexpr Mask h4_last_dwell_of_revisit = Mask{1} << 37;
inline constexpr Mask h5_mti_report_index = Mask{1} << 36;
inline constexpr Mask h6_number_target_scatterers = Mask{1} << 35;
inline constexpr Mask h7_number_range_samples = Mask{1} << 34;
inline constexpr Mask h8_number_doppler_samples = Mask{1} << 33;
inline constexpr Mask h9_mean_clutter_power = Mask{1} << 32;
inline constexpr Mask h10_detection_threshold = Mask{1} << 31;
inline constexpr Mask h11_range_resolution = Mask{1} << 30;
inline constexpr Mask h12_range_bin_spacing = Mask{1} << 29;
inline constexpr Mask h13_doppler_resolution = Mask{1} << 28;
inline constexpr Mask h14_doppler_bin_spacing = Mask{1} << 27;
inline constexpr Mask h15_center_frequency = Mask{1} << 26;
inline constexpr Mask h16_compression_type = Mask{1} << 25;
inline constexpr Mask h17_range_weighting_type = Mask{1} << 24;
inline constexpr Mask h18_doppler_weighting_type = Mask{1} << 23;
inline constexpr Mask h19_maximum_pixel_power = Mask{1} << 22;
inline constexpr Mask h20_maximum_rcs = Mask{1} << 21;
inline constexpr Mask h21_range_of_origin = Mask{1} << 20;
inline constexpr Mask h22_doppler_of_origin = Mask{1} << 19;
inline constexpr Mask h23_hrr_type = Mask{1} << 18;
inline constexpr Mask h24_processing_mask = Mask{1} << 17;
inline constexpr Mask h25_magnitude_bytes = Mask{1} << 16;
inline constexpr Mask h26_phase_bytes = Mask{1} << 15;
inline constexpr Mask h27_range_extent_pixels = Mask{1} << 14;
inline constexpr Mask h28_range_to_nearest_edge = Mask{1} << 13;
inline constexpr Mask h29_zero_velocity_bin_index = Mask{1} << 12;
inline constexpr Mask h30_target_radial_electrical_length = Mask{1} << 11;
inline constexpr Mask h31_electrical_length_uncertainty = Mask{1} << 10;
inline constexpr Mask h34_1_magnitude = Mask{1} << 9;
inline constexpr Mask h34_2_phase = Mask{1} << 8;
inline constexpr Mask h34_3_range_index = Mask{1} << 7;
inline constexpr Mask h34_4_doppler_index = Mask{1} << 6;
inline constexpr Mask h32_packet_index_edition_b = Mask{1} << 5;
inline constexpr Mask h33_total_packets_edition_b = Mask{1} << 4;

inline constexpr Mask named_fields_legacy = 0xffffffffc0ULL;
inline constexpr Mask named_fields_edition_b = 0xfffffffff0ULL;
inline constexpr Mask spare_bits_legacy = 0x000000003fULL;
inline constexpr Mask spare_bits_edition_b = 0x000000000fULL;
inline constexpr Mask serialized_bits = 0xffffffffffULL;

[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept { return (mask & field) != 0; }
[[nodiscard]] constexpr Mask with(Mask mask, Mask field) noexcept { return mask | field; }
[[nodiscard]] constexpr Mask without(Mask mask, Mask field) noexcept { return mask & ~field; }

} // namespace stanag4607::hrr_mask

namespace stanag4607::maritime_mode_mask {

using Mask = std::uint32_t;

inline constexpr Mask mm2_revisit_index = Mask{1} << 31;
inline constexpr Mask mm3_dwell_index = Mask{1} << 30;
inline constexpr Mask mm4_mti_report_index = Mask{1} << 29;
inline constexpr Mask mm5_dwell_time = Mask{1} << 28;
inline constexpr Mask mm6_target_length = Mask{1} << 27;
inline constexpr Mask mm7_target_width = Mask{1} << 26;
inline constexpr Mask mm8_ship_type = Mask{1} << 25;
inline constexpr Mask mm9_ship_type_probability = Mask{1} << 24;
inline constexpr Mask mm10_location_type = Mask{1} << 23;
inline constexpr Mask mm11_shoreline_database = Mask{1} << 22;
inline constexpr Mask mm12_crv_screening_enabled = Mask{1} << 21;
inline constexpr Mask mm13_crv_range_batches = Mask{1} << 20;
inline constexpr Mask mm14_average_crv = Mask{1} << 19;
inline constexpr Mask mm15_sea_state = Mask{1} << 18;
inline constexpr Mask mm16_wind_direction = Mask{1} << 17;
inline constexpr Mask mm17_wind_speed_code = Mask{1} << 16;
inline constexpr Mask mm18_wave_direction = Mask{1} << 15;
inline constexpr Mask mm19_wave_height = Mask{1} << 14;
inline constexpr Mask mm20_wave_velocity = Mask{1} << 13;
inline constexpr Mask mm21_extension_flag = Mask{1} << 12;
inline constexpr Mask mm22_1_report_index = Mask{1} << 11;
inline constexpr Mask mm22_2_range_batch_size = Mask{1} << 10;
inline constexpr Mask mm22_3_notch_half_width = Mask{1} << 9;
inline constexpr Mask mm22_4_radial_velocity = Mask{1} << 8;

inline constexpr Mask named_fields = 0xffffff00U;
inline constexpr Mask spare_bits = 0x000000ffU;
inline constexpr Mask complete_clutter_detection_record =
    mm22_1_report_index | mm22_2_range_batch_size |
    mm22_3_notch_half_width | mm22_4_radial_velocity;

[[nodiscard]] constexpr bool contains(Mask mask, Mask field) noexcept { return (mask & field) != 0; }
[[nodiscard]] constexpr Mask with(Mask mask, Mask field) noexcept { return mask | field; }
[[nodiscard]] constexpr Mask without(Mask mask, Mask field) noexcept { return mask & ~field; }

} // namespace stanag4607::maritime_mode_mask
