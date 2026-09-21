// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace stanag4607 { namespace {
constexpr std::array<std::uint8_t,8> sync{{'N','A','T','O','4','6','0','7'}};
std::uint32_t u32(std::span<const std::uint8_t>b){return (std::uint32_t(b[0])<<24)|(std::uint32_t(b[1])<<16)|(std::uint32_t(b[2])<<8)|std::uint32_t(b[3]);}
std::uint16_t u16(std::span<const std::uint8_t>b){return std::uint16_t((std::uint16_t(b[0])<<8)|std::uint16_t(b[1]));}
std::string text(std::span<const std::uint8_t>b,std::vector<DecodeIssue>*issues=nullptr,const char*field=""){
  std::string r; bool nul=false; for(auto x:b){ if(x==0){nul=true; r.push_back(' '); continue;} r.push_back(static_cast<char>(x)); }
  while(!r.empty()&&r.back()==' ')r.pop_back();
  if(nul&&issues)issues->push_back({"warning","ILLEGAL_BCS_NUL",std::string(field)+" contains NUL; expected space padding",0});
  return r;
}
SecurityClassificationValue classification(std::uint8_t v){if(v>=1&&v<=5)return static_cast<SecurityClassification>(v);return UnknownEnumValue{v};}
ExerciseIndicatorValue exercise(std::uint8_t v){if(v<=2||(v>=128&&v<=130))return static_cast<ExerciseIndicator>(v);return UnknownEnumValue{v};}
SegmentTypeValue decode_segment_type(std::uint8_t v){if((v>=1&&v<=13)||v==101||v==102||v==103)return static_cast<SegmentType>(v);return UnknownEnumValue{v};}
}

bool has_edition_b_sync(std::span<const std::uint8_t>b){return b.size()>=sync.size()&&std::equal(sync.begin(),sync.end(),b.begin());}

PacketHeader PacketHeader::decode(std::span<const std::uint8_t>b){
  const bool edb=has_edition_b_sync(b); const std::size_t required=edb?48:32;
  if(b.size()!=required)throw std::invalid_argument(edb?"Edition B packet header requires exactly 48 bytes":"packet header requires exactly 32 bytes");
  PacketHeader h; h.raw.assign(b.begin(),b.end()); h.header_size=required; h.framing_family="legacy";
  if(edb){
    h.version_id=text(b.subspan(8,2),&h.issues,"version_id"); h.framing_family=(!h.version_id.empty() && h.version_id[0]=='5')?"edition-b":"sync-unknown"; h.packet_size=u32(b.subspan(10,4)); if(h.packet_size<48)throw std::invalid_argument("packet size is smaller than Edition B header");
    h.nationality=text(b.subspan(14,2),&h.issues,"nationality"); h.security_classification=classification(b[16]); h.security_classification_system=text(b.subspan(17,2),&h.issues,"security_classification_system");
    h.security_code=u16(b.subspan(19,2)); h.exercise_indicator=exercise(b[21]); h.platform_id=text(b.subspan(22,10),&h.issues,"platform_id"); h.mission_id=u32(b.subspan(32,4)); h.job_id=u32(b.subspan(36,4));
    h.reference_year=u16(b.subspan(40,2)); h.reference_month=b[42]; h.reference_day=b[43]; h.timestamp_ms=u32(b.subspan(44,4));
  } else {
    h.version_id=text(b.subspan(0,2),&h.issues,"version_id"); h.packet_size=u32(b.subspan(2,4)); if(h.packet_size<32)throw std::invalid_argument("packet size is smaller than header");
    h.nationality=text(b.subspan(6,2),&h.issues,"nationality"); h.security_classification=classification(b[8]); h.security_classification_system=text(b.subspan(9,2),&h.issues,"security_classification_system");
    h.security_code=u16(b.subspan(11,2)); h.exercise_indicator=exercise(b[13]); h.platform_id=text(b.subspan(14,10),&h.issues,"platform_id"); h.mission_id=u32(b.subspan(24,4)); h.job_id=u32(b.subspan(28,4));
  }
  return h;
}
std::uint8_t PacketHeader::security_classification_wire_value()const{if(auto*p=std::get_if<SecurityClassification>(&security_classification))return static_cast<std::uint8_t>(*p);return std::get<UnknownEnumValue>(security_classification).value;}
std::uint8_t PacketHeader::exercise_indicator_wire_value()const{if(auto*p=std::get_if<ExerciseIndicator>(&exercise_indicator))return static_cast<std::uint8_t>(*p);return std::get<UnknownEnumValue>(exercise_indicator).value;}
SegmentHeader SegmentHeader::decode(std::span<const std::uint8_t>b){if(b.size()!=5)throw std::invalid_argument("segment header requires exactly 5 bytes");SegmentHeader h;h.raw.assign(b.begin(),b.end());h.segment_type=decode_segment_type(b[0]);h.segment_size=u32(b.subspan(1,4));if(h.segment_size<5)throw std::invalid_argument("segment size is smaller than header");return h;}
std::uint8_t SegmentHeader::segment_type_wire_value()const{if(auto*p=std::get_if<SegmentType>(&segment_type))return static_cast<std::uint8_t>(*p);return std::get<UnknownEnumValue>(segment_type).value;}

std::string segment_type_name(const std::string&v,std::uint8_t t,const std::string&f){
  const bool b=f=="edition-b"||(!v.empty()&&v[0]=='5');
  if(b){switch(t){case 1:return"MISSION";case 2:return"DWELL";case 3:return"HRR";case 4:return"MARITIME_MODE";case 5:return"JOB_DEFINITION";case 6:return"FREE_TEXT";case 7:return"TEST_AND_STATUS";case 8:return"PROCESSING_HISTORY";case 9:return"PLATFORM_LOCATION";case 101:return"JOB_REQUEST";case 102:return"JOB_ACKNOWLEDGE";case 103:return"PACKET_SECURITY";default:return std::to_string(t);}}
  switch(t){case 1:return"MISSION";case 2:return"DWELL";case 3:return"HRR";case 4:return"RANGE_DOPPLER";case 5:return"JOB_DEFINITION";case 6:return"FREE_TEXT";case 7:return"LOW_REFLECTIVITY_INDEX";case 8:return"GROUP";case 9:return"ATTACHED_TARGET";case 10:return"TEST_AND_STATUS";case 11:return"SYSTEM_SPECIFIC";case 12:return"PROCESSING_HISTORY";case 13:return"PLATFORM_LOCATION";case 101:return"JOB_REQUEST";case 102:return"JOB_ACKNOWLEDGE";default:return std::to_string(t);}
}

std::vector<Segment> walk_segments(std::span<const std::uint8_t>body,std::uint64_t packet_offset,std::size_t header_size){std::vector<Segment>out;std::size_t c=0;while(c<body.size()){auto rem=body.size()-c;if(rem<5)throw std::invalid_argument("trailing bytes cannot form segment header");auto h=SegmentHeader::decode(body.subspan(c,5));if(h.segment_size>rem)throw std::invalid_argument("segment crosses packet boundary");Segment s;s.header=h;s.offset=packet_offset+header_size+c;auto all=body.subspan(c,h.segment_size);s.raw.assign(all.begin(),all.end());s.payload.assign(all.begin()+5,all.end());out.push_back(std::move(s));c+=h.segment_size;}return out;}

std::vector<Packet> read_packets(std::span<const std::uint8_t>b){std::vector<Packet>out;std::size_t c=0;while(c<b.size()){auto rem=b.size()-c;std::size_t hs=has_edition_b_sync(b.subspan(c))?48:32;if(rem<hs)throw std::invalid_argument("truncated packet header");auto h=PacketHeader::decode(b.subspan(c,hs));if(h.packet_size>rem)throw std::invalid_argument("packet crosses input boundary");Packet p;p.header=h;p.offset=c;auto all=b.subspan(c,h.packet_size);p.raw.assign(all.begin(),all.end());p.segments=walk_segments(all.subspan(hs),c,hs);p.issues=h.issues;if(!p.issues.empty())p.decode_status="complete_with_issues";out.push_back(std::move(p));c+=h.packet_size;}return out;}
}
