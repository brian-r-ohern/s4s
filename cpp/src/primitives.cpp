// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/primitives.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace stanag4607 {
namespace {

constexpr std::size_t bits_per_octet =
    std::numeric_limits<std::uint8_t>::digits;
constexpr std::size_t maximum_integer_octets =
    sizeof(std::uint64_t);
constexpr std::size_t maximum_integer_bits =
    std::numeric_limits<std::uint64_t>::digits;

void check_width(std::size_t width) {
  if (width == 0 || width > maximum_integer_octets) {
    throw std::invalid_argument("width must be 1..8");
  }
}

}  // namespace

std::uint64_t decode_uint(std::span<const std::uint8_t> data) {
  check_width(data.size());
  std::uint64_t value = 0;
  for (auto byte : data) {
    value = (value << bits_per_octet) | byte;
  }
  return value;
}

std::int64_t decode_int(std::span<const std::uint8_t> data) {
  check_width(data.size());
  auto value = decode_uint(data);
  const auto bits = data.size() * bits_per_octet;
  if (bits < maximum_integer_bits &&
      (value & (std::uint64_t{1} << (bits - 1))) != 0U) {
    value |= (~std::uint64_t{0}) << bits;
  }
  return static_cast<std::int64_t>(value);
}

std::vector<std::uint8_t> encode_uint(std::uint64_t value,
                                      std::size_t width) {
  check_width(width);
  if (width < maximum_integer_octets &&
      value >=
          (std::uint64_t{1} << (width * bits_per_octet))) {
    throw std::overflow_error("unsigned value out of range");
  }

  std::vector<std::uint8_t> output(width);
  for (std::size_t index = 0; index < width; ++index) {
    output[width - 1 - index] =
        static_cast<std::uint8_t>(value >> (bits_per_octet * index));
  }
  return output;
}

std::vector<std::uint8_t> encode_int(std::int64_t value, std::size_t width) {
  check_width(width);
  if (width < maximum_integer_octets) {
    const auto bits = width * bits_per_octet;
    const auto minimum = -(std::int64_t{1} << (bits - 1));
    const auto maximum = (std::int64_t{1} << (bits - 1)) - 1;
    if (value < minimum || value > maximum) {
      throw std::overflow_error("signed value out of range");
    }
  }

  std::vector<std::uint8_t> output(width);
  const auto unsigned_value = static_cast<std::uint64_t>(value);
  for (std::size_t index = 0; index < width; ++index) {
    output[width - 1 - index] =
        static_cast<std::uint8_t>(
            unsigned_value >> (bits_per_octet * index));
  }
  return output;
}

std::string decode_ascii(std::span<const std::uint8_t> data, bool strip) {
  std::string result;
  for (auto byte : data) {
    if (byte > 0x7f) {
      throw std::invalid_argument("invalid ASCII");
    }
    result.push_back(static_cast<char>(byte));
  }

  if (strip) {
    while (!result.empty() && (result.back() == ' ' || result.back() == '\0')) {
      result.pop_back();
    }
  }
  return result;
}

std::vector<std::uint8_t> encode_ascii(const std::string& value, std::size_t width,
                                       std::uint8_t padding) {
  if (value.size() > width) {
    throw std::overflow_error("ASCII value too long");
  }
  for (unsigned char character : value) {
    if (character > 0x7f) {
      throw std::invalid_argument("invalid ASCII");
    }
  }

  std::vector<std::uint8_t> output(value.begin(), value.end());
  output.resize(width, padding);
  return output;
}

std::vector<std::uint8_t> encode_bcs_a(const std::string& value) {
  std::vector<std::uint8_t> output;
  output.reserve(value.size());
  for (unsigned char character : value) {
    if (character == 0) {
      output.push_back(0x20);
    } else if (character < 0x20 || character > 0x7e) {
      throw std::invalid_argument("invalid Form-A/BCS character");
    } else {
      output.push_back(character);
    }
  }
  return output;
}

std::vector<std::uint8_t> encode_bcs_a(const std::string& value, std::size_t width) {
  if (value.size() > width) {
    throw std::overflow_error("Form-A/BCS value too long");
  }
  auto output = encode_bcs_a(value);
  output.resize(width, 0x20);
  return output;
}

bool get_bit(std::uint64_t mask, unsigned bit) {
  if (bit >= maximum_integer_bits) {
    throw std::out_of_range("bit");
  }
  return (mask & (std::uint64_t{1} << bit)) != 0;
}

std::uint64_t set_bit(std::uint64_t mask, unsigned bit, bool present) {
  if (bit >= maximum_integer_bits) {
    throw std::out_of_range("bit");
  }
  const auto flag = std::uint64_t{1} << bit;
  return present ? mask | flag : mask & ~flag;
}

double decode_unsigned_binary_angle(std::uint64_t raw, unsigned bits) {
  if (bits == 0 || bits > 63) {
    throw std::invalid_argument("bits");
  }
  const auto scale = std::uint64_t{1} << bits;
  if (raw >= scale) {
    throw std::out_of_range("raw");
  }
  return static_cast<double>(raw) * 360.0 / static_cast<double>(scale);
}

std::uint64_t encode_unsigned_binary_angle(double degrees, unsigned bits) {
  if (bits == 0 || bits > 63 || !(degrees >= 0 && degrees < 360)) {
    throw std::out_of_range("angle");
  }
  const auto scale = std::uint64_t{1} << bits;
  return static_cast<std::uint64_t>(
             std::llround(degrees * static_cast<double>(scale) / 360.0)) %
         scale;
}

double decode_signed_binary_angle(std::int64_t raw, unsigned bits) {
  if (bits < 2 || bits > 63) {
    throw std::invalid_argument("bits");
  }
  const auto scale = std::int64_t{1} << (bits - 1);
  if (raw < -scale || raw > scale - 1) {
    throw std::out_of_range("raw");
  }
  return static_cast<double>(raw) * 180.0 / static_cast<double>(scale);
}

std::int64_t encode_signed_binary_angle(double degrees, unsigned bits) {
  if (bits < 2 || bits > 63 || !(degrees >= -180 && degrees < 180)) {
    throw std::out_of_range("angle");
  }
  const auto scale = std::int64_t{1} << (bits - 1);
  return std::clamp<std::int64_t>(
      static_cast<std::int64_t>(
          std::llround(degrees * static_cast<double>(scale) / 180.0)),
      -scale, scale - 1);
}

double decode_scaled_integer(std::int64_t raw, double scale) {
  return static_cast<double>(raw) * scale;
}

std::int64_t encode_scaled_integer(double value, double scale) {
  if (scale == 0) {
    throw std::invalid_argument("scale");
  }
  return static_cast<std::int64_t>(std::llround(value / scale));
}

}  // namespace stanag4607
