// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/segments.hpp"
#include "stanag4607/primitives.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
using namespace stanag4607;
static void add(std::vector<std::uint8_t>&o,const std::vector<std::uint8_t>&v){o.insert(o.end(),v.begin(),v.end());}
int main(){
 {auto p=std::vector<std::uint8_t>{3};std::string t="UNCLASSIFIED";p.insert(p.end(),t.begin(),t.end());auto x=decode_packet_security_segment(p);assert(x.syntax==3&&x.text==t);}
 {std::uint32_t m=0;for(unsigned b:{31U,30U,29U,28U,21U,12U})m|=1U<<b;std::vector<std::uint8_t>p;add(p,encode_uint(m,4));add(p,encode_uint(1,2));add(p,encode_uint(2,2));add(p,encode_uint(3,2));add(p,encode_uint(1234,4));add(p,encode_uint(1,1));add(p,encode_uint(0,1));auto x=decode_maritime_mode_segment(p);assert(x.revisit_index==1&&x.mti_report_index==3&&x.crv_screening_enabled.value());}
 {std::uint64_t m=0;for(unsigned b:{39U,38U,37U,34U,33U,31U,30U,29U,28U,27U,25U,24U,23U,22U,18U,17U,16U,15U})m|=std::uint64_t{1}<<b;std::vector<std::uint8_t>p;add(p,encode_uint(m,5));add(p,encode_uint(1,2));add(p,encode_uint(2,2));add(p,encode_uint(1,1));add(p,encode_uint(0,2));add(p,encode_uint(1,2));add(p,encode_uint(0,1));add(p,encode_uint(128,2));add(p,encode_uint(128,2));add(p,encode_uint(0,4));add(p,encode_uint(0,4));add(p,encode_uint(0,1));add(p,encode_uint(0,1));add(p,encode_uint(0,1));add(p,encode_uint(0,2));add(p,encode_uint(1,1));add(p,encode_uint(0,1));add(p,encode_uint(1,1));add(p,encode_uint(0,1));auto x=decode_hrr_segment(p);assert(x.revisit_index==1&&x.number_range_samples==0&&x.magnitude_bytes==1);}
 return 0;
}
