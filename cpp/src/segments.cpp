// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/segments.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/primitives.hpp"
#include <array>
#include <stdexcept>
namespace stanag4607 { namespace {
class C { public: explicit C(std::span<const std::uint8_t>d):d_(d){} std::span<const std::uint8_t> take(std::size_t n){if(p_+n>d_.size())throw std::invalid_argument("truncated semantic segment field");auto r=d_.subspan(p_,n);p_+=n;return r;} std::uint64_t u(std::size_t n){return decode_uint(take(n));} std::int64_t s(std::size_t n){return decode_int(take(n));} std::string a(std::size_t n){auto v=take(n);std::string x(reinterpret_cast<const char*>(v.data()),v.size());for(char& ch:x)if(ch=='\0')ch=' ';while(!x.empty()&&x.back()==' ')x.pop_back();return x;} std::size_t pos()const{return p_;} private:std::span<const std::uint8_t>d_;std::size_t p_{};};
double ba16(std::uint64_t v){return decode_unsigned_binary_angle(v,16);} double ba32(std::uint64_t v){return decode_unsigned_binary_angle(v,32);} double sa32(std::int64_t v){return decode_signed_binary_angle(v,32)/2.0;} double b16(std::uint64_t v){return static_cast<double>(v)/128.0;} double b32(std::uint64_t v){return static_cast<double>(v)/16777216.0;} double h32(std::uint64_t v){const double s=(v&0x80000000U)?-1.0:1.0;return s*static_cast<double>(v&0x7fffffffU)/65536.0;}
}

MissionSegment decode_mission_segment(std::span<const std::uint8_t> payload,bool edb,bool strict){C c(payload);MissionSegment m;m.raw.assign(payload.begin(),payload.end());m.mission_plan=c.a(12);m.flight_plan=c.a(12);m.platform_type=static_cast<std::uint8_t>(c.u(1));m.platform_configuration=c.a(10);if(!edb){m.reference_year=static_cast<std::uint16_t>(c.u(2));m.reference_month=static_cast<std::uint8_t>(c.u(1));m.reference_day=static_cast<std::uint8_t>(c.u(1));}if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Mission bytes");return m;}
FreeTextSegment decode_free_text_segment(std::span<const std::uint8_t> payload,bool strict){if(payload.size()<20)throw std::invalid_argument("Free Text payload requires F1 and F2");C c(payload);FreeTextSegment f;f.raw.assign(payload.begin(),payload.end());f.originator_id=c.a(10);f.recipient_id=c.a(10);auto rest=c.take(payload.size()-20);f.text.assign(reinterpret_cast<const char*>(rest.data()),rest.size());while(!f.text.empty()&&(f.text.back()==' '||f.text.back()=='\0'))f.text.pop_back();if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Free Text bytes");return f;}
TestStatusSegment decode_test_status_segment(std::span<const std::uint8_t> payload,bool edb,bool strict){C c(payload);TestStatusSegment t;t.raw.assign(payload.begin(),payload.end());t.job_id=static_cast<std::uint32_t>(c.u(4));t.revisit_index=static_cast<std::uint16_t>(c.u(2));t.dwell_index=static_cast<std::uint16_t>(c.u(2));if(!edb||payload.size()>=14)t.dwell_time_ms=static_cast<std::uint32_t>(c.u(4));t.hardware_status=static_cast<std::uint8_t>(c.u(1));t.mode_status=static_cast<std::uint8_t>(c.u(1));if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Test/Status bytes");return t;}
ProcessingHistorySegment decode_processing_history_segment(std::span<const std::uint8_t> payload,bool strict){C c(payload);ProcessingHistorySegment x;x.raw.assign(payload.begin(),payload.end());x.count=static_cast<std::uint8_t>(c.u(1));x.based_on_nationality=c.a(2);x.based_on_platform_id=c.a(10);x.based_on_mission_id=static_cast<std::uint32_t>(c.u(4));x.based_on_job_id=static_cast<std::uint32_t>(c.u(4));for(unsigned i=0;i<x.count;++i){ProcessingRecord r;r.sequence=static_cast<std::uint8_t>(c.u(1));r.nationality=c.a(2);r.platform_id=c.a(10);r.mission_id=static_cast<std::uint32_t>(c.u(4));r.job_id=static_cast<std::uint32_t>(c.u(4));r.processing_performed=static_cast<std::uint16_t>(c.u(2));x.records.push_back(std::move(r));}if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Processing History bytes");return x;}
PlatformLocationSegment decode_platform_location_segment(std::span<const std::uint8_t> payload,bool edb,bool strict){C c(payload);PlatformLocationSegment x;x.raw.assign(payload.begin(),payload.end());if(!edb||payload.size()>=23)x.location_time_ms=static_cast<std::uint32_t>(c.u(4));x.latitude_deg=sa32(c.s(4));x.longitude_deg=ba32(c.u(4));x.altitude_m=c.s(4)/100.0;x.track_deg=ba16(c.u(2));x.speed_mps=c.u(4)/1000.0;x.vertical_velocity_mps=c.s(1)/10.0;if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Platform Location bytes");return x;}
JobRequestSegment decode_job_request_segment(std::span<const std::uint8_t> payload,bool strict){C c(payload);JobRequestSegment x;x.raw.assign(payload.begin(),payload.end());x.requestor_id=c.a(10);x.requestor_task_id=c.a(10);x.priority=static_cast<std::uint8_t>(c.u(1));for(int i=0;i<4;++i)x.bounding_area.emplace_back(sa32(c.s(4)),ba32(c.u(4)));x.radar_mode=static_cast<std::uint8_t>(c.u(1));x.range_resolution_cm=static_cast<std::uint16_t>(c.u(2));x.cross_range_resolution_dm=static_cast<std::uint16_t>(c.u(2));x.start_year=static_cast<std::uint16_t>(c.u(2));x.start_month=static_cast<std::uint8_t>(c.u(1));x.start_day=static_cast<std::uint8_t>(c.u(1));x.start_hour=static_cast<std::uint8_t>(c.u(1));x.start_minute=static_cast<std::uint8_t>(c.u(1));x.start_second=static_cast<std::uint8_t>(c.u(1));x.allowed_delay_s=static_cast<std::uint16_t>(c.u(2));x.duration_s=static_cast<std::uint16_t>(c.u(2));x.revisit_interval_ds=static_cast<std::uint16_t>(c.u(2));x.sensor_type=static_cast<std::uint8_t>(c.u(1));x.sensor_model=c.a(6);x.request_type=static_cast<std::uint8_t>(c.u(1));if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Job Request bytes");return x;}
JobAcknowledgeSegment decode_job_acknowledge_segment(std::span<const std::uint8_t> payload,bool strict){C c(payload);JobAcknowledgeSegment x;x.raw.assign(payload.begin(),payload.end());x.job_id=static_cast<std::uint32_t>(c.u(4));x.requestor_id=c.a(10);x.requestor_task_id=c.a(10);x.sensor_type=static_cast<std::uint8_t>(c.u(1));x.sensor_model=c.a(6);x.priority=static_cast<std::uint8_t>(c.u(1));for(int i=0;i<4;++i)x.bounding_area.emplace_back(sa32(c.s(4)),ba32(c.u(4)));x.radar_mode=static_cast<std::uint8_t>(c.u(1));x.duration_s=static_cast<std::uint16_t>(c.u(2));x.revisit_interval_ds=static_cast<std::uint16_t>(c.u(2));x.request_status=static_cast<std::uint8_t>(c.u(1));x.start_year=static_cast<std::uint16_t>(c.u(2));x.start_month=static_cast<std::uint8_t>(c.u(1));x.start_day=static_cast<std::uint8_t>(c.u(1));x.start_hour=static_cast<std::uint8_t>(c.u(1));x.start_minute=static_cast<std::uint8_t>(c.u(1));x.start_second=static_cast<std::uint8_t>(c.u(1));x.requestor_nationality=c.a(2);if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Job Acknowledge bytes");return x;}
JobDefinitionSegment decode_job_definition_segment(std::span<const std::uint8_t> payload,
                                                    bool edb, bool strict) {
  C c(payload);
  JobDefinitionSegment j;
  j.raw.assign(payload.begin(), payload.end());
  auto coord = [&]() { return std::pair<double,double>{sa32(c.s(4)), ba32(c.u(4))}; };
  if (edb) {
    const auto m = static_cast<job_definition_mask::Mask>(c.u(4));
    j.existence_mask = m;
    if (strict && (m & job_definition_mask::spare_bits) != 0)
      throw std::invalid_argument("Job Definition spare mask bits must be zero");
    const auto has = [&](job_definition_mask::Mask field) {
      return job_definition_mask::contains(m, field);
    };
    if (has(job_definition_mask::j2_job_id)) j.job_id=static_cast<std::uint32_t>(c.u(4));
    if (has(job_definition_mask::j3_sensor_type)) j.sensor_type=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j4_sensor_model)) j.sensor_model=c.a(6);
    if (has(job_definition_mask::j5_target_filtering_flag)) j.target_filtering_flag=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j6_priority)) j.priority=static_cast<std::uint8_t>(c.u(1));
    constexpr std::array<std::pair<job_definition_mask::Mask,job_definition_mask::Mask>,4> bounds{{
      {job_definition_mask::j7_bounding_area_latitude_1, job_definition_mask::j8_bounding_area_longitude_1},
      {job_definition_mask::j9_bounding_area_latitude_2, job_definition_mask::j10_bounding_area_longitude_2},
      {job_definition_mask::j11_bounding_area_latitude_3, job_definition_mask::j12_bounding_area_longitude_3},
      {job_definition_mask::j13_bounding_area_latitude_4, job_definition_mask::j14_bounding_area_longitude_4}
    }};
    for (const auto& [latitude_field, longitude_field] : bounds) {
      std::optional<double> latitude, longitude;
      if (has(latitude_field)) latitude=sa32(c.s(4));
      if (has(longitude_field)) longitude=ba32(c.u(4));
      if (latitude && longitude) j.bounding_area.emplace_back(*latitude,*longitude);
    }
    if (has(job_definition_mask::j15_radar_mode)) j.radar_mode=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j16_nominal_revisit_interval)) j.nominal_revisit_interval_ds=static_cast<std::uint16_t>(c.u(2));
    if (has(job_definition_mask::j17_position_uncertainty_along_track)) j.position_uncertainty_along_track_m=c.u(2)/10.0;
    if (has(job_definition_mask::j18_position_uncertainty_cross_track)) j.position_uncertainty_cross_track_m=c.u(2)/10.0;
    if (has(job_definition_mask::j19_position_uncertainty_altitude)) j.position_uncertainty_altitude_m=c.u(2)/10.0;
    if (has(job_definition_mask::j20_track_heading_uncertainty)) j.track_heading_uncertainty_deg=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j21_sensor_speed_uncertainty)) j.sensor_speed_uncertainty_mps=c.u(2)/1000.0;
    if (has(job_definition_mask::j22_slant_range_standard_deviation)) j.slant_range_stddev_m=c.u(2)/100.0;
    if (has(job_definition_mask::j23_cross_range_standard_deviation)) j.cross_range_stddev_deg=ba16(c.u(2));
    if (has(job_definition_mask::j24_target_velocity_los_standard_deviation)) j.target_velocity_los_stddev_mps=c.u(2)/100.0;
    if (has(job_definition_mask::j25_minimum_detectable_velocity)) j.minimum_detectable_velocity_mps=c.u(1)/10.0;
    if (has(job_definition_mask::j26_detection_probability)) j.detection_probability_pct=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j27_false_alarm_density)) j.false_alarm_density_db=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j28_terrain_elevation_model)) j.terrain_elevation_model=static_cast<std::uint8_t>(c.u(1));
    if (has(job_definition_mask::j29_geoid_model)) j.geoid_model=static_cast<std::uint8_t>(c.u(1));
  } else {
    j.job_id=static_cast<std::uint32_t>(c.u(4));
    j.sensor_type=static_cast<std::uint8_t>(c.u(1));
    j.sensor_model=c.a(6);
    j.target_filtering_flag=static_cast<std::uint8_t>(c.u(1));
    j.priority=static_cast<std::uint8_t>(c.u(1));
    for(int i=0;i<4;++i) j.bounding_area.push_back(coord());
    j.radar_mode=static_cast<std::uint8_t>(c.u(1));
    j.nominal_revisit_interval_ds=static_cast<std::uint16_t>(c.u(2));
    j.position_uncertainty_along_track_m=c.u(2)/10.0;
    j.position_uncertainty_cross_track_m=c.u(2)/10.0;
    j.position_uncertainty_altitude_m=c.u(2)/10.0;
    j.track_heading_uncertainty_deg=static_cast<std::uint8_t>(c.u(1));
    j.sensor_speed_uncertainty_mps=c.u(2)/1000.0;
    j.slant_range_stddev_m=c.u(2)/100.0;
    j.cross_range_stddev_deg=ba16(c.u(2));
    j.target_velocity_los_stddev_mps=c.u(2)/100.0;
    j.minimum_detectable_velocity_mps=c.u(1)/10.0;
    j.detection_probability_pct=static_cast<std::uint8_t>(c.u(1));
    j.false_alarm_density_db=static_cast<std::uint8_t>(c.u(1));
    j.terrain_elevation_model=static_cast<std::uint8_t>(c.u(1));
    j.geoid_model=static_cast<std::uint8_t>(c.u(1));
  }
  if(strict&&c.pos()!=payload.size()) throw std::invalid_argument("unconsumed Job Definition bytes");
  return j;
}

HrrSegment decode_hrr_segment(std::span<const std::uint8_t> payload,bool strict,bool edition_b) {
  C c(payload);
  HrrSegment h;
  h.raw.assign(payload.begin(),payload.end());
  h.existence_mask=c.u(5);
  const auto m=h.existence_mask;
  const auto spare_bits=edition_b?hrr_mask::spare_bits_edition_b:hrr_mask::spare_bits_legacy;
  if(strict&&(m&spare_bits)) throw std::invalid_argument("HRR spare mask bits must be zero");
  const auto has=[&](hrr_mask::Mask field){return hrr_mask::contains(m,field);};
  if(has(hrr_mask::h2_revisit_index))h.revisit_index=static_cast<std::uint16_t>(c.u(2));
  if(has(hrr_mask::h3_dwell_index))h.dwell_index=static_cast<std::uint16_t>(c.u(2));
  if(has(hrr_mask::h4_last_dwell_of_revisit))h.last_dwell_of_revisit=c.u(1)!=0;
  if(has(hrr_mask::h5_mti_report_index))h.mti_report_index=static_cast<std::uint16_t>(c.u(2));
  if(has(hrr_mask::h6_number_target_scatterers))h.number_target_scatterers=static_cast<std::uint32_t>(c.u(edition_b?4:2));
  if(has(hrr_mask::h7_number_range_samples))h.number_range_samples=static_cast<std::uint16_t>(c.u(2));
  if(has(hrr_mask::h8_number_doppler_samples))h.number_doppler_samples=static_cast<std::uint16_t>(c.u(2));
  if(has(hrr_mask::h9_mean_clutter_power))h.mean_clutter_power_db=c.u(1)/4.0;
  if(has(hrr_mask::h10_detection_threshold))h.detection_threshold_db=-c.u(1)/4.0;
  if(has(hrr_mask::h11_range_resolution))h.range_resolution_cm=b16(c.u(2));
  if(has(hrr_mask::h12_range_bin_spacing))h.range_bin_spacing_cm=b16(c.u(2));
  if(has(hrr_mask::h13_doppler_resolution))h.doppler_resolution_hz=h32(c.u(4));
  if(has(hrr_mask::h14_doppler_bin_spacing))h.doppler_bin_spacing_hz=h32(c.u(4));
  if(has(hrr_mask::h15_center_frequency))h.center_frequency_ghz=b32(c.u(4));
  if(has(hrr_mask::h16_compression_type))h.compression_type=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h17_range_weighting_type))h.range_weighting_type=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h18_doppler_weighting_type))h.doppler_weighting_type=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h19_maximum_pixel_power))h.maximum_pixel_power_db=b16(c.u(2));
  if(has(hrr_mask::h20_maximum_rcs))h.maximum_rcs_dbsm=c.s(1)/2.0;
  if(has(hrr_mask::h21_range_of_origin))h.range_of_origin_m=static_cast<std::int16_t>(c.s(2));
  if(has(hrr_mask::h22_doppler_of_origin))h.doppler_of_origin_hz=h32(c.u(4));
  if(has(hrr_mask::h23_hrr_type))h.hrr_type=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h24_processing_mask))h.processing_mask=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h25_magnitude_bytes))h.magnitude_bytes=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h26_phase_bytes))h.phase_bytes=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h27_range_extent_pixels))h.range_extent_pixels=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h28_range_to_nearest_edge))h.range_to_nearest_edge_cm=static_cast<std::uint32_t>(c.u(4));
  if(has(hrr_mask::h29_zero_velocity_bin_index))h.zero_velocity_bin_index=static_cast<std::uint8_t>(c.u(1));
  if(has(hrr_mask::h30_target_radial_electrical_length))h.target_radial_electrical_length_m=b32(c.u(4));
  if(has(hrr_mask::h31_electrical_length_uncertainty))h.electrical_length_uncertainty_m=b32(c.u(4));
  if(edition_b&&has(hrr_mask::h32_packet_index_edition_b))h.packet_index=static_cast<std::uint16_t>(c.u(2));
  if(edition_b&&has(hrr_mask::h33_total_packets_edition_b))h.total_packets=static_cast<std::uint16_t>(c.u(2));
  const auto magnitude_width=h.magnitude_bytes.value_or(1);
  const auto phase_width=h.phase_bytes.value_or(0);
  const bool sparse=h.hrr_type.value_or(0)==3;
  std::uint64_t count=h.number_target_scatterers.value_or(h.number_range_samples.value_or(0));
  if(!sparse&&h.number_range_samples&&h.number_doppler_samples)
    count=static_cast<std::uint64_t>(*h.number_range_samples)*(*h.number_doppler_samples);
  if(strict&&count!=0&&!has(hrr_mask::h34_1_magnitude))
    throw std::invalid_argument("HRR H34.1 Scatterer Magnitude is mandatory when scatterer records are present");
  for(std::uint64_t i=0;i<count&&c.pos()<payload.size();++i){
    HrrScatterer scatterer;
    if(has(hrr_mask::h34_1_magnitude)){
      scatterer.magnitude_raw=c.u(magnitude_width);
      scatterer.magnitude_db=-static_cast<double>(scatterer.magnitude_raw)/4.0;
    }
    if(phase_width&&has(hrr_mask::h34_2_phase)){
      scatterer.phase_raw=c.u(phase_width);
      scatterer.phase_deg=static_cast<double>(*scatterer.phase_raw)*(360.0/(phase_width==1?256.0:65536.0));
    }
    if(has(hrr_mask::h34_3_range_index))scatterer.range_index=static_cast<std::uint16_t>(c.u(2));
    if(has(hrr_mask::h34_4_doppler_index))scatterer.doppler_index=static_cast<std::uint16_t>(c.u(2));
    h.scatterers.push_back(scatterer);
  }
  if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed HRR bytes");
  return h;
}

MaritimeModeSegment decode_maritime_mode_segment(std::span<const std::uint8_t> payload,bool strict) {
  C c(payload);
  MaritimeModeSegment x;
  x.raw.assign(payload.begin(),payload.end());
  x.existence_mask=static_cast<std::uint32_t>(c.u(4));
  const auto m=x.existence_mask;
  if(strict&&(m&maritime_mode_mask::spare_bits))throw std::invalid_argument("Maritime Mode spare mask bits must be zero");
  const auto has=[&](maritime_mode_mask::Mask field){return maritime_mode_mask::contains(m,field);};
  if(has(maritime_mode_mask::mm2_revisit_index))x.revisit_index=static_cast<std::uint16_t>(c.u(2));
  if(has(maritime_mode_mask::mm3_dwell_index))x.dwell_index=static_cast<std::uint16_t>(c.u(2));
  if(has(maritime_mode_mask::mm4_mti_report_index))x.mti_report_index=static_cast<std::uint16_t>(c.u(2));
  if(has(maritime_mode_mask::mm5_dwell_time))x.dwell_time_ms=static_cast<std::uint32_t>(c.u(4));
  if(has(maritime_mode_mask::mm6_target_length))x.target_length_m=static_cast<std::uint16_t>(c.u(2));
  if(has(maritime_mode_mask::mm7_target_width))x.target_width_m=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm8_ship_type))x.ship_type=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm9_ship_type_probability))x.ship_type_probability_pct=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm10_location_type))x.location_type=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm11_shoreline_database))x.shoreline_database=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm12_crv_screening_enabled))x.crv_screening_enabled=c.u(1)!=0;
  if(has(maritime_mode_mask::mm13_crv_range_batches))x.crv_range_batches=static_cast<std::uint16_t>(c.u(2));
  if(has(maritime_mode_mask::mm14_average_crv))x.average_crv_mps=c.s(2)/10.0;
  if(has(maritime_mode_mask::mm15_sea_state))x.sea_state=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm16_wind_direction))x.wind_direction_deg=ba16(c.u(2));
  if(has(maritime_mode_mask::mm17_wind_speed_code))x.wind_speed_code=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm18_wave_direction))x.wave_direction_deg=ba16(c.u(2));
  if(has(maritime_mode_mask::mm19_wave_height))x.wave_height_m=c.u(1)/2.0;
  if(has(maritime_mode_mask::mm20_wave_velocity))x.wave_velocity_mps=static_cast<std::uint8_t>(c.u(1));
  if(has(maritime_mode_mask::mm21_extension_flag))x.extension_flag=c.u(1)!=0;
  if((m&maritime_mode_mask::complete_clutter_detection_record)==maritime_mode_mask::complete_clutter_detection_record){
    while(c.pos()+8<=payload.size()){
      x.clutter_detections.push_back({static_cast<std::uint16_t>(c.u(2)),static_cast<std::int16_t>(c.s(2)),static_cast<std::int16_t>(c.s(2)),static_cast<std::int16_t>(c.s(2))});
    }
  }
  if(strict&&c.pos()!=payload.size())throw std::invalid_argument("unconsumed Maritime Mode bytes");
  return x;
}
PacketSecuritySegment decode_packet_security_segment(std::span<const std::uint8_t> payload,bool){if(payload.empty())throw std::invalid_argument("Packet Security payload requires PS1");PacketSecuritySegment p;p.syntax=payload[0];p.raw.assign(payload.begin(),payload.end());p.raw_text.assign(payload.begin()+1,payload.end());p.text.assign(reinterpret_cast<const char*>(p.raw_text.data()),p.raw_text.size());return p;}
}
