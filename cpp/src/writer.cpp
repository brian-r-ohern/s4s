// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/writer.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/primitives.hpp"
#include <cmath>
#include <stdexcept>
#include <limits>
#include <string>
namespace stanag4607 { namespace {
void add(std::vector<std::uint8_t>&o,const std::vector<std::uint8_t>&v){o.insert(o.end(),v.begin(),v.end());}
void addu(std::vector<std::uint8_t>&o,std::uint64_t v,std::size_t n){add(o,encode_uint(v,n));}
void adds(std::vector<std::uint8_t>&o,std::int64_t v,std::size_t n){add(o,encode_int(v,n));}
void adduf(std::vector<std::uint8_t>&o,long long v,std::size_t n,const char* field){
  try{
    if(v<0)throw std::overflow_error("unsigned value out of range");
    addu(o,static_cast<std::uint64_t>(v),n);
  }catch(const std::overflow_error&){
    const auto bits=n*8;
    const auto maxv=n>=8?std::numeric_limits<std::uint64_t>::max():((std::uint64_t{1}<<bits)-1);
    throw std::overflow_error(std::string(field)+" value="+std::to_string(v)+" out of range for U"+std::to_string(bits)+" (0.."+std::to_string(maxv)+")");
  }
}
void addsf(std::vector<std::uint8_t>&o,long long v,std::size_t n,const char* field){
  try{adds(o,static_cast<std::int64_t>(v),n);}
  catch(const std::overflow_error&){
    const auto bits=n*8;
    const auto minv=n>=8?std::numeric_limits<std::int64_t>::min():-(std::int64_t{1}<<(bits-1));
    const auto maxv=n>=8?std::numeric_limits<std::int64_t>::max():((std::int64_t{1}<<(bits-1))-1);
    throw std::overflow_error(std::string(field)+" value="+std::to_string(v)+" out of range for I"+std::to_string(bits)+" ("+std::to_string(minv)+".."+std::to_string(maxv)+")");
  }
}
void adda(std::vector<std::uint8_t>&o,const std::string&v,std::size_t n){add(o,encode_bcs_a(v,n));}
std::uint64_t ba(double d,unsigned b){d=std::fmod(d,360.0);if(d<0)d+=360;return encode_unsigned_binary_angle(d,b);}
std::int64_t sa(double d,unsigned b){return encode_signed_binary_angle(d,b);}
std::int64_t salat(double d,unsigned b){return sa(d*2.0,b);}
long long r(double v){return std::llround(v);}
}
std::vector<std::uint8_t> encode_packet_header(const PacketHeader&h,std::uint32_t size,const std::string&requested){
  const auto v=requested.empty()?h.version_id:requested; const bool edb=h.framing_family=="edition-b"||h.framing_family=="sync-unknown"||(!v.empty()&&v[0]=='5'); std::vector<std::uint8_t>o;
  if(edb){const char*s="NATO4607";o.insert(o.end(),s,s+8);adda(o,v,2);addu(o,size,4);adda(o,h.nationality,2);addu(o,h.security_classification_wire_value(),1);adda(o,h.security_classification_system,2);addu(o,h.security_code,2);addu(o,h.exercise_indicator_wire_value(),1);adda(o,h.platform_id,10);addu(o,h.mission_id,4);addu(o,h.job_id,4);if(!h.reference_year||!h.reference_month||!h.reference_day||!h.timestamp_ms)throw std::invalid_argument("Edition B header requires reference date and timestamp");addu(o,*h.reference_year,2);addu(o,*h.reference_month,1);addu(o,*h.reference_day,1);addu(o,*h.timestamp_ms,4);}
  else{adda(o,v,2);addu(o,size,4);adda(o,h.nationality,2);addu(o,h.security_classification_wire_value(),1);adda(o,h.security_classification_system,2);addu(o,h.security_code,2);addu(o,h.exercise_indicator_wire_value(),1);adda(o,h.platform_id,10);addu(o,h.mission_id,4);addu(o,h.job_id,4);}return o;
}
std::vector<std::uint8_t> encode_segment_header(std::uint8_t type,std::uint32_t size){std::vector<std::uint8_t>o;addu(o,type,1);addu(o,size,4);return o;}
std::vector<std::uint8_t> encode_segment(const Segment&s){auto o=encode_segment_header(s.header.segment_type_wire_value(),static_cast<std::uint32_t>(s.payload.size()+5));o.insert(o.end(),s.payload.begin(),s.payload.end());return o;}
std::vector<std::uint8_t> encode_packet(const Packet&p,const std::string&version,bool preserve_raw){if(preserve_raw&&version.empty()&&!p.raw.empty())return p.raw;std::vector<std::vector<std::uint8_t>>ss;std::uint32_t size=static_cast<std::uint32_t>(p.header.header_size);for(const auto&s:p.segments){ss.push_back(encode_segment(s));size+=static_cast<std::uint32_t>(ss.back().size());}auto o=encode_packet_header(p.header,size,version);for(const auto&s:ss)o.insert(o.end(),s.begin(),s.end());return o;}
std::vector<std::uint8_t> encode_packets(std::span<const Packet>ps,bool preserve_raw){std::vector<std::uint8_t>o;for(const auto&p:ps){auto b=encode_packet(p,"",preserve_raw);o.insert(o.end(),b.begin(),b.end());}return o;}
std::vector<std::uint8_t> encode_mission_segment(const MissionSegment&m,bool edb,bool preserve){if(preserve&&!m.raw.empty())return m.raw;std::vector<std::uint8_t>o;adda(o,m.mission_plan,12);adda(o,m.flight_plan,12);addu(o,m.platform_type,1);adda(o,m.platform_configuration,10);if(!edb){addu(o,m.reference_year.value_or(0),2);addu(o,m.reference_month.value_or(0),1);addu(o,m.reference_day.value_or(0),1);}return o;}
std::vector<std::uint8_t> encode_free_text_segment(const FreeTextSegment&f,bool preserve){if(preserve&&!f.raw.empty())return f.raw;std::vector<std::uint8_t>o;adda(o,f.originator_id,10);adda(o,f.recipient_id,10);add(o,encode_bcs_a(f.text));return o;}
std::vector<std::uint8_t> encode_dwell_segment(const DwellSegment&d,const std::string&v,bool preserve){
  if(preserve&&!d.raw.empty())return d.raw;
  std::vector<std::uint8_t>o;addu(o,d.existence_mask,8);
  auto p=[&](dwell_mask::Mask field){return dwell_mask::contains(d.existence_mask,field);};
  const bool edb=!v.empty()&&v[0]=='5';
#define UF(B,FIELD,X,N) if(p(B))adduf(o,(long long)(X),N,FIELD)
#define SF(B,FIELD,X,N) if(p(B))addsf(o,(long long)(X),N,FIELD)
  UF(dwell_mask::d2_revisit_index,"dwell.revisit_index",d.revisit_index.value_or(0),2);
  UF(dwell_mask::d3_dwell_index,"dwell.dwell_index",d.dwell_index.value_or(0),2);
  UF(dwell_mask::d4_last_dwell_of_revisit,"dwell.last_dwell_of_revisit",d.last_dwell_of_revisit.value_or(false)?1:0,1);
  UF(dwell_mask::d5_target_report_count,"dwell.target_report_count",d.target_report_count.value_or((uint16_t)d.target_reports.size()),2);
  UF(dwell_mask::d6_dwell_time,"dwell.dwell_time_ms",d.dwell_time_ms.value_or(0),4);
  if(p(dwell_mask::d7_sensor_position_latitude))addsf(o,salat(d.sensor_latitude_deg.value_or(0),32),4,"dwell.sensor_latitude_deg");
  if(p(dwell_mask::d8_sensor_position_longitude))adduf(o,(long long)ba(d.sensor_longitude_deg.value_or(0),32),4,"dwell.sensor_longitude_deg");
  SF(dwell_mask::d9_sensor_position_altitude,"dwell.sensor_altitude_m",r(d.sensor_altitude_m.value_or(0)*100),4);
  if(p(dwell_mask::d10_latitude_scale_factor))addsf(o,salat(d.latitude_scale_deg.value_or(0),32),4,"dwell.latitude_scale_deg");
  if(p(dwell_mask::d11_longitude_scale_factor))adduf(o,(long long)ba(d.longitude_scale_deg.value_or(0),32),4,"dwell.longitude_scale_deg");
  UF(dwell_mask::d12_sensor_position_uncertainty_along_track,"dwell.sensor_position_uncertainty_along_track_m",r(d.sensor_position_uncertainty_along_track_m.value_or(0)*100),4);
  UF(dwell_mask::d13_sensor_position_uncertainty_cross_track,"dwell.sensor_position_uncertainty_cross_track_m",r(d.sensor_position_uncertainty_cross_track_m.value_or(0)*100),4);
  UF(dwell_mask::d14_sensor_position_uncertainty_altitude,"dwell.sensor_position_uncertainty_altitude_m",r(d.sensor_position_uncertainty_altitude_m.value_or(0)*10),2);
  if(p(dwell_mask::d15_sensor_track))adduf(o,(long long)ba(d.sensor_track_deg.value_or(0),16),2,"dwell.sensor_track_deg");
  UF(dwell_mask::d16_sensor_speed,"dwell.sensor_speed_mps",r(d.sensor_speed_mps.value_or(0)*1000),4);
  SF(dwell_mask::d17_sensor_vertical_velocity,"dwell.sensor_vertical_velocity_mps",r(d.sensor_vertical_velocity_mps.value_or(0)*10),1);
  UF(dwell_mask::d18_sensor_track_uncertainty,"dwell.sensor_track_uncertainty_deg",d.sensor_track_uncertainty_deg.value_or(0),1);
  UF(dwell_mask::d19_sensor_speed_uncertainty,"dwell.sensor_speed_uncertainty_mps",r(d.sensor_speed_uncertainty_mps.value_or(0)*1000),2);
  UF(dwell_mask::d20_sensor_vertical_velocity_uncertainty,"dwell.sensor_vertical_velocity_uncertainty_mps",r(d.sensor_vertical_velocity_uncertainty_mps.value_or(0)*100),2);
  if(p(dwell_mask::d21_platform_orientation_heading))adduf(o,(long long)ba(d.platform_heading_deg.value_or(0),16),2,"dwell.platform_heading_deg");
  if(p(dwell_mask::d22_platform_orientation_pitch))addsf(o,sa(d.platform_pitch_deg.value_or(0),16),2,"dwell.platform_pitch_deg");
  if(p(dwell_mask::d23_platform_orientation_roll))addsf(o,sa(d.platform_roll_deg.value_or(0),16),2,"dwell.platform_roll_deg");
  if(p(dwell_mask::d24_dwell_area_center_latitude))addsf(o,salat(d.dwell_area_center_latitude_deg.value_or(0),32),4,"dwell.dwell_area_center_latitude_deg");
  if(p(dwell_mask::d25_dwell_area_center_longitude))adduf(o,(long long)ba(d.dwell_area_center_longitude_deg.value_or(0),32),4,"dwell.dwell_area_center_longitude_deg");
  UF(dwell_mask::d26_dwell_area_range_half_extent,"dwell.dwell_area_range_half_extent_km",r(d.dwell_area_range_half_extent_km.value_or(0)*128),2);
  if(p(dwell_mask::d27_dwell_area_dwell_angle_half_extent))adduf(o,(long long)ba(d.dwell_area_angle_half_extent_deg.value_or(0),16),2,"dwell.dwell_area_angle_half_extent_deg");
  if(p(dwell_mask::d28_sensor_orientation_heading))adduf(o,(long long)ba(d.sensor_orientation_heading_deg.value_or(0),16),2,"dwell.sensor_orientation_heading_deg");
  if(p(dwell_mask::d29_sensor_orientation_pitch))addsf(o,sa(d.sensor_orientation_pitch_deg.value_or(0),16),2,"dwell.sensor_orientation_pitch_deg");
  if(p(dwell_mask::d30_sensor_orientation_roll))addsf(o,sa(d.sensor_orientation_roll_deg.value_or(0),16),2,"dwell.sensor_orientation_roll_deg");
  UF(dwell_mask::d31_minimum_detectable_velocity,"dwell.minimum_detectable_velocity_mps",r(d.minimum_detectable_velocity_mps.value_or(0)*10),1);

  std::size_t ti=0;
  for(const auto&t:d.target_reports){
    const auto prefix=std::string("target[")+std::to_string(ti)+"].";
    auto uf=[&](const char*name,long long x,std::size_t n){adduf(o,x,n,(prefix+name).c_str());};
    auto sf=[&](const char*name,long long x,std::size_t n){addsf(o,x,n,(prefix+name).c_str());};
    if(p(dwell_mask::d32_1_mti_report_index))uf("mti_report_index",t.mti_report_index.value_or(0),2);
    if(p(dwell_mask::d32_2_target_location_hi_res_latitude))sf("latitude_deg",salat(t.latitude_deg.value_or(0),32),4);
    if(p(dwell_mask::d32_3_target_location_hi_res_longitude))uf("longitude_deg",(long long)ba(t.longitude_deg.value_or(0),32),4);
    if(p(dwell_mask::d32_4_target_location_delta_latitude))sf("delta_latitude",t.delta_latitude.value_or(0),2);
    if(p(dwell_mask::d32_5_target_location_delta_longitude))sf("delta_longitude",t.delta_longitude.value_or(0),2);
    if(p(dwell_mask::d32_6_target_location_geodetic_height))sf("geodetic_height_m",r(t.geodetic_height_m.value_or(0)*(edb?100:1)),edb?4:2);
    if(p(dwell_mask::d32_7_target_velocity_line_of_sight_component))sf("line_of_sight_velocity_mps",r(t.line_of_sight_velocity_mps.value_or(0)*100),2);
    if(p(dwell_mask::d32_8_target_wrap_velocity))uf("wrap_velocity_mps",r(t.wrap_velocity_mps.value_or(0)*100),2);
    if(p(dwell_mask::d32_9_target_snr))sf("snr_db",r(t.snr_db.value_or(0)*(edb?100:1)),edb?2:1);
    if(p(dwell_mask::d32_10_target_classification))uf("classification",t.classification.value_or(0),1);
    if(p(dwell_mask::d32_11_target_classification_probability))uf("classification_probability_pct",t.classification_probability_pct.value_or(0),1);
    if(p(dwell_mask::d32_12_target_measurement_uncertainty_slant_range))uf("slant_range_uncertainty_m",r(t.slant_range_uncertainty_m.value_or(0)*100),2);
    if(p(dwell_mask::d32_13_target_measurement_uncertainty_cross_range))uf("cross_range_uncertainty_m",r(t.cross_range_uncertainty_m.value_or(0)*10),2);
    if(p(dwell_mask::d32_14_target_measurement_uncertainty_height))uf("height_uncertainty_m",t.height_uncertainty_m.value_or(0),1);
    if(p(dwell_mask::d32_15_target_measurement_uncertainty_radial_velocity))uf("radial_velocity_uncertainty_mps",r(t.radial_velocity_uncertainty_mps.value_or(0)*100),2);
    if(p(dwell_mask::d32_16_truth_tag_application))uf("truth_tag_application",t.truth_tag_application.value_or(0),1);
    if(p(dwell_mask::d32_17_truth_tag_entity))uf("truth_tag_entity",t.truth_tag_entity.value_or(0),4);
    if(p(dwell_mask::d32_18_target_radar_cross_section))sf("radar_cross_section_dbsm",r(t.radar_cross_section_dbsm.value_or(0)*(edb?100:2)),edb?2:1);
    ++ti;
  }
#undef UF
#undef SF
  return o;
}
}
