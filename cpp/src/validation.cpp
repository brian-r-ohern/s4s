// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/validation.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/segments.hpp"
#include <sstream>

namespace stanag4607 {
namespace {
void add(std::vector<ValidationIssue>& out, std::string code, std::string id, std::string name,
         std::string msg, std::size_t pi, std::size_t si, std::uint64_t off,
         std::string severity="warning") {
  out.push_back({std::move(severity),std::move(code),std::move(id),std::move(name),std::move(msg),pi,si,off});
}
}

std::string exercise_indicator_name(std::uint8_t v) {
  switch(v) {
    case 0: return "Operation - Real";
    case 1: return "Operation - Simulated";
    case 2: return "Operation - Synthesized";
    case 128: return "Exercise - Real";
    case 129: return "Exercise - Simulated";
    case 130: return "Exercise - Synthesized";
    default: return "Unknown";
  }
}

std::vector<ValidationIssue> validate_packet(const Packet& p, std::size_t pi) {
  std::vector<ValidationIssue> out;
  const auto ex = p.header.exercise_indicator_wire_value();
  if (exercise_indicator_name(ex) == "Unknown") {
    add(out,"INVALID_MANDATORY_ENUM", p.header.framing_family=="edition-b"?"P8":"P7",
        "Exercise Indicator", "mandatory Exercise Indicator has unrecognized wire value="+std::to_string(ex),
        pi,0,p.offset);
  }
  if (p.header.version_id.empty())
    add(out,"MISSING_MANDATORY_FIELD","P1","Version ID","mandatory Version ID is blank",pi,0,p.offset);
  if (p.header.framing_family=="edition-b") {
    if (!p.header.reference_year) add(out,"MISSING_MANDATORY_FIELD","P12","Reference Year","mandatory Edition B reference year is unavailable",pi,0,p.offset);
    if (!p.header.reference_month) add(out,"MISSING_MANDATORY_FIELD","P13","Reference Month","mandatory Edition B reference month is unavailable",pi,0,p.offset);
    if (!p.header.reference_day) add(out,"MISSING_MANDATORY_FIELD","P14","Reference Day","mandatory Edition B reference day is unavailable",pi,0,p.offset);
    if (!p.header.timestamp_ms) add(out,"MISSING_MANDATORY_FIELD","P15","Timestamp","mandatory Edition B packet timestamp is unavailable",pi,0,p.offset);
  }

  for (std::size_t si=0; si<p.segments.size(); ++si) {
    const auto& s=p.segments[si];
    const auto type=s.header.segment_type_wire_value();
    const auto off=s.offset;
    try {
      if (type==2) {
        if (s.payload.size()<8) {
          add(out,"MISSING_MANDATORY_FIELD","D1","Existence Mask","Dwell Segment is too short to contain mandatory D1",pi,si+1,off,"error");
          continue;
        }
        std::uint64_t m=0; for(int i=0;i<8;++i)m=(m<<8)|s.payload[i];
        struct Req{dwell_mask::Mask field; const char* id; const char* name;};
        const Req common[]={{dwell_mask::d2_revisit_index,"D2","Revisit Index"},
                            {dwell_mask::d3_dwell_index,"D3","Dwell Index"},
                            {dwell_mask::d4_last_dwell_of_revisit,"D4","Last Dwell of Revisit"},
                            {dwell_mask::d5_target_report_count,"D5","Target Report Count"}};
        for (const auto& r:common) if(!dwell_mask::contains(m,r.field))
          add(out,"MISSING_MANDATORY_FIELD",r.id,r.name,std::string("mandatory Dwell field omitted by existence mask: ")+r.name,pi,si+1,off);
        if (p.header.framing_family!="edition-b" && !dwell_mask::contains(m,dwell_mask::d6_dwell_time))
          add(out,"MISSING_MANDATORY_FIELD","D6","Dwell Time","mandatory legacy Dwell Time omitted by existence mask",pi,si+1,off);
        (void)decode_dwell_segment(s.payload,true,p.header.version_id,p.header.framing_family);
      } else if (type==1) {
        (void)decode_mission_segment(s.payload,p.header.framing_family=="edition-b",true);
      } else if (type==5) {
        (void)decode_job_definition_segment(s.payload,p.header.framing_family=="edition-b",true);
      } else if ((p.header.framing_family=="edition-b" && type==7) || (p.header.framing_family!="edition-b" && type==10)) {
        (void)decode_test_status_segment(s.payload,p.header.framing_family=="edition-b",true);
      } else if ((p.header.framing_family=="edition-b" && type==8) || (p.header.framing_family!="edition-b" && type==12)) {
        (void)decode_processing_history_segment(s.payload,true);
      } else if ((p.header.framing_family=="edition-b" && type==9) || (p.header.framing_family!="edition-b" && type==13)) {
        (void)decode_platform_location_segment(s.payload,p.header.framing_family=="edition-b",true);
      } else if (type==101) {
        (void)decode_job_request_segment(s.payload,true);
      } else if (type==102) {
        (void)decode_job_acknowledge_segment(s.payload,true);
      } else if (p.header.framing_family=="edition-b" && type==103) {
        (void)decode_packet_security_segment(s.payload,true);
      }
    } catch (const std::exception& e) {
      add(out,"MALFORMED_MANDATORY_STRUCTURE","",segment_type_name(p.header.version_id,type,p.header.framing_family),e.what(),pi,si+1,off,"error");
    }
  }
  return out;
}

std::vector<ValidationIssue> validate_packets(const std::vector<Packet>& packets) {
  std::vector<ValidationIssue> out;
  for(std::size_t i=0;i<packets.size();++i) {
    auto v=validate_packet(packets[i],i+1);
    out.insert(out.end(),v.begin(),v.end());
  }
  return out;
}
}
