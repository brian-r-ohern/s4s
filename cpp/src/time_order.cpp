// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/time_order.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/segments.hpp"
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace stanag4607 { namespace {
struct Date {
  int y{}; unsigned m{}; unsigned d{};
  bool operator<(const Date& other) const { return std::tie(y,m,d)<std::tie(other.y,other.m,other.d); }
};
PacketReferenceDate public_date(const Date& d){return {d.y,d.m,d.d};}
std::int64_t days_from_civil(int y,unsigned m,unsigned d){y-=m<=2;const int e=(y>=0?y:y-399)/400;const unsigned yo=static_cast<unsigned>(y-e*400);const int mp=static_cast<int>(m)+(m>2?-3:9);const unsigned doy=static_cast<unsigned>((153*mp+2)/5)+d-1;const unsigned doe=yo*365+yo/4-yo/100+doy;return static_cast<std::int64_t>(e)*146097+static_cast<std::int64_t>(doe)-719468;}
using MissionContext=std::pair<std::string,std::uint32_t>;
struct SortContext {
  std::string framing,platform; std::uint32_t mission{},job{}; Date date;
  bool operator<(const SortContext& other) const {return std::tie(framing,platform,mission,job,date)<std::tie(other.framing,other.platform,other.mission,other.job,other.date);}
};

std::optional<Date> mission_date(const Packet& p){
  if(p.header.framing_family!="legacy")return {};
  for(const auto& s:p.segments){if(s.header.segment_type_wire_value()!=1)continue;try{const auto m=decode_mission_segment(s.payload,false,false);if(m.reference_year&&m.reference_month&&m.reference_day)return Date{static_cast<int>(*m.reference_year),*m.reference_month,*m.reference_day};}catch(...){}}
  return {};
}

// Resolve legacy dates in stream context. A repeated Platform/Mission identifier
// can begin a new dated epoch; a single global "last Mission wins" map is unsafe.
std::vector<std::optional<Date>> packet_dates(const std::vector<Packet>& packets){
  std::vector<std::optional<Date>> out(packets.size());std::map<MissionContext,std::set<Date>> known;
  for(const auto& p:packets)if(const auto d=mission_date(p))known[{p.header.platform_id,p.header.mission_id}].insert(*d);
  std::map<MissionContext,Date> active;
  for(std::size_t i=0;i<packets.size();++i){const auto& p=packets[i];if(p.header.framing_family=="edition-b"){if(p.header.reference_year&&p.header.reference_month&&p.header.reference_day)out[i]=Date{*p.header.reference_year,*p.header.reference_month,*p.header.reference_day};continue;}const MissionContext key{p.header.platform_id,p.header.mission_id};if(const auto d=mission_date(p)){active[key]=*d;out[i]=*d;continue;}const auto it=active.find(key);if(it!=active.end())out[i]=it->second;}
  for(std::size_t i=0;i<packets.size();++i){if(out[i]||packets[i].header.framing_family!="legacy")continue;const MissionContext key{packets[i].header.platform_id,packets[i].header.mission_id};const auto it=known.find(key);if(it!=known.end()&&it->second.size()==1)out[i]=*it->second.begin();}
  return out;
}

struct SegmentTime { std::optional<std::uint32_t> value; PacketTimestampProvenance source{PacketTimestampProvenance::unresolved_default}; bool conflict{}; };
SegmentTime segment_time_of_day_detail(const Packet& p){
  SegmentTime result;auto keep=[&](std::optional<std::uint32_t> value,PacketTimestampProvenance source){if(!value)return;if(result.value&&*result.value!=*value)result.conflict=true;if(!result.value||*value<*result.value){result.value=*value;result.source=source;}};
  for(const auto& s:p.segments){try{switch(s.header.segment_type_wire_value()){
    case 2:keep(decode_dwell_segment(s.payload,false,p.header.version_id,p.header.framing_family).dwell_time_ms,PacketTimestampProvenance::dwell);break;
    case 7:if(p.header.framing_family=="edition-b")keep(decode_test_status_segment(s.payload,true,false).dwell_time_ms,PacketTimestampProvenance::test_status);break;
    case 9:if(p.header.framing_family=="edition-b")keep(decode_platform_location_segment(s.payload,true,false).location_time_ms,PacketTimestampProvenance::platform_location);break;
    case 10:if(p.header.framing_family=="legacy")keep(decode_test_status_segment(s.payload,false,false).dwell_time_ms,PacketTimestampProvenance::test_status);break;
    case 13:if(p.header.framing_family=="legacy")keep(decode_platform_location_segment(s.payload,false,false).location_time_ms,PacketTimestampProvenance::platform_location);break;
    default:break;
  }}catch(...){}}
  return result;
}
std::optional<std::uint32_t> segment_time_of_day(const Packet& p){return segment_time_of_day_detail(p).value;}

std::optional<std::int64_t> absolute_packet_time(const Packet& p,const std::optional<Date>& date){
  if(!date)return {};auto tod=segment_time_of_day(p);if(!tod&&p.header.framing_family=="edition-b")tod=p.header.timestamp_ms;if(!tod)return {};return days_from_civil(date->y,date->m,date->d)*86400000LL+*tod;
}
struct TimedPacket{std::int64_t time{};std::size_t index{};};
}

std::vector<std::optional<PacketReferenceDate>> resolve_packet_reference_dates(const std::vector<Packet>& packets){
  const auto internal=packet_dates(packets);std::vector<std::optional<PacketReferenceDate>> out;out.reserve(internal.size());
  for(const auto& value:internal)out.push_back(value?std::optional<PacketReferenceDate>{public_date(*value)}:std::nullopt);
  return out;
}

std::string packet_timestamp_provenance_name(PacketTimestampProvenance value){
  switch(value){case PacketTimestampProvenance::explicit_header:return "explicit-header";case PacketTimestampProvenance::dwell:return "dwell";case PacketTimestampProvenance::test_status:return "test-status";case PacketTimestampProvenance::platform_location:return "platform-location";case PacketTimestampProvenance::maritime_mode:return "maritime-mode";case PacketTimestampProvenance::inherited_context:return "inherited-context";case PacketTimestampProvenance::unresolved_default:return "unresolved-default";}return "unresolved-default";
}

std::vector<std::uint32_t> derive_edition_b_packet_timestamps(const std::vector<Packet>& packets,std::vector<PacketTimestampProvenance>* provenance,PacketTimestampDerivationStats* stats){
  PacketTimestampDerivationStats local;local.packets=packets.size();const auto dates=packet_dates(packets);
  std::vector<std::uint32_t> values(packets.size());std::vector<PacketTimestampProvenance> sources(packets.size(),PacketTimestampProvenance::unresolved_default);std::map<SortContext,std::vector<TimedPacket>> anchors;
  for(std::size_t i=0;i<packets.size();++i){const auto& p=packets[i];if(p.header.framing_family=="edition-b"&&p.header.timestamp_ms){values[i]=*p.header.timestamp_ms;sources[i]=PacketTimestampProvenance::explicit_header;++local.explicit_headers;continue;}const auto direct=segment_time_of_day_detail(p);if(direct.conflict)++local.conflicting_segment_times;if(!direct.value||!dates[i])continue;values[i]=*direct.value;sources[i]=direct.source;switch(direct.source){case PacketTimestampProvenance::dwell:++local.from_dwell;break;case PacketTimestampProvenance::test_status:++local.from_test_status;break;case PacketTimestampProvenance::platform_location:++local.from_platform_location;break;case PacketTimestampProvenance::maritime_mode:++local.from_maritime_mode;break;default:break;}anchors[{p.header.framing_family,p.header.platform_id,p.header.mission_id,p.header.job_id,*dates[i]}].push_back({*direct.value,i});}
  for(std::size_t i=0;i<packets.size();++i){if(sources[i]!=PacketTimestampProvenance::unresolved_default)continue;const auto& p=packets[i];if(p.header.framing_family!="legacy"||!dates[i]){++local.unresolved_default;continue;}const SortContext key{p.header.framing_family,p.header.platform_id,p.header.mission_id,p.header.job_id,*dates[i]};const auto found=anchors.find(key);if(found==anchors.end()||found->second.empty()){++local.unresolved_default;continue;}const auto& candidates=found->second;const auto nearest=std::min_element(candidates.begin(),candidates.end(),[&](const TimedPacket&a,const TimedPacket&b){const auto da=a.index>i?a.index-i:i-a.index;const auto db=b.index>i?b.index-i:i-b.index;return da==db?a.index<b.index:da<db;});values[i]=static_cast<std::uint32_t>(nearest->time);sources[i]=PacketTimestampProvenance::inherited_context;++local.inherited_context;}
  if(provenance)*provenance=sources;if(stats)*stats=local;return values;
}

std::vector<std::size_t> chronological_packet_order(const std::vector<Packet>& packets,PacketTimeOrderStats* stats){
  PacketTimeOrderStats local;local.packets=packets.size();std::vector<std::size_t> order(packets.size());for(std::size_t i=0;i<packets.size();++i)order[i]=i;const auto dates=packet_dates(packets);std::map<SortContext,std::vector<TimedPacket>> timed_by_context;
  for(std::size_t i=0;i<packets.size();++i){const auto t=absolute_packet_time(packets[i],dates[i]);if(!t){++local.untimestamped_packets;continue;}++local.timestamped_packets;const auto& p=packets[i];timed_by_context[{p.header.framing_family,p.header.platform_id,p.header.mission_id,p.header.job_id,*dates[i]}].push_back({*t,i});}
  // Exchange packets only among slots belonging to the same resolved context.
  // Mission/Job metadata stays aligned and one platform's data cannot enter
  // another platform's contextual sequence.
  for(auto& entry:timed_by_context){auto& timed=entry.second;std::vector<std::size_t> slots;slots.reserve(timed.size());for(const auto& x:timed)slots.push_back(x.index);std::stable_sort(timed.begin(),timed.end(),[](const TimedPacket&a,const TimedPacket&b){return a.time<b.time;});for(std::size_t i=0;i<slots.size();++i)order[slots[i]]=timed[i].index;}
  for(std::size_t pos=0;pos<order.size();++pos)if(order[pos]!=pos)++local.reordered_packets;local.changed=local.reordered_packets!=0;if(stats)*stats=local;return order;
}
}
