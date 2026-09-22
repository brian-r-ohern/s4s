// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/time_order.hpp"
#include "stanag4607/writer.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/segments.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
using namespace stanag4607;

static Segment seg(std::uint8_t type,std::vector<std::uint8_t> payload){Segment s;s.header.segment_type=static_cast<SegmentType>(type);s.header.segment_size=static_cast<std::uint32_t>(payload.size()+5);s.payload=std::move(payload);return s;}
static Packet base_legacy(){Packet p;p.header.version_id="30";p.header.framing_family="legacy";p.header.platform_id="PLAT";p.header.mission_id=7;p.header.job_id=9;return p;}
static Packet mission(std::string platform="PLAT",std::uint32_t mission_id=7,std::uint32_t job_id=9,unsigned day=2){auto p=base_legacy();p.header.platform_id=std::move(platform);p.header.mission_id=mission_id;p.header.job_id=job_id;MissionSegment m;m.mission_plan="M";m.flight_plan="F";m.platform_configuration="CFG";m.reference_year=2026;m.reference_month=9;m.reference_day=day;p.segments.push_back(seg(1,encode_mission_segment(m,false,false)));return p;}
static Packet dwell(std::uint32_t ms){auto p=base_legacy();DwellSegment d;d.existence_mask=dwell_mask::d6_dwell_time;d.dwell_time_ms=ms;p.segments.push_back(seg(2,encode_dwell_segment(d,"30",false)));return p;}
static Packet context_dwell(std::string platform,std::uint32_t mission_id,std::uint32_t job_id,std::uint32_t ms){auto p=dwell(ms);p.header.platform_id=std::move(platform);p.header.mission_id=mission_id;p.header.job_id=job_id;return p;}
static Packet edition_b_dwell(std::uint32_t header_ms,std::uint32_t dwell_ms){Packet p;p.header.version_id="50";p.header.framing_family="edition-b";p.header.platform_id="BPLAT";p.header.mission_id=8;p.header.job_id=4;p.header.reference_year=2026;p.header.reference_month=9;p.header.reference_day=2;p.header.timestamp_ms=header_ms;DwellSegment d;d.existence_mask=dwell_mask::d6_dwell_time;d.dwell_time_ms=dwell_ms;p.segments.push_back(seg(2,encode_dwell_segment(d,"50",false)));return p;}
static Packet untimed(){auto p=base_legacy();FreeTextSegment f;f.originator_id="A";f.recipient_id="B";f.text="note";p.segments.push_back(seg(6,encode_free_text_segment(f,false)));return p;}
int main(){
  {
    std::vector<Packet> p{mission(),dwell(3000),untimed(),dwell(1000)};PacketTimeOrderStats st;auto o=chronological_packet_order(p,&st);
    assert((o==std::vector<std::size_t>{0,3,2,1}));assert(st.timestamped_packets==2);assert(st.untimestamped_packets==2);assert(st.changed);
  }
  {
    std::vector<Packet> p{mission(),dwell(1000),untimed(),dwell(3000)};PacketTimeOrderStats st;auto o=chronological_packet_order(p,&st);
    assert((o==std::vector<std::size_t>{0,1,2,3}));assert(!st.changed);
  }
  {
    Packet a,b;for(auto*x:{&a,&b}){x->header.version_id="50";x->header.framing_family="edition-b";x->header.reference_year=2026;x->header.reference_month=9;x->header.reference_day=2;}a.header.timestamp_ms=2000;b.header.timestamp_ms=1000;
    auto o=chronological_packet_order(std::vector<Packet>{a,b});assert((o==std::vector<std::size_t>{1,0}));
  }
  {
    auto a=dwell(3000),b=dwell(1000);a.header.mission_id=99;b.header.mission_id=99;PacketTimeOrderStats st;auto o=chronological_packet_order(std::vector<Packet>{a,b},&st);assert((o==std::vector<std::size_t>{0,1}));assert(st.timestamped_packets==0);assert(!st.changed);
  }
  {
    // Mixed platforms must never exchange timed packet slots across contexts.
    std::vector<Packet> p{mission("A",1,10),context_dwell("A",1,10,3000),mission("B",2,20),context_dwell("B",2,20,1000),context_dwell("A",1,10,1000),context_dwell("B",2,20,3000)};
    auto o=chronological_packet_order(p);assert((o==std::vector<std::size_t>{0,4,2,3,1,5}));
  }
  {
    // Job ID is part of the context: earlier time in another job stays in its slot.
    std::vector<Packet> p{mission("A",1,10),context_dwell("A",1,10,3000),context_dwell("A",1,20,1000)};
    auto o=chronological_packet_order(p);assert((o==std::vector<std::size_t>{0,1,2}));
  }
  {
    // Edition B Dwell time, not Packet Header time, controls Dwell sequence.
    auto o=chronological_packet_order(std::vector<Packet>{edition_b_dwell(1000,3000),edition_b_dwell(2000,1000)});
    assert((o==std::vector<std::size_t>{1,0}));
  }
  {
    // Reuse of a legacy Platform/Mission key on a new Mission date is a new epoch.
    std::vector<Packet> p{mission("A",1,10,2),context_dwell("A",1,10,3000),mission("A",1,10,3),context_dwell("A",1,10,1000)};
    auto o=chronological_packet_order(p);assert((o==std::vector<std::size_t>{0,1,2,3}));
  }
  {
    // Edition-B up-conversion uses direct Dwell time and assigns adjacent
    // context packets the nearest time without crossing a Job boundary.
    auto other_job=untimed();other_job.header.job_id=77;
    std::vector<Packet> p{mission(),dwell(1000),untimed(),dwell(3000),other_job};
    PacketTimestampDerivationStats st;std::vector<PacketTimestampProvenance> provenance;
    const auto values=derive_edition_b_packet_timestamps(p,&provenance,&st);
    assert((values==std::vector<std::uint32_t>{1000,1000,1000,3000,0}));
    assert(provenance[0]==PacketTimestampProvenance::inherited_context);
    assert(provenance[1]==PacketTimestampProvenance::dwell);
    assert(provenance[2]==PacketTimestampProvenance::inherited_context);
    assert(provenance[4]==PacketTimestampProvenance::unresolved_default);
    assert(st.from_dwell==2);assert(st.inherited_context==2);assert(st.unresolved_default==1);
  }
}
