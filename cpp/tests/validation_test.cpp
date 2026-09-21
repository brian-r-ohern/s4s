// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/validation.hpp"
#include "stanag4607/model.hpp"
#include <cassert>
#include <vector>

int main(){
  using namespace stanag4607;
  Packet p;
  p.header.version_id="40";
  p.header.framing_family="legacy";
  p.header.header_size=32;
  p.header.exercise_indicator=ExerciseIndicator::OperationReal;
  Segment s;
  s.header.segment_type=SegmentType::Dwell;
  s.header.segment_size=13;
  s.offset=32;
  // D1 existence mask all zero: D2-D6 are omitted and should be diagnosed.
  s.payload.assign(8,0);
  p.segments.push_back(s);
  auto issues=validate_packet(p,1);
  bool d2=false,d3=false,d4=false,d5=false,d6=false;
  for(const auto& x:issues){
    d2|=x.field_id=="D2"; d3|=x.field_id=="D3"; d4|=x.field_id=="D4";
    d5|=x.field_id=="D5"; d6|=x.field_id=="D6";
  }
  assert(d2&&d3&&d4&&d5&&d6);
  assert(exercise_indicator_name(0)=="Operation - Real");
  assert(exercise_indicator_name(129)=="Exercise - Simulated");
  return 0;
}
