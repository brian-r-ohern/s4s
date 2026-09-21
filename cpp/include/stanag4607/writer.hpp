// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "stanag4607/model.hpp"
#include "stanag4607/dwell.hpp"
#include "stanag4607/segments.hpp"
#include <span>
#include <string>
#include <vector>
namespace stanag4607 {
std::vector<std::uint8_t> encode_packet_header(const PacketHeader&, std::uint32_t packet_size, const std::string& version_id="");
std::vector<std::uint8_t> encode_segment_header(std::uint8_t segment_type,std::uint32_t segment_size);
std::vector<std::uint8_t> encode_segment(const Segment&);
std::vector<std::uint8_t> encode_packet(const Packet&, const std::string& version_id="", bool preserve_raw=false);
std::vector<std::uint8_t> encode_packets(std::span<const Packet>, bool preserve_raw=false);
std::vector<std::uint8_t> encode_dwell_segment(const DwellSegment&, const std::string& version_id="41", bool preserve_raw=false);
std::vector<std::uint8_t> encode_mission_segment(const MissionSegment&, bool edition_b=false, bool preserve_raw=false);
std::vector<std::uint8_t> encode_free_text_segment(const FreeTextSegment&, bool preserve_raw=false);
}
