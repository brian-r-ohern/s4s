// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>
namespace stanag4607 {

struct MissionSegment { std::string mission_plan,flight_plan,platform_configuration; std::uint8_t platform_type{}; std::optional<std::uint16_t> reference_year; std::optional<std::uint8_t> reference_month,reference_day; std::vector<std::uint8_t> raw; };
struct FreeTextSegment { std::string originator_id,recipient_id,text; std::vector<std::uint8_t> raw; };
struct TestStatusSegment { std::uint32_t job_id{}; std::uint16_t revisit_index{},dwell_index{}; std::optional<std::uint32_t> dwell_time_ms; std::uint8_t hardware_status{},mode_status{}; std::vector<std::uint8_t> raw; };
struct ProcessingRecord { std::uint8_t sequence{}; std::string nationality,platform_id; std::uint32_t mission_id{},job_id{}; std::uint16_t processing_performed{}; };
struct ProcessingHistorySegment { std::uint8_t count{}; std::string based_on_nationality,based_on_platform_id; std::uint32_t based_on_mission_id{},based_on_job_id{}; std::vector<ProcessingRecord> records; std::vector<std::uint8_t> raw; };
struct PlatformLocationSegment { std::optional<std::uint32_t> location_time_ms; double latitude_deg{},longitude_deg{},altitude_m{},track_deg{},speed_mps{},vertical_velocity_mps{}; std::vector<std::uint8_t> raw; };
struct JobRequestSegment { std::string requestor_id,requestor_task_id,sensor_model; std::uint8_t priority{},radar_mode{},start_month{},start_day{},start_hour{},start_minute{},start_second{},sensor_type{},request_type{}; std::uint16_t range_resolution_cm{},cross_range_resolution_dm{},start_year{},allowed_delay_s{},duration_s{},revisit_interval_ds{}; std::vector<std::pair<double,double>> bounding_area; std::vector<std::uint8_t> raw; };
struct JobAcknowledgeSegment { std::uint32_t job_id{}; std::string requestor_id,requestor_task_id,sensor_model,requestor_nationality; std::uint8_t sensor_type{},priority{},radar_mode{},request_status{},start_month{},start_day{},start_hour{},start_minute{},start_second{}; std::uint16_t duration_s{},revisit_interval_ds{},start_year{}; std::vector<std::pair<double,double>> bounding_area; std::vector<std::uint8_t> raw; };
struct JobDefinitionSegment {
  std::optional<std::uint32_t> existence_mask, job_id;
  std::optional<std::uint8_t> sensor_type, target_filtering_flag, priority, radar_mode, track_heading_uncertainty_deg, detection_probability_pct, false_alarm_density_db, terrain_elevation_model, geoid_model;
  std::optional<std::string> sensor_model;
  std::vector<std::pair<double,double>> bounding_area;
  std::optional<std::uint16_t> nominal_revisit_interval_ds;
  std::optional<double> position_uncertainty_along_track_m, position_uncertainty_cross_track_m, position_uncertainty_altitude_m, sensor_speed_uncertainty_mps, slant_range_stddev_m, cross_range_stddev_deg, target_velocity_los_stddev_mps, minimum_detectable_velocity_mps;
  std::vector<std::uint8_t> raw;
};
struct HrrScatterer { std::uint64_t magnitude_raw{}; double magnitude_db{}; std::optional<std::uint64_t> phase_raw; std::optional<double> phase_deg; std::optional<std::uint16_t> range_index,doppler_index; };
struct HrrSegment {
  std::uint64_t existence_mask{}; std::optional<std::uint16_t> revisit_index,dwell_index,mti_report_index,number_range_samples,number_doppler_samples,packet_index,total_packets;
  std::optional<bool> last_dwell_of_revisit; std::optional<std::uint32_t> number_target_scatterers,range_to_nearest_edge_cm;
  std::optional<double> mean_clutter_power_db,detection_threshold_db,range_resolution_cm,range_bin_spacing_cm,doppler_resolution_hz,doppler_bin_spacing_hz,center_frequency_ghz,maximum_pixel_power_db,maximum_rcs_dbsm,doppler_of_origin_hz,target_radial_electrical_length_m,electrical_length_uncertainty_m;
  std::optional<std::int16_t> range_of_origin_m; std::optional<std::uint8_t> compression_type,range_weighting_type,doppler_weighting_type,hrr_type,processing_mask,magnitude_bytes,phase_bytes,range_extent_pixels,zero_velocity_bin_index;
  std::vector<HrrScatterer> scatterers; std::vector<std::uint8_t> raw;
};
struct MaritimeClutterDetection { std::uint16_t report_index{}; std::int16_t range_batch_size_dm{},notch_half_width_dmps{},radial_velocity_dmps{}; };
struct MaritimeModeSegment {
  std::uint32_t existence_mask{}; std::optional<std::uint16_t> revisit_index,dwell_index,mti_report_index,crv_range_batches; std::optional<std::uint32_t> dwell_time_ms;
  std::optional<std::uint16_t> target_length_m; std::optional<std::uint8_t> target_width_m,ship_type,ship_type_probability_pct,location_type,shoreline_database,sea_state,wind_speed_code,wave_velocity_mps;
  std::optional<bool> crv_screening_enabled,extension_flag; std::optional<double> average_crv_mps,wind_direction_deg,wave_direction_deg,wave_height_m;
  std::vector<MaritimeClutterDetection> clutter_detections; std::vector<std::uint8_t> raw;
};
struct PacketSecuritySegment { std::uint8_t syntax{}; std::string text; bool utf8_valid{true}; std::vector<std::uint8_t> raw_text,raw; };
JobDefinitionSegment decode_job_definition_segment(std::span<const std::uint8_t>,bool edition_b=false,bool strict=true);
MissionSegment decode_mission_segment(std::span<const std::uint8_t>,bool edition_b=false,bool strict=true);
FreeTextSegment decode_free_text_segment(std::span<const std::uint8_t>,bool strict=true);
TestStatusSegment decode_test_status_segment(std::span<const std::uint8_t>,bool edition_b=false,bool strict=true);
ProcessingHistorySegment decode_processing_history_segment(std::span<const std::uint8_t>,bool strict=true);
PlatformLocationSegment decode_platform_location_segment(std::span<const std::uint8_t>,bool edition_b=false,bool strict=true);
JobRequestSegment decode_job_request_segment(std::span<const std::uint8_t>,bool strict=true);
JobAcknowledgeSegment decode_job_acknowledge_segment(std::span<const std::uint8_t>,bool strict=true);
HrrSegment decode_hrr_segment(std::span<const std::uint8_t>,bool strict=true,bool edition_b=true);
MaritimeModeSegment decode_maritime_mode_segment(std::span<const std::uint8_t>,bool strict=true);
PacketSecuritySegment decode_packet_security_segment(std::span<const std::uint8_t>,bool strict=true);
}
