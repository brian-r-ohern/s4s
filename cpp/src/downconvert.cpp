// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/segments.hpp"
#include "stanag4607/writer.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace stanag4607;
namespace {
constexpr const char* VERSION="1.0.0";
struct Opt{std::string in,out,target="40",pss,report;};
std::vector<uint8_t> rf(const std::string&p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("cannot open input file: "+p);return {std::istreambuf_iterator<char>(f),{}};}
void wf(const std::string&p,const std::vector<uint8_t>&b){std::ofstream f(p,std::ios::binary);if(!f)throw std::runtime_error("cannot open output file: "+p);f.write((const char*)b.data(),b.size());}
std::vector<uint8_t> sb(uint8_t t,const std::vector<uint8_t>&body){auto h=encode_segment_header(t,(uint32_t)body.size()+5);h.insert(h.end(),body.begin(),body.end());return h;}
void help(){std::cout<<"stanag4607-downconvert "<<VERSION<<R"(
Usage: stanag4607-downconvert INPUT -o OUTPUT [options]

Conservatively down-convert Edition B (5x) data to Edition A V40.

Options:
  -o, --output FILE            Required legacy output file.
  --target-version 40          Target version (V40 is the declared target).
  --pss-output FILE            Packet Security companion; default OUTPUT.pss.utf8.
  --conversion-report FILE     Action ledger; default OUTPUT.conversion.txt.
  --version                    Print version.
  -h, --help                   Show help.

The converter never invents legacy enum mappings. Packet Security Segments are
removed from the 4607 stream and each unique representation is preserved in the
UTF-8 companion. Edition-B Maritime Mode and HRR structures are dropped when
not representable in V40 and are recorded in the conversion report. Target
Report fields with expanded Edition-B precision are quantized to V40 precision
by the shared writer and counted in the report.
)";}
Opt args(int ac,char**av){Opt o;for(int i=1;i<ac;i++){std::string a=av[i];auto v=[&](){if(++i>=ac)throw std::runtime_error("missing value for "+a);return std::string(av[i]);};if(a=="-o"||a=="--output")o.out=v();else if(a=="--target-version")o.target=v();else if(a=="--pss-output")o.pss=v();else if(a=="--conversion-report")o.report=v();else if(a=="--version"){std::cout<<"stanag4607-downconvert "<<VERSION<<"\n";exit(0);}else if(a=="-h"||a=="--help"){help();exit(0);}else if(!a.empty()&&a[0]=='-')throw std::runtime_error("unknown option: "+a);else if(o.in.empty())o.in=a;else throw std::runtime_error("only one input file is supported");}if(o.in.empty())throw std::runtime_error("no input file specified");if(o.out.empty())throw std::runtime_error("output is required (-o/--output)");if(o.target!="40")throw std::runtime_error("the down-converter supports --target-version 40 only");if(o.pss.empty())o.pss=o.out+".pss.utf8";if(o.report.empty())o.report=o.out+".conversion.txt";return o;}
std::string syntax_name(int s){switch(s){case 0:return"STANAG 4774/XML";case 1:return"ISM.XML";case 2:return"US human-readable";case 3:return"nation human-readable";default:return"syntax "+std::to_string(s);}}
double q(double v,double scale){return std::round(v*scale)/scale;}

void U(std::vector<uint8_t>&o,uint64_t v,int n){for(int i=n-1;i>=0;--i)o.push_back((v>>(8*i))&255);}
void S(std::vector<uint8_t>&o,int64_t v,int n){auto u=(uint64_t)v;for(int i=n-1;i>=0;--i)o.push_back((u>>(8*i))&255);}
uint64_t BA(double d,int bits){d=fmod(d,360.0);if(d<0)d+=360;return (uint64_t)llround(d*ldexp(1.0,bits)/360.0);}
int64_t SA(double d,int bits){return (int64_t)llround(d*ldexp(1.0,bits-1)/180.0);}
std::vector<uint8_t> job40(const JobDefinitionSegment&j){std::vector<uint8_t>o;U(o,j.job_id.value_or(0),4);U(o,j.sensor_type.value_or(0),1);auto sm=j.sensor_model.value_or("");for(int i=0;i<6;i++)o.push_back(i<(int)sm.size()?sm[i]:' ');U(o,j.target_filtering_flag.value_or(0),1);U(o,j.priority.value_or(0),1);for(int i=0;i<4;i++){auto pt=i<(int)j.bounding_area.size()?j.bounding_area[i]:std::pair<double,double>{0,0};S(o,SA(pt.first*2,32),4);U(o,BA(pt.second,32),4);}U(o,j.radar_mode.value_or(0),1);U(o,j.nominal_revisit_interval_ds.value_or(0),2);U(o,llround(j.position_uncertainty_along_track_m.value_or(0)*10),2);U(o,llround(j.position_uncertainty_cross_track_m.value_or(0)*10),2);U(o,llround(j.position_uncertainty_altitude_m.value_or(0)*10),2);U(o,j.track_heading_uncertainty_deg.value_or(0),1);U(o,llround(j.sensor_speed_uncertainty_mps.value_or(0)*1000),2);U(o,llround(j.slant_range_stddev_m.value_or(0)*100),2);U(o,BA(j.cross_range_stddev_deg.value_or(0),16),2);U(o,llround(j.target_velocity_los_stddev_mps.value_or(0)*100),2);U(o,llround(j.minimum_detectable_velocity_mps.value_or(0)*10),1);U(o,j.detection_probability_pct.value_or(0),1);U(o,j.false_alarm_density_db.value_or(0),1);U(o,j.terrain_elevation_model.value_or(0),1);U(o,j.geoid_model.value_or(0),1);return o;}
struct Stats{uint64_t packets=0,segments=0,pss=0,pss_packets=0,security_indicator_bits_cleared=0,hrr=0,maritime=0,mission_dates=0,dwells=0,targets=0,height_q=0,snr_q=0,rcs_q=0;};
}
int main(int ac,char**av){try{auto o=args(ac,av);auto bytes=rf(o.in);auto ps=read_packets(bytes);if(ps.empty())throw std::runtime_error("input contains no packets");for(auto&p:ps)if(p.header.framing_family!="edition-b")throw std::runtime_error("input contains non-Edition-B packet; down-converter requires a 5x input stream");
 Stats st;std::vector<uint8_t> output;std::map<std::string,std::pair<int,std::string>> unique_pss;std::map<int,uint64_t> dropped_types;
 for(const auto&p:ps){st.packets++;bool packet_had_pss=false;std::vector<std::vector<uint8_t>> segs;for(const auto&s:p.segments){st.segments++;auto t=s.header.segment_type_wire_value();
   if(t==103){packet_had_pss=true;auto x=decode_packet_security_segment(s.payload,false);st.pss++;std::string key=std::to_string((int)x.syntax)+"\0"+x.text;unique_pss.emplace(key,std::make_pair((int)x.syntax,x.text));continue;}
   if(t==3){st.hrr++;dropped_types[t]++;continue;}
   if(t==4){st.maritime++;dropped_types[t]++;continue;}
   if(t==1){auto m=decode_mission_segment(s.payload,true,false);if(p.header.reference_year&&p.header.reference_month&&p.header.reference_day){m.reference_year=p.header.reference_year;m.reference_month=p.header.reference_month;m.reference_day=p.header.reference_day;st.mission_dates++;}else throw std::runtime_error("Edition B packet lacks reference date required to reconstruct V40 Mission segment");segs.push_back(sb(1,encode_mission_segment(m,false,false)));continue;}
   if(t==5){auto j=decode_job_definition_segment(s.payload,true,false);segs.push_back(sb(5,job40(j)));continue;}
   if(t==2){auto d=decode_dwell_segment(s.payload,false,p.header.version_id,p.header.framing_family);if(!dwell_mask::contains(d.existence_mask,dwell_mask::d6_dwell_time)){if(!p.header.timestamp_ms)throw std::runtime_error("Edition B packet lacks timestamp required to reconstruct mandatory V40 Dwell Time");d.existence_mask=dwell_mask::with(d.existence_mask,dwell_mask::d6_dwell_time);d.dwell_time_ms=*p.header.timestamp_ms;}st.dwells++;st.targets+=d.target_reports.size();for(const auto&r:d.target_reports){if(r.geodetic_height_m&&std::fabs(*r.geodetic_height_m-q(*r.geodetic_height_m,1.0))>1e-9)st.height_q++;if(r.snr_db&&std::fabs(*r.snr_db-q(*r.snr_db,1.0))>1e-9)st.snr_q++;if(r.radar_cross_section_dbsm&&std::fabs(*r.radar_cross_section_dbsm-q(*r.radar_cross_section_dbsm,2.0))>1e-9)st.rcs_q++;}segs.push_back(sb(2,encode_dwell_segment(d,"40",false)));continue;}
   uint8_t lt=t;if(t==7)lt=10;else if(t==8)lt=12;else if(t==9)lt=13;segs.push_back(sb(lt,s.payload));
 }
 uint32_t size=32;for(auto&b:segs)size+=(uint32_t)b.size();auto legacy_h=p.header;
 if(packet_had_pss){st.pss_packets++;if((legacy_h.security_code & packet_security_indicator_mask)!=0){legacy_h.security_code=security_code_without_packet_security_indicator(legacy_h.security_code);st.security_indicator_bits_cleared++;}}
 legacy_h.framing_family="legacy";legacy_h.header_size=32;legacy_h.reference_year.reset();legacy_h.reference_month.reset();legacy_h.reference_day.reset();legacy_h.timestamp_ms.reset();auto h=encode_packet_header(legacy_h,size,"40");output.insert(output.end(),h.begin(),h.end());for(auto&b:segs)output.insert(output.end(),b.begin(),b.end());}
 wf(o.out,output);
 {std::ofstream f(o.pss,std::ios::binary);if(!f)throw std::runtime_error("cannot create Packet Security companion: "+o.pss);f<<"S4S Packet Security preservation companion\n"<<"source="<<o.in<<"\nunique_representations="<<unique_pss.size()<<"\n\n";size_t n=0;for(auto&[k,v]:unique_pss){f<<"===== Packet Security representation "<<++n<<" =====\n"<<"syntax="<<v.first<<"\ntype="<<syntax_name(v.first)<<"\nbytes="<<v.second.size()<<"\n----- content -----\n"<<v.second<<"\n----- end content -----\n\n";}}
 {std::ofstream f(o.report);if(!f)throw std::runtime_error("cannot create conversion report: "+o.report);f<<"S4S Edition B down-conversion action report\n"<<"tool_version="<<VERSION<<"\nsource="<<o.in<<"\noutput="<<o.out<<"\ntarget_version=40\n\n";
  f<<"SUMMARY\ninput_packets="<<st.packets<<"\ninput_segments="<<st.segments<<"\noutput_bytes="<<output.size()<<"\npacket_security_segments_dropped="<<st.pss<<"\npacket_security_packets="<<st.pss_packets<<"\npacket_security_indicator_bits_cleared="<<st.security_indicator_bits_cleared<<"\nunique_packet_security_representations_preserved="<<unique_pss.size()<<"\nhrr_segments_dropped="<<st.hrr<<"\nmaritime_mode_segments_dropped="<<st.maritime<<"\nmission_reference_dates_reconstructed="<<st.mission_dates<<"\ndwells_reencoded="<<st.dwells<<"\ntarget_reports_reencoded="<<st.targets<<"\nheight_precision_reductions="<<st.height_q<<"\nsnr_precision_reductions="<<st.snr_q<<"\nrcs_precision_reductions="<<st.rcs_q<<"\n\nACTIONS\n";
  f<<"- Packet Security: dropped from V40 output; each unique syntax+content representation preserved in "<<o.pss<<".\n";
  f<<"- Packet Header: Edition B 48-byte framing rewritten as V40 32-byte framing; Edition B reference date/timestamp framing removed.\n";
  if(st.pss_packets)f<<"- Packet Header Security Code: cleared only the 0x8000 Packet Security indicator bit on "<<st.security_indicator_bits_cleared<<" packet(s) from which Packet Security was removed; all other Security Code bits were preserved.\n";
  if(st.mission_dates)f<<"- Mission: V40 reference date reconstructed from Edition B packet-header reference date for "<<st.mission_dates<<" Mission segment(s).\n";
  if(st.hrr)f<<"- HRR: "<<st.hrr<<" Edition-B HRR segment(s) intentionally dropped because the expanded representation is not safely representable in V40.\n";
  if(st.maritime)f<<"- Maritime Mode: "<<st.maritime<<" Edition-B-only segment(s) intentionally dropped; no legacy type-4 mapping was invented.\n";
  f<<"- Segment type numbering: Edition B Test/Status 7->legacy 10, Processing History 8->12, Platform Location 9->13. Other enumeration values are preserved as-is; no platform/sensor enum translation is invented.\n";
  f<<"- Dwell/Target Reports: re-encoded using V40 field widths/scales. Quantized values: height="<<st.height_q<<", SNR="<<st.snr_q<<", RCS="<<st.rcs_q<<".\n";
  f<<"\nLOSS_CLASSIFICATION\nexact_or_semantic_preservation=packet identity/security enums/platform and sensor enum values where representable\nrepresentation_changed=Edition B framing and renumbered common segment types\nprecision_reduced=expanded target height/SNR/RCS fields as counted above\ndropped_but_externally_preserved=Packet Security\ndropped=Edition-B-only HRR and Maritime Mode when present\n";}
 std::cout<<"stanag4607-downconvert "<<VERSION<<"\nInput packets: "<<st.packets<<"\nOutput bytes: "<<output.size()<<"\nPacket Security segments preserved externally: "<<st.pss<<" ("<<unique_pss.size()<<" unique)\nHRR segments dropped: "<<st.hrr<<"\nMaritime Mode segments dropped: "<<st.maritime<<"\nPrecision reductions: height="<<st.height_q<<" snr="<<st.snr_q<<" rcs="<<st.rcs_q<<"\nCompanion: "<<o.pss<<"\nReport: "<<o.report<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<"stanag4607-downconvert "<<VERSION<<"\nerror: "<<e.what()<<"\n";return 2;}}
