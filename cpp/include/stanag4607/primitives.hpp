// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>
namespace stanag4607 {
std::uint64_t decode_uint(std::span<const std::uint8_t> data);
std::int64_t decode_int(std::span<const std::uint8_t> data);
std::vector<std::uint8_t> encode_uint(std::uint64_t value, std::size_t width);
std::vector<std::uint8_t> encode_int(std::int64_t value, std::size_t width);
std::string decode_ascii(std::span<const std::uint8_t> data, bool strip=true);
std::vector<std::uint8_t> encode_ascii(const std::string& value,std::size_t width,std::uint8_t padding=' ');
// Canonical STANAG Form-A/BCS encoding: printable 0x20..0x7e only.
// Legacy NUL bytes are normalized to BCS space; other non-BCS bytes are rejected.
std::vector<std::uint8_t> encode_bcs_a(const std::string& value);
std::vector<std::uint8_t> encode_bcs_a(const std::string& value,std::size_t width);
bool get_bit(std::uint64_t mask,unsigned bit);
std::uint64_t set_bit(std::uint64_t mask,unsigned bit,bool present=true);
double decode_unsigned_binary_angle(std::uint64_t raw,unsigned bits);
std::uint64_t encode_unsigned_binary_angle(double degrees,unsigned bits);
double decode_signed_binary_angle(std::int64_t raw,unsigned bits);
std::int64_t encode_signed_binary_angle(double degrees,unsigned bits);
double decode_scaled_integer(std::int64_t raw,double scale);
std::int64_t encode_scaled_integer(double value,double scale);
}
