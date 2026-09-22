// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/segments.hpp"
#include "stanag4607/writer.hpp"
#include "stanag4607/validation.hpp"
#include "stanag4607/geojson.hpp"
#include "stanag4607/time_order.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace stanag4607;
namespace {
constexpr const char* VERSION="1.0.1"; constexpr double EARTH=6371008.8;
struct Opt{std::vector<std::string> inputs;std::string in,out,out_basename,platform,set_platform,set_plan,set_nat,set_text,set_file;std::optional<uint32_t> mission,job,set_mission,set_job;std::optional<int> set_cls,syntax;std::string set_version,output_format="stanag4607";std::optional<double> snrmin,snrmax,rmin,rmax,radius;std::optional<std::pair<double,double>> point,ul,lr;std::optional<long long> start,end;bool noempty=false;bool time_sort=false;std::string packetization="streaming";uint32_t packet_max_size=65535;};
std::vector<uint8_t> rf(const std::string&p){std::ifstream f(p,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("cannot open input file: "+p);const auto end=f.tellg();if(end<0)throw std::runtime_error("cannot determine input size: "+p);std::vector<uint8_t>b(static_cast<std::size_t>(end));f.seekg(0);if(!b.empty()&&!f.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size())))throw std::runtime_error("cannot read input file: "+p);return b;} void wf(const std::string&p,const std::vector<uint8_t>&b){std::ofstream f(p,std::ios::binary);if(!f)throw std::runtime_error("cannot open output file: "+p);f.write((const char*)b.data(),b.size());}
std::pair<double,double> ll(const std::string&s){auto c=s.find(',');if(c==std::string::npos)throw std::runtime_error("coordinate must be LAT,LON");return {std::stod(s.substr(0,c)),std::stod(s.substr(c+1))};}
long long days(int y,unsigned m,unsigned d){y-=m<=2;int e=(y>=0?y:y-399)/400;unsigned yo=y-e*400;int mp=(int)m+(m>2?-3:9);unsigned doy=(153*mp+2)/5+d-1;unsigned doe=yo*365+yo/4-yo/100+doy;return (long long)e*146097+doe-719468;}
long long iso(const std::string&s){int y,m,d,H=0,M=0;double S=0;char z; if(sscanf(s.c_str(),"%d-%d-%dT%d:%d:%lf%c",&y,&m,&d,&H,&M,&S,&z)<6)throw std::runtime_error("time must be ISO-8601 UTC");return days(y,m,d)*86400000LL+H*3600000LL+M*60000LL+(long long)std::llround(S*1000);}
double hav(std::pair<double,double>a,std::pair<double,double>b){auto r=[](double x){return x*3.14159265358979323846/180;};double p1=r(a.first),p2=r(b.first),dp=p2-p1,dl=r(b.second-a.second);double h=sin(dp/2)*sin(dp/2)+cos(p1)*cos(p2)*sin(dl/2)*sin(dl/2);return 2*EARTH*asin(std::min(1.0,sqrt(h)));}
bool box(std::pair<double,double>p,std::pair<double,double>ul,std::pair<double,double>lr){double n=std::max(ul.first,lr.first),s=std::min(ul.first,lr.first);if(p.first<s||p.first>n)return false;double w=ul.second,e=lr.second;return w<=e?(p.second>=w&&p.second<=e):(p.second>=w||p.second<=e);}
std::optional<std::pair<double,double>> pos(const TargetReport&t,const DwellSegment&d){if(t.latitude_deg&&t.longitude_deg)return{{*t.latitude_deg,*t.longitude_deg}};if(t.delta_latitude&&t.delta_longitude&&d.latitude_scale_deg&&d.longitude_scale_deg&&d.dwell_area_center_latitude_deg&&d.dwell_area_center_longitude_deg)return{{*d.dwell_area_center_latitude_deg+*t.delta_latitude**d.latitude_scale_deg,*d.dwell_area_center_longitude_deg+*t.delta_longitude**d.longitude_scale_deg}};return{};}
bool targ(const TargetReport&t,const DwellSegment&d,const Opt&o){if(o.snrmin&&(!t.snr_db||*t.snr_db<*o.snrmin))return false;if(o.snrmax&&(!t.snr_db||*t.snr_db>*o.snrmax))return false;if(o.rmin&&(!t.line_of_sight_velocity_mps||*t.line_of_sight_velocity_mps<*o.rmin))return false;if(o.rmax&&(!t.line_of_sight_velocity_mps||*t.line_of_sight_velocity_mps>*o.rmax))return false;if(o.point||o.ul){auto p=pos(t,d);if(!p)return false;if(o.point&&hav(*o.point,*p)>*o.radius)return false;if(o.ul&&!box(*p,*o.ul,*o.lr))return false;}return true;}
std::vector<uint8_t> segbytes(int type,const std::vector<uint8_t>&body){auto h=encode_segment_header((uint8_t)type,(uint32_t)body.size()+5);h.insert(h.end(),body.begin(),body.end());return h;}
void add(std::vector<uint8_t>&a,const std::vector<uint8_t>&b){a.insert(a.end(),b.begin(),b.end());}
SecurityClassificationValue cls(int v){switch(v){case 1:return SecurityClassification::TopSecret;case 2:return SecurityClassification::Secret;case 3:return SecurityClassification::Confidential;case 4:return SecurityClassification::Restricted;case 5:return SecurityClassification::Unclassified;default:return UnknownEnumValue{(uint8_t)v};}}
int clsval(const std::string&s){std::string u=s;std::transform(u.begin(),u.end(),u.begin(),::toupper);if(u=="TOP_SECRET"||u=="TOP-SECRET")return 1;if(u=="SECRET")return 2;if(u=="CONFIDENTIAL")return 3;if(u=="RESTRICTED")return 4;if(u=="UNCLASSIFIED")return 5;return std::stoi(s);}
std::vector<uint8_t> jobB(const JobDefinitionSegment&j){
  const auto m=job_definition_mask::named_fields;std::vector<uint8_t>o;
  auto U=[&](const char*field,long long v,int n){
    const auto bits=n*8;const auto maxv=n>=8?std::numeric_limits<uint64_t>::max():((uint64_t{1}<<bits)-1);
    if(v<0||static_cast<uint64_t>(v)>maxv)throw std::overflow_error(std::string("job_definition.")+field+" value="+std::to_string(v)+" out of range for U"+std::to_string(bits)+" (0.."+std::to_string(maxv)+")");
    for(int i=n-1;i>=0;--i)o.push_back((static_cast<uint64_t>(v)>>(8*i))&255);
  };
  auto S=[&](const char*field,long long v,int n){
    const auto bits=n*8;const auto lo=n>=8?std::numeric_limits<int64_t>::min():-(int64_t{1}<<(bits-1));const auto hi=n>=8?std::numeric_limits<int64_t>::max():((int64_t{1}<<(bits-1))-1);
    if(v<lo||v>hi)throw std::overflow_error(std::string("job_definition.")+field+" value="+std::to_string(v)+" out of range for I"+std::to_string(bits)+" ("+std::to_string(lo)+".."+std::to_string(hi)+")");
    auto uv=static_cast<uint64_t>(v);for(int i=n-1;i>=0;--i)o.push_back((uv>>(8*i))&255);
  };
  auto BA=[](double d,int bits){d=fmod(d,360.0);if(d<0)d+=360;return (uint64_t)llround(d*ldexp(1.0,bits)/360.0);};
  auto SA=[](double d,int bits){return (long long)llround(d*ldexp(1.0,bits-1)/180.0);};
  U("existence_mask",m,4);U("job_id",j.job_id.value_or(0),4);U("sensor_type",j.sensor_type.value_or(0),1);
  auto sm=j.sensor_model.value_or("");for(int i=0;i<6;i++)o.push_back(i<(int)sm.size()?sm[i]:' ');
  U("target_filtering_flag",j.target_filtering_flag.value_or(0),1);U("priority",j.priority.value_or(0),1);
  for(int i=0;i<4;i++){auto pt=i<(int)j.bounding_area.size()?j.bounding_area[i]:std::pair<double,double>{0,0};S(("bounding_area["+std::to_string(i)+"].latitude").c_str(),SA(pt.first*2,32),4);U(("bounding_area["+std::to_string(i)+"].longitude").c_str(),(long long)BA(pt.second,32),4);}
  U("radar_mode",j.radar_mode.value_or(0),1);U("nominal_revisit_interval_ds",j.nominal_revisit_interval_ds.value_or(0),2);
  U("position_uncertainty_along_track_m",llround(j.position_uncertainty_along_track_m.value_or(0)*10),2);
  U("position_uncertainty_cross_track_m",llround(j.position_uncertainty_cross_track_m.value_or(0)*10),2);
  U("position_uncertainty_altitude_m",llround(j.position_uncertainty_altitude_m.value_or(0)*10),2);
  U("track_heading_uncertainty_deg",j.track_heading_uncertainty_deg.value_or(0),1);
  U("sensor_speed_uncertainty_mps",llround(j.sensor_speed_uncertainty_mps.value_or(0)*1000),2);
  U("slant_range_stddev_m",llround(j.slant_range_stddev_m.value_or(0)*100),2);
  U("cross_range_stddev_deg",(long long)BA(j.cross_range_stddev_deg.value_or(0),16),2);
  U("target_velocity_los_stddev_mps",llround(j.target_velocity_los_stddev_mps.value_or(0)*100),2);
  U("minimum_detectable_velocity_mps",llround(j.minimum_detectable_velocity_mps.value_or(0)*10),1);
  U("detection_probability_pct",j.detection_probability_pct.value_or(0),1);
  U("false_alarm_density_db",j.false_alarm_density_db.value_or(0),1);
  U("terrain_elevation_model",j.terrain_elevation_model.value_or(0),1);
  U("geoid_model",j.geoid_model.value_or(0),1);
  return o;
}
void help(){std::cout<<"stanag4607-filter "<<VERSION<<R"HELP(

Usage:
  stanag4607-filter [options] INPUT -o OUTPUT
  stanag4607-filter [options] INPUT... --out-basename PREFIX

Filter Target Reports/Dwells, edit selected metadata, and optionally rewrite
STANAG 4607 to another supported version. All active selection criteria are
ANDed. Target-level filtering rebuilds affected Dwells, updates Target Report
Count, Segment Size, and Packet Size.

Selection options:
  --platform-id ID             Keep packets with Platform ID.
  --mission-id ID              Keep packets with Mission ID.
  --job-id ID                  Keep packets with Job ID.
  --start-time ISO8601         Inclusive lower Dwell-time bound (UTC if no zone).
  --end-time ISO8601           Inclusive upper Dwell-time bound.
  --point LAT,LON              Target-centered radial spatial filter.
  --radius-m METERS            Radius for --point; required with --point.
  --upper-left LAT,LON         Upper-left corner of target bounding rectangle.
  --lower-right LAT,LON        Lower-right corner; required with --upper-left.
  --snr-min VALUE              Inclusive minimum Target Report SNR.
  --snr-max VALUE              Inclusive maximum Target Report SNR.
  --rdot-min VALUE             Inclusive minimum radial velocity/range rate m/s.
  --rdot-max VALUE             Inclusive maximum radial velocity/range rate m/s.
  --no-empty-dwells            Remove original or filter-produced zero-target Dwells.

Editing / output options:
  -o, --output FILE            Output file for a single input.
  --out-basename PREFIX        Batch output prefix; output is PREFIX + input basename.
                               Accepts multiple inputs and wildcard patterns.
  --output-format FORMAT       stanag4607 (default) or geojson.
  --time-sort                 Context-aware chronological ordering (explicit opt-in).
  --no-time-sort              Preserve input packet order (the default).
  --set-platform-id ID         Rewrite Packet Header Platform ID.
  --set-mission-id ID          Rewrite Packet Header Mission ID.
  --set-mission-plan TEXT      Rewrite Mission Segment Mission Plan.
  --set-nationality XX         Rewrite Packet Header Nationality.
  --set-classification VALUE   UNCLASSIFIED, RESTRICTED, CONFIDENTIAL,
                               SECRET, TOP_SECRET, or numeric E8 value.
  --set-job-id ID              Rewrite Packet Header/Job Definition Job ID.
  --set-version VV             Rewrite version. Legacy -> Edition B (5x) is
                               supported; P15 is derived from time-bearing
                               segments and matching packet context. Edition B
                               -> legacy uses the separate
                               conservative stanag4607-downconvert tool.
  --set-security-syntax VALUE  Edition B Packet Security syntax. Named values:
                               stanag4774 (or stanag-4774) = PS1 0; ism.xml = 1;
                               us-human-readable = 2; nation-human-readable = 3.
                               human-readable auto-selects 2 for US, otherwise 3.
                               Numeric PS1 values 0..3 are also accepted.
  --set-packet-security-text TEXT
  --set-packet-security-file FILE  Read PS2 text from UTF-8 FILE (recommended for XML).
                               Insert/replace Edition B Packet Security PS2 text.
  --set-text-classification TEXT
                               Alias for --set-packet-security-text.
  --packetization MODE         streaming (default) or bundled. Bundled mode
                               combines adjacent compatible Edition B Dwell/
                               Platform Location segments for archival/storage use.
  --packet-max-size BYTES      Maximum output packet size in bundled mode;
                               default 65535. May be increased up to the 32-bit
                               STANAG 4607 packet-size field limit.

General:
  --version                    Print version and exit.
  -h, --help                   Show this complete help and exit.

Examples:
  stanag4607-filter input.4607 -o out.4607 --snr-min 12 --no-empty-dwells
  stanag4607-filter input.4607 -o area.4607 --point 36.92,-76.02 --radius-m 5000
  stanag4607-filter input.4607 -o interval.geojson --output-format geojson --start-time 2026-08-20T12:00:00Z --end-time 2026-08-20T12:15:00Z
  stanag4607-filter input.4607 -o edb.4607 --set-version 50
  stanag4607-filter edb.4607 -o marked.4607 --set-security-syntax human-readable --set-packet-security-text "UNCLASSIFIED//TEST"
  stanag4607-filter input.4607 -o archival.4607 --set-version 50 --packetization bundled --packet-max-size 65535

Exit status:
  0  success
  2  command-line, filtering, conversion, or write error
)HELP";}
Opt args(int ac,char**av){Opt o;for(int i=1;i<ac;i++){std::string a=av[i];auto v=[&](){if(++i>=ac)throw std::runtime_error("missing value for "+a);return std::string(av[i]);};
if(a.rfind("--point=",0)==0)o.point=ll(a.substr(8));else if(a.rfind("--upper-left=",0)==0)o.ul=ll(a.substr(13));else if(a.rfind("--lower-right=",0)==0)o.lr=ll(a.substr(14));
else if(a=="-o"||a=="--output")o.out=v();else if(a=="--out-basename"||a=="--outbasename")o.out_basename=v();else if(a=="--output-format")o.output_format=v();else if(a=="--platform-id")o.platform=v();else if(a=="--mission-id")o.mission=stoul(v());else if(a=="--job-id")o.job=stoul(v());
else if(a=="--set-platform-id")o.set_platform=v();else if(a=="--set-mission-id")o.set_mission=stoul(v());else if(a=="--set-job-id")o.set_job=stoul(v());else if(a=="--set-mission-plan")o.set_plan=v();else if(a=="--set-nationality")o.set_nat=v();else if(a=="--set-classification")o.set_cls=clsval(v());else if(a=="--set-version")o.set_version=v();else if(a=="--set-packet-security-text"||a=="--set-text-classification")o.set_text=v();else if(a=="--set-packet-security-file")o.set_file=v();
else if(a=="--set-security-syntax"){auto x=v();if(x=="human-readable")o.syntax=-1;else if(x=="stanag4774"||x=="stanag-4774")o.syntax=0;else if(x=="ism.xml")o.syntax=1;else if(x=="us-human-readable")o.syntax=2;else if(x=="nation-human-readable")o.syntax=3;else {try{o.syntax=stoi(x);}catch(...){throw std::runtime_error("invalid value for --set-security-syntax: "+x);}}}
else if(a=="--no-time-sort")o.time_sort=false;else if(a=="--time-sort")o.time_sort=true;else if(a=="--snr-min")o.snrmin=stod(v());else if(a=="--snr-max")o.snrmax=stod(v());else if(a=="--rdot-min")o.rmin=stod(v());else if(a=="--rdot-max")o.rmax=stod(v());else if(a=="--point")o.point=ll(v());else if(a=="--radius-m")o.radius=stod(v());else if(a=="--upper-left")o.ul=ll(v());else if(a=="--lower-right")o.lr=ll(v());else if(a=="--start-time")o.start=iso(v());else if(a=="--end-time")o.end=iso(v());else if(a=="--no-empty-dwells")o.noempty=true;else if(a=="--packetization")o.packetization=v();
else if(a=="--packet-max-size"){auto x=stoull(v());if(x<53||x>0xffffffffULL)throw std::runtime_error("--packet-max-size must be between 53 and 4294967295");o.packet_max_size=(uint32_t)x;}else if(a=="--version"){std::cout<<"stanag4607-filter "<<VERSION<<"\n";exit(0);}else if(a=="--help"||a=="-h"){help();exit(0);}else if(!a.empty()&&a[0]=='-')throw std::runtime_error("unknown option: "+a+"; try --help");else o.inputs.push_back(a);}
if(o.inputs.empty())throw std::runtime_error("no input file specified; try --help");
if(!o.out.empty()&&!o.out_basename.empty())throw std::runtime_error("-o/--output and --out-basename are mutually exclusive");
if(o.out_basename.empty()&&o.inputs.size()!=1)throw std::runtime_error("multiple input files require --out-basename");
if(o.out.empty()&&o.out_basename.empty())throw std::runtime_error("output is required (-o/--output or --out-basename); try --help");
if(o.out_basename.empty())o.in=o.inputs.front();if(bool(o.point)!=bool(o.radius))throw std::runtime_error("--point and --radius-m must be used together");if(bool(o.ul)!=bool(o.lr))throw std::runtime_error("--upper-left and --lower-right must be used together");if(!o.set_file.empty()&&!o.set_text.empty())throw std::runtime_error("--set-packet-security-file is mutually exclusive with inline Packet Security text options");if(o.packetization!="streaming"&&o.packetization!="bundled")throw std::runtime_error("--packetization must be streaming or bundled");if(o.output_format!="stanag4607"&&o.output_format!="geojson")throw std::runtime_error("--output-format must be stanag4607 or geojson");if(!o.set_file.empty()){auto b=rf(o.set_file);if(b.empty())throw std::runtime_error("Packet Security file is empty: "+o.set_file);try{o.set_text=std::string(b.begin(),b.end());}catch(...){throw std::runtime_error("cannot read Packet Security file: "+o.set_file);}}return o;}

struct BundleState{bool active=false;PacketHeader h;std::vector<std::vector<uint8_t>> data;std::vector<uint8_t> pss;uint64_t input_packets=0;};
bool bundle_header_compatible(const PacketHeader&a,const PacketHeader&b){return
  a.version_id==b.version_id&&a.nationality==b.nationality&&
  a.security_classification_wire_value()==b.security_classification_wire_value()&&
  a.security_classification_system==b.security_classification_system&&a.security_code==b.security_code&&
  a.exercise_indicator_wire_value()==b.exercise_indicator_wire_value()&&a.platform_id==b.platform_id&&
  a.mission_id==b.mission_id&&a.job_id==b.job_id&&a.reference_year==b.reference_year&&
  a.reference_month==b.reference_month&&a.reference_day==b.reference_day;}
uint64_t bundle_size(const BundleState&b){uint64_t n=b.h.header_size+b.pss.size();for(const auto&x:b.data)n+=x.size();return n;}
void emit_bundle(BundleState&b,std::vector<uint8_t>&out,size_t&pout,uint64_t&bundled_inputs,uint64_t&bundled_outputs,uint64_t&largest){
  if(!b.active)return;uint64_t sz=bundle_size(b);if(sz>0xffffffffULL)throw std::runtime_error("bundled packet exceeds 32-bit packet-size field");
  add(out,encode_packet_header(b.h,(uint32_t)sz,b.h.version_id));for(const auto&x:b.data)add(out,x);if(!b.pss.empty())add(out,b.pss);
  ++pout;bundled_inputs+=b.input_packets;++bundled_outputs;largest=std::max(largest,sz);b=BundleState{};
}
bool transform_requested(const Opt&o){return !o.platform.empty()||o.mission||o.job||!o.set_platform.empty()||o.set_mission||o.set_job||!o.set_plan.empty()||!o.set_nat.empty()||o.set_cls||!o.set_version.empty()||!o.set_text.empty()||o.snrmin||o.snrmax||o.rmin||o.rmax||o.point||o.ul||o.start||o.end||o.noempty||o.packetization!="streaming"||o.output_format!="stanag4607";}
void apply_time_order(std::vector<Packet>&ps,PacketTimeOrderStats&st,bool enabled){
  st.packets=ps.size();if(!enabled){st.untimestamped_packets=ps.size();return;}
  auto order=chronological_packet_order(ps,&st);if(!st.changed)return;
  std::vector<Packet> sorted;sorted.reserve(ps.size());for(auto i:order)sorted.push_back(std::move(ps[i]));ps=std::move(sorted);
}
}
int run_one(Opt o){auto input_bytes=rf(o.in);auto ps=read_packets(input_bytes);
auto source_validation=validate_packets(ps);size_t source_validation_errors=0;
for(const auto& issue:source_validation)if(issue.severity=="error")++source_validation_errors;
if(!source_validation.empty()){
  std::cerr<<"validation: source issues="<<source_validation.size()<<" errors="<<source_validation_errors<<"\n";
  const size_t limit=20; for(size_t i=0;i<std::min(limit,source_validation.size());++i){const auto&x=source_validation[i];std::cerr<<x.severity<<": packet="<<x.packet_index; if(x.segment_index)std::cerr<<" segment="<<x.segment_index; if(!x.field_id.empty())std::cerr<<" field="<<x.field_id; std::cerr<<" code="<<x.code<<" message="<<x.message<<"\n";} if(source_validation.size()>limit)std::cerr<<"validation: "<<(source_validation.size()-limit)<<" additional issues suppressed\n";
}
PacketTimeOrderStats sort_stats;apply_time_order(ps,sort_stats,o.time_sort);
if(!transform_requested(o)&&!o.time_sort){
  std::cout<<"nothing to do\n";
  return 0;
}
if(!transform_requested(o)){
  std::ofstream output(o.out,std::ios::binary);if(!output)throw std::runtime_error("cannot open output file: "+o.out);size_t dwells=0,targets=0;
  for(const auto&p:ps){if(!p.raw.empty())output.write(reinterpret_cast<const char*>(p.raw.data()),static_cast<std::streamsize>(p.raw.size()));for(const auto&s:p.segments)if(s.header.segment_type_wire_value()==2){++dwells;try{targets+=decode_dwell_segment(s.payload,false,p.header.version_id,p.header.framing_family).target_reports.size();}catch(...){}}}
  if(!output)throw std::runtime_error("cannot write output file: "+o.out);
  std::cout<<"Input packets: "<<ps.size()<<"\nOutput packets: "<<ps.size()<<"\nInput dwells: "<<dwells<<"\nOutput dwells: "<<dwells<<"\nInput target reports: "<<targets<<"\nOutput target reports: "<<targets<<"\nDropped packets (range errors): 0\nSource validation issues: "<<source_validation.size()<<"\nSource validation errors: "<<source_validation_errors<<"\nTime sort: "<<(o.time_sort?"enabled":"disabled")<<"\nTimestamped packets: "<<sort_stats.timestamped_packets<<"\nUntimestamped packets: "<<sort_stats.untimestamped_packets<<"\nReordered packets: "<<sort_stats.reordered_packets<<"\n";
  return 0;
}
const auto dates=resolve_packet_reference_dates(ps);PacketTimestampDerivationStats timestamp_stats;std::vector<PacketTimestampProvenance> timestamp_provenance;
const auto derived_timestamps=derive_edition_b_packet_timestamps(ps,&timestamp_provenance,&timestamp_stats);bool upconverted_any=false;
std::vector<uint8_t>out;out.reserve(input_bytes.size());
size_t pin=ps.size(),pout=0,din=0,dout=0,tin=0,tout=0,dropped_range=0;BundleState bundle;uint64_t bundled_inputs=0,bundled_outputs=0,largest_bundled=0;
for(size_t pi=0;pi<ps.size();++pi){
  auto&p=ps[pi];
  if(!o.platform.empty()&&p.header.platform_id!=o.platform)continue;
  if(o.mission&&p.header.mission_id!=*o.mission)continue;
  if(o.job&&p.header.job_id!=*o.job)continue;
  const auto dout_before=dout, tout_before=tout;
  try{
    std::string tv=o.set_version.empty()?p.header.version_id:o.set_version;
    bool sb=p.header.framing_family=="edition-b",tb=!tv.empty()&&tv[0]=='5',up=!sb&&tb;
    if(sb&&!tb)throw std::runtime_error("Edition B down-conversion is not performed by this filter; use stanag4607-downconvert for conservative V40 conversion");
    PacketHeader h=p.header;
    if(!o.set_platform.empty())h.platform_id=o.set_platform;
    if(o.set_mission)h.mission_id=*o.set_mission;
    if(o.set_job)h.job_id=*o.set_job;
    if(!o.set_nat.empty())h.nationality=o.set_nat;
    if(o.set_cls)h.security_classification=cls(*o.set_cls);
    if(!o.set_text.empty())h.security_code|=packet_security_indicator_mask;
    if(up){
      if(!dates[pi])throw std::runtime_error("legacy->Edition B requires a known Mission reference date");
      upconverted_any=true;h.framing_family="edition-b";h.header_size=48;h.reference_year=dates[pi]->year;h.reference_month=dates[pi]->month;h.reference_day=dates[pi]->day;h.timestamp_ms=derived_timestamps[pi];
    }
    std::vector<std::vector<uint8_t>> ss;ss.reserve(p.segments.size()+1);std::vector<int> stypes;stypes.reserve(p.segments.size()+1);bool had=false,kept=false;
    for(auto&s:p.segments){
      int st=s.header.segment_type_wire_value(),mt=up?(st==10?7:st==12?8:st==13?9:st):st;
      if(st==2){
        had=true;auto d=decode_dwell_segment(s.payload,false,p.header.version_id,p.header.framing_family);din++;tin+=d.target_reports.size();
        if(o.start||o.end){if(!dates[pi]||!d.dwell_time_ms)continue;auto ts=days(dates[pi]->year,dates[pi]->month,dates[pi]->day)*86400000LL+*d.dwell_time_ms;if(o.start&&ts<*o.start)continue;if(o.end&&ts>*o.end)continue;}
        std::vector<TargetReport> rr;rr.reserve(d.target_reports.size());for(auto&t:d.target_reports)if(targ(t,d,o))rr.push_back(t);
        const auto kept_targets=rr.size();d.target_reports=std::move(rr);d.target_report_count=(uint16_t)kept_targets;d.raw.clear();if(o.noempty&&kept_targets==0)continue;
        auto b=encode_dwell_segment(d,tv,false);ss.push_back(segbytes(2,b));stypes.push_back(2);dout++;tout+=kept_targets;kept=true;
      }else if(st==1){
        // Mission Form-A fields are always serialized canonically, even when the
        // requested edition is unchanged.  This repairs legacy NUL-filled A fields.
        auto m=decode_mission_segment(s.payload,sb,false);if(!o.set_plan.empty())m.mission_plan=o.set_plan;m.raw.clear();auto b=encode_mission_segment(m,tb,false);ss.push_back(segbytes(1,b));stypes.push_back(1);
      }else if(st==5&&up){
        auto j=decode_job_definition_segment(s.payload,false,false);if(o.set_job)j.job_id=*o.set_job;ss.push_back(segbytes(5,jobB(j)));stypes.push_back(5);
      }else if(st==6){
        // Free Text fields F1/F2/F3 are Form A.  Always decode and re-encode so
        // legacy NUL padding/characters are canonicalized to BCS spaces.
        auto f=decode_free_text_segment(s.payload,false);f.raw.clear();ss.push_back(segbytes(6,encode_free_text_segment(f,false)));stypes.push_back(6);
      }else if(st==3&&up){
        throw std::runtime_error("legacy HRR type 3 up-conversion is not yet enabled; preserve/evaluate separately");
      }else if(st==5&&o.set_job){
        auto b=s.payload;if(b.size()>=4){b[0]=(*o.set_job>>24)&255;b[1]=(*o.set_job>>16)&255;b[2]=(*o.set_job>>8)&255;b[3]=*o.set_job&255;}ss.push_back(segbytes(mt,b));stypes.push_back(mt);
      }else {ss.push_back(segbytes(mt,s.payload));stypes.push_back(mt);}
    }
    if(had&&!kept&&(o.start||o.end||o.snrmin||o.snrmax||o.rmin||o.rmax||o.point||o.ul||o.noempty))continue;
    if(!o.set_text.empty()){
      if(!tb)throw std::runtime_error("Packet Security text requires Edition B output");
      int sy=o.syntax.value_or(-1);if(sy<0)sy=h.security_classification_system=="US"?2:3;
      std::vector<uint8_t>b{(uint8_t)sy};b.insert(b.end(),o.set_text.begin(),o.set_text.end());ss.push_back(segbytes(103,b));stypes.push_back(103);
    }
    uint64_t sz64=h.header_size;for(auto&x:ss)sz64+=x.size();
    if(sz64>0xffffffffULL)throw std::runtime_error("output packet exceeds 32-bit packet-size field");
    if(o.packetization=="bundled"){
      if(!tb)throw std::runtime_error("--packetization bundled currently requires Edition B output");
      std::vector<std::vector<uint8_t>> data;std::vector<uint8_t> pss;bool eligible=true;
      for(size_t si=0;si<ss.size();++si){if(stypes[si]==103){if(!pss.empty()&&pss!=ss[si])eligible=false;pss=ss[si];}else{if(stypes[si]!=2&&stypes[si]!=9)eligible=false;data.push_back(ss[si]);}}
      if(data.empty())eligible=false;
      uint64_t candidate_payload=h.header_size+pss.size();for(const auto&x:data)candidate_payload+=x.size();
      if(eligible&&candidate_payload>o.packet_max_size)throw std::runtime_error("single bundle-eligible packet exceeds --packet-max-size; segment splitting is not performed");
      if(!eligible){emit_bundle(bundle,out,pout,bundled_inputs,bundled_outputs,largest_bundled);add(out,encode_packet_header(h,(uint32_t)sz64,tv));for(auto&x:ss)add(out,x);pout++;}
      else{
        if(bundle.active&&(!bundle_header_compatible(bundle.h,h)||bundle.pss!=pss||bundle_size(bundle)+sz64-h.header_size-pss.size()>o.packet_max_size))emit_bundle(bundle,out,pout,bundled_inputs,bundled_outputs,largest_bundled);
        if(!bundle.active){bundle.active=true;bundle.h=h;bundle.h.version_id=tv;bundle.data.clear();bundle.pss=pss;bundle.input_packets=0;}
        for(auto&x:data)bundle.data.push_back(x);++bundle.input_packets;
        if(bundle_size(bundle)>=o.packet_max_size)emit_bundle(bundle,out,pout,bundled_inputs,bundled_outputs,largest_bundled);
      }
    }else{add(out,encode_packet_header(h,(uint32_t)sz64,tv));for(auto&x:ss)add(out,x);pout++;}
  }catch(const std::overflow_error&e){
    dout=dout_before;tout=tout_before;++dropped_range;
    std::cerr<<"warning: dropped packet index="<<pi<<" offset="<<p.offset<<" platform="<<p.header.platform_id<<" mission="<<p.header.mission_id<<" job="<<p.header.job_id<<" reason="<<e.what()<<"\n";
    continue;
  }catch(const std::out_of_range&e){
    dout=dout_before;tout=tout_before;++dropped_range;
    std::cerr<<"warning: dropped packet index="<<pi<<" offset="<<p.offset<<" platform="<<p.header.platform_id<<" mission="<<p.header.mission_id<<" job="<<p.header.job_id<<" reason="<<e.what()<<"\n";
    continue;
  }
}
if(o.packetization=="bundled")emit_bundle(bundle,out,pout,bundled_inputs,bundled_outputs,largest_bundled);
GeoJsonStats gst;if(o.output_format=="geojson"){auto json=filtered_geojson(read_packets(out),o.in,o.start,o.end,&gst);std::ofstream f(o.out,std::ios::binary);if(!f)throw std::runtime_error("cannot open output file: "+o.out);f<<json;}else wf(o.out,out);
std::cout<<"Input packets: "<<pin<<"\nOutput packets: "<<pout<<"\nInput dwells: "<<din<<"\nOutput dwells: "<<dout<<"\nInput target reports: "<<tin<<"\nOutput target reports: "<<tout<<"\nDropped packets (range errors): "<<dropped_range<<"\nSource validation issues: "<<source_validation.size()<<"\nSource validation errors: "<<source_validation_errors<<"\nTime sort: "<<(o.time_sort?"enabled":"disabled")<<"\nTimestamped packets: "<<sort_stats.timestamped_packets<<"\nUntimestamped packets: "<<sort_stats.untimestamped_packets<<"\nReordered packets: "<<sort_stats.reordered_packets<<"\n";
if(upconverted_any)std::cout<<"Edition B timestamp provenance: dwell="<<timestamp_stats.from_dwell<<" test-status="<<timestamp_stats.from_test_status<<" platform-location="<<timestamp_stats.from_platform_location<<" inherited-context="<<timestamp_stats.inherited_context<<" unresolved-default="<<timestamp_stats.unresolved_default<<" conflicts="<<timestamp_stats.conflicting_segment_times<<"\n";
if(o.output_format=="geojson")std::cout<<"GeoJSON jobs: "<<gst.jobs<<"\nGeoJSON NAV tracks: "<<gst.nav_tracks<<"\nGeoJSON NAV points: "<<gst.nav_points<<"\nGeoJSON Dwells: "<<gst.dwells<<"\nGeoJSON detections: "<<gst.detections<<"\nFeatures omitted (missing geometry): "<<gst.omitted_missing_geometry<<"\n";
if(o.packetization=="bundled")std::cout<<"Packetization: bundled\nPacket max size: "<<o.packet_max_size<<"\nBundle-eligible input packets: "<<bundled_inputs<<"\nBundled output packets: "<<bundled_outputs<<"\nLargest bundled packet: "<<largest_bundled<<"\n";return 0;}

bool has_wildcard(const std::string&s){return s.find_first_of("*?")!=std::string::npos;}
bool wildcard_match(const std::string&pat,const std::string&name){
  size_t p=0,n=0,star=std::string::npos,mark=0;
  while(n<name.size()){
    if(p<pat.size()&&(pat[p]=='?'||pat[p]==name[n])){++p;++n;continue;}
    if(p<pat.size()&&pat[p]=='*'){star=p++;mark=n;continue;}
    if(star!=std::string::npos){p=star+1;n=++mark;continue;}
    return false;
  }
  while(p<pat.size()&&pat[p]=='*')++p;
  return p==pat.size();
}
std::vector<std::string> expand_inputs(const std::vector<std::string>&args){
  std::vector<std::string> out;
  for(const auto&a:args){
    if(!has_wildcard(a)){out.push_back(a);continue;}
    std::filesystem::path p(a),dir=p.has_parent_path()?p.parent_path():std::filesystem::path(".");
    const auto pattern=p.filename().string();std::vector<std::string> matches;
    if(std::filesystem::exists(dir))for(const auto&e:std::filesystem::directory_iterator(dir))if(e.is_regular_file()&&wildcard_match(pattern,e.path().filename().string()))matches.push_back(e.path().string());
    std::sort(matches.begin(),matches.end());
    if(matches.empty())throw std::runtime_error("input wildcard matched no files: "+a);
    out.insert(out.end(),matches.begin(),matches.end());
  }
  return out;
}
int main(int ac,char**av){try{
  auto base=args(ac,av);
  if(base.out_basename.empty())return run_one(base);
  auto inputs=expand_inputs(base.inputs);int failures=0;
  for(const auto&in:inputs){
    Opt o=base;o.in=in;
    auto ip=std::filesystem::path(in);o.out=(ip.parent_path()/(base.out_basename+ip.filename().string())).string();
    if(std::filesystem::exists(o.out)){std::cerr<<"error: output already exists; not overwriting: "<<o.out<<"\n";++failures;continue;}
    std::cout<<"=== "<<o.in<<" -> "<<o.out<<" ===\n";
    try{run_one(o);}catch(const std::exception&e){std::cerr<<"error: "<<o.in<<": "<<e.what()<<"\n";++failures;}
  }
  if(failures){std::cerr<<"Batch completed with "<<failures<<" failure(s).\n";return 2;}
  std::cout<<"Batch completed: "<<inputs.size()<<" file(s) processed successfully.\n";return 0;
}catch(const std::exception&e){std::cerr<<"stanag4607-filter "<<VERSION<<"\nerror: "<<e.what()<<"\n";return 2;}}
