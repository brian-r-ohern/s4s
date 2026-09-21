// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
int main(){
  std::vector<std::uint8_t> body={1,0,0,0,9,'a','b','c','d',250,0,0,0,8,'x','y','z'};
  auto s=stanag4607::walk_segments(body,100);
  assert(s.size()==2); assert(s[0].header.segment_type_wire_value()==1);
  assert(s[0].header.segment_size==9); assert(s[0].offset==132); assert(s[0].raw.size()==9);
  assert(s[1].header.segment_type_wire_value()==250); assert(s[1].payload.size()==3);
  bool failed=false; try{stanag4607::walk_segments(std::vector<std::uint8_t>{1,0,0,0,10,'x'});}catch(...){failed=true;}
  assert(failed);
}
