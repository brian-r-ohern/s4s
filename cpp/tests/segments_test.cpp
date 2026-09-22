// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/segments.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/primitives.hpp"
#include <cassert>
#include <cstdint>
#include <vector>
using namespace stanag4607;
static void add(std::vector<std::uint8_t>&o,const std::vector<std::uint8_t>&v){o.insert(o.end(),v.begin(),v.end());}
int main(){
 {auto p=std::vector<std::uint8_t>{3};std::string t="UNCLASSIFIED";p.insert(p.end(),t.begin(),t.end());auto x=decode_packet_security_segment(p);assert(x.syntax==3&&x.text==t);}
 {const std::uint32_t m=maritime_mode_mask::mm2_revisit_index|maritime_mode_mask::mm3_dwell_index|maritime_mode_mask::mm4_mti_report_index|maritime_mode_mask::mm5_dwell_time|maritime_mode_mask::mm12_crv_screening_enabled|maritime_mode_mask::mm21_extension_flag;std::vector<std::uint8_t>p;add(p,encode_uint(m,4));add(p,encode_uint(1,2));add(p,encode_uint(2,2));add(p,encode_uint(3,2));add(p,encode_uint(1234,4));add(p,encode_uint(1,1));add(p,encode_uint(0,1));auto x=decode_maritime_mode_segment(p);assert(x.revisit_index==1&&x.mti_report_index==3&&x.crv_screening_enabled.value());}
 {const std::uint64_t m=hrr_mask::h2_revisit_index|hrr_mask::h3_dwell_index|hrr_mask::h4_last_dwell_of_revisit|hrr_mask::h7_number_range_samples|hrr_mask::h8_number_doppler_samples|hrr_mask::h10_detection_threshold|hrr_mask::h11_range_resolution|hrr_mask::h12_range_bin_spacing|hrr_mask::h13_doppler_resolution|hrr_mask::h14_doppler_bin_spacing|hrr_mask::h16_compression_type|hrr_mask::h17_range_weighting_type|hrr_mask::h18_doppler_weighting_type|hrr_mask::h19_maximum_pixel_power|hrr_mask::h23_hrr_type|hrr_mask::h24_processing_mask|hrr_mask::h25_magnitude_bytes|hrr_mask::h26_phase_bytes;std::vector<std::uint8_t>p;add(p,encode_uint(m,5));add(p,encode_uint(1,2));add(p,encode_uint(2,2));add(p,encode_uint(1,1));add(p,encode_uint(0,2));add(p,encode_uint(1,2));add(p,encode_uint(0,1));add(p,encode_uint(128,2));add(p,encode_uint(128,2));add(p,encode_uint(0,4));add(p,encode_uint(0,4));add(p,encode_uint(0,1));add(p,encode_uint(0,1));add(p,encode_uint(0,1));add(p,encode_uint(0,2));add(p,encode_uint(1,1));add(p,encode_uint(0,1));add(p,encode_uint(1,1));add(p,encode_uint(0,1));auto x=decode_hrr_segment(p);assert(x.revisit_index==1&&x.number_range_samples==0&&x.magnitude_bytes==1);}
 return 0;
}
