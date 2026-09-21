// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/model.hpp"
#include "stanag4607/dwell.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>
int main(){
  std::array<std::uint8_t,48> h{}; const char* sync="NATO4607"; for(int i=0;i<8;++i)h[i]=sync[i]; h[8]='5';h[9]='1';h[13]=48;h[14]='U';h[15]='S';h[16]=5;h[17]='U';h[18]='S';h[21]=129;h[22]='T';h[23]='E';h[24]='S';h[25]='T';h[35]=1;h[39]=1;h[40]=0x07;h[41]=0xEA;h[42]=8;h[43]=17;h[46]=0x30;h[47]=0x39;
  auto ph=stanag4607::PacketHeader::decode(h);assert(ph.version_id=="51");assert(ph.header_size==48);assert(ph.framing_family=="edition-b");assert(ph.reference_year==2026);assert(ph.timestamp_ms==12345);
  assert(stanag4607::segment_type_name("51",4,"edition-b")=="MARITIME_MODE");assert(stanag4607::segment_type_name("51",103,"edition-b")=="PACKET_SECURITY");
}
