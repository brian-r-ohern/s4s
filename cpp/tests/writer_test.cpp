// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/writer.hpp"
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
int main(){
 std::ifstream f("test-data/4607/Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607",std::ios::binary);std::vector<std::uint8_t>b((std::istreambuf_iterator<char>(f)),{});auto ps=stanag4607::read_packets(b);auto exact=stanag4607::encode_packets(ps,true);if(exact!=b)throw std::runtime_error("packet raw regeneration mismatch");
 bool checked=false;for(const auto&p:ps)for(const auto&s:p.segments)if(s.header.segment_type_wire_value()==2){auto d=stanag4607::decode_dwell_segment(s.payload,true,p.header.version_id,p.header.framing_family);auto w=stanag4607::encode_dwell_segment(d,p.header.version_id,false);if(w!=s.payload)throw std::runtime_error("dwell canonical regeneration mismatch");checked=true;break;}if(!checked)throw std::runtime_error("no dwell");
 // RC2 Form-A regression: fixed-width fields are space padded and legacy NULs
 // are canonicalized; Free Text F3 is also Form A rather than arbitrary bytes.
 stanag4607::FreeTextSegment ft; ft.originator_id=std::string("Test Data\0",10); ft.recipient_id=std::string("RX\0",3); ft.text=std::string("Hello\0World",11);
 auto fw=stanag4607::encode_free_text_segment(ft,false);
 if(fw.size()!=31)throw std::runtime_error("Free Text canonical size mismatch");
 if(fw[9]!=0x20 || fw[12]!=0x20 || fw[25]!=0x20)throw std::runtime_error("Free Text Form-A NUL was not canonicalized");
 for(auto c:fw)if(c<0x20||c>0x7e)throw std::runtime_error("Free Text writer emitted non-BCS byte");
 stanag4607::MissionSegment fm; fm.mission_plan="M";fm.flight_plan="F";fm.platform_configuration=std::string("Test\0M",6);
 auto mw=stanag4607::encode_mission_segment(fm,true,false); if(mw[29]!=0x20)throw std::runtime_error("Mission M4 Form-A NUL was not canonicalized");
 stanag4607::PacketHeader fh;fh.framing_family="legacy";fh.header_size=32;fh.version_id="40";fh.nationality="US";fh.security_classification=stanag4607::SecurityClassification::Unclassified;fh.security_classification_system="US";fh.platform_id=std::string("Test Data\0",10);
 auto ph=stanag4607::encode_packet_header(fh,32,"40");if(ph[23]!=0x20)throw std::runtime_error("Packet P8 Form-A NUL was not canonicalized");
 bool bad_bcs=false;ft.text=std::string("bad\x01",4);try{(void)stanag4607::encode_free_text_segment(ft,false);}catch(const std::invalid_argument&){bad_bcs=true;}if(!bad_bcs)throw std::runtime_error("non-BCS Free Text character was accepted");

 // v0.15.3 diagnostics: a U16 Target Wrap Velocity must name the field.
 stanag4607::DwellSegment rd; rd.existence_mask=stanag4607::dwell_mask::d5_target_report_count|stanag4607::dwell_mask::d32_8_target_wrap_velocity; rd.target_report_count=1;
 stanag4607::TargetReport rt; rt.wrap_velocity_mps=700.0; rd.target_reports.push_back(rt);
 bool range_named=false;try{(void)stanag4607::encode_dwell_segment(rd,"50",false);}catch(const std::overflow_error&e){std::string m=e.what();range_named=m.find("target[0].wrap_velocity_mps")!=std::string::npos&&m.find("U16")!=std::string::npos;}
 if(!range_named)throw std::runtime_error("range error did not identify target wrap velocity");

 // v0.15.3 regression: D14 Sensor Position Uncertainty - Altitude uses 0.1 m units.
 stanag4607::DwellSegment ad; ad.existence_mask=stanag4607::dwell_mask::d14_sensor_position_uncertainty_altitude; ad.sensor_position_uncertainty_altitude_m=1050.0;
 auto aw=stanag4607::encode_dwell_segment(ad,"40",false); auto ad2=stanag4607::decode_dwell_segment(aw,true,"40","legacy");
 if(!ad2.sensor_position_uncertainty_altitude_m || *ad2.sensor_position_uncertainty_altitude_m!=1050.0)throw std::runtime_error("D14 altitude uncertainty scale mismatch");
 return 0;
}
