// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/primitives.hpp"
#include <cassert>
#include <stdexcept>
#include <string>
#include <vector>
int main(){using namespace stanag4607;auto u=encode_uint(0x123456,3);assert(decode_uint(u)==0x123456);auto s=encode_int(-2,3);assert(decode_int(s)==-2);assert(encode_unsigned_binary_angle(90,16)==16384);assert(decode_signed_binary_angle(-32768,16)==-180);assert(decode_ascii(encode_ascii("US",4))=="US");
 auto bcs=encode_bcs_a(std::string("AB\0C",4),6); assert((bcs==std::vector<std::uint8_t>{'A','B',' ','C',' ',' '}));
 bool rejected=false;try{(void)encode_bcs_a(std::string("A\x1f",2));}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
}
