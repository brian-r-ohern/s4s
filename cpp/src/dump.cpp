// SPDX-License-Identifier: Apache-2.0
#include "stanag4607/dwell.hpp"
#include "stanag4607/existence_masks.hpp"
#include "stanag4607/model.hpp"
#include "stanag4607/segments.hpp"
#include "stanag4607/validation.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {
std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const unsigned char ch : value) {
    switch (ch) {
    case '"': out << "\\\""; break;
    case '\\': out << "\\\\"; break;
    case '\b': out << "\\b"; break;
    case '\f': out << "\\f"; break;
    case '\n': out << "\\n"; break;
    case '\r': out << "\\r"; break;
    case '\t': out << "\\t"; break;
    default:
      if (ch < 0x20) {
        out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
            << static_cast<int>(ch) << std::dec;
      } else {
        out << ch;
      }
    }
  }
  return out.str();
}

std::string segment_name(const std::string& version, std::uint8_t type, const std::string& framing) {
  return stanag4607::segment_type_name(version, type, framing);
}

template <typename T>
void optional_json(std::ostream& out, const std::optional<T>& value) {
  if (!value) { out << "null"; return; }
  if constexpr (std::is_same_v<T, bool>) out << (*value ? "true" : "false");
  else if constexpr (std::is_integral_v<T>) out << +(*value);
  else out << std::setprecision(17) << *value;
}

#define FIELD(name) out << "\"" #name "\":"; optional_json(out, value.name)
#define NEXT_FIELD(name) out << ",\"" #name "\":"; optional_json(out, value.name)

void target_json(std::ostream& out, const stanag4607::TargetReport& value) {
  out << '{';
  FIELD(mti_report_index); NEXT_FIELD(latitude_deg); NEXT_FIELD(longitude_deg);
  NEXT_FIELD(delta_latitude); NEXT_FIELD(delta_longitude); NEXT_FIELD(geodetic_height_m);
  NEXT_FIELD(line_of_sight_velocity_mps); NEXT_FIELD(wrap_velocity_mps); NEXT_FIELD(snr_db);
  NEXT_FIELD(classification); NEXT_FIELD(classification_probability_pct);
  NEXT_FIELD(slant_range_uncertainty_m); NEXT_FIELD(cross_range_uncertainty_m);
  NEXT_FIELD(height_uncertainty_m); NEXT_FIELD(radial_velocity_uncertainty_mps);
  NEXT_FIELD(truth_tag_application); NEXT_FIELD(truth_tag_entity);
  NEXT_FIELD(radar_cross_section_dbsm);
  out << '}';
}

void dwell_json(std::ostream& out, const stanag4607::DwellSegment& value) {
  out << "{\"existence_mask\":" << value.existence_mask;
  NEXT_FIELD(revisit_index); NEXT_FIELD(dwell_index); NEXT_FIELD(last_dwell_of_revisit);
  NEXT_FIELD(target_report_count); NEXT_FIELD(dwell_time_ms); NEXT_FIELD(sensor_latitude_deg);
  NEXT_FIELD(sensor_longitude_deg); NEXT_FIELD(sensor_altitude_m); NEXT_FIELD(latitude_scale_deg);
  NEXT_FIELD(longitude_scale_deg); NEXT_FIELD(sensor_position_uncertainty_along_track_m);
  NEXT_FIELD(sensor_position_uncertainty_cross_track_m); NEXT_FIELD(sensor_position_uncertainty_altitude_m);
  NEXT_FIELD(sensor_track_deg); NEXT_FIELD(sensor_speed_mps); NEXT_FIELD(sensor_vertical_velocity_mps);
  NEXT_FIELD(sensor_track_uncertainty_deg); NEXT_FIELD(sensor_speed_uncertainty_mps);
  NEXT_FIELD(sensor_vertical_velocity_uncertainty_mps); NEXT_FIELD(platform_heading_deg);
  NEXT_FIELD(platform_pitch_deg); NEXT_FIELD(platform_roll_deg); NEXT_FIELD(dwell_area_center_latitude_deg);
  NEXT_FIELD(dwell_area_center_longitude_deg); NEXT_FIELD(dwell_area_range_half_extent_km);
  NEXT_FIELD(dwell_area_angle_half_extent_deg); NEXT_FIELD(sensor_orientation_heading_deg);
  NEXT_FIELD(sensor_orientation_pitch_deg); NEXT_FIELD(sensor_orientation_roll_deg);
  NEXT_FIELD(minimum_detectable_velocity_mps);
  out << ",\"target_reports\":[";
  for (std::size_t i = 0; i < value.target_reports.size(); ++i) {
    if (i) out << ',';
    target_json(out, value.target_reports[i]);
  }
  out << "]}";
}
#undef FIELD
#undef NEXT_FIELD

std::vector<std::uint8_t> read_file(const std::string& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) throw std::runtime_error("cannot open input file: " + path);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

constexpr const char* TOOLKIT_VERSION = "1.0.1";

bool supports_dwell_semantics(const std::string& version_id, const std::string& framing_family) {
  if (framing_family == "edition-b") return version_id.size() == 2 && version_id[0] == '5';
  return framing_family == "legacy" && version_id.size() == 2 &&
         version_id[0] >= '1' && version_id[0] <= '4' &&
         version_id[1] >= '0' && version_id[1] <= '9';
}


struct CivilDate { int year{}; unsigned month{}; unsigned day{}; };

std::int64_t days_from_civil(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const int mp = static_cast<int>(month) + (month > 2 ? -3 : 9);
  const unsigned doy = static_cast<unsigned>((153 * mp + 2) / 5) + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<std::int64_t>(era) * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

CivilDate civil_from_days(std::int64_t z) {
  z += 719468;
  const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int year = static_cast<int>(yoe) + static_cast<int>(era) * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned day = doy - (153 * mp + 2) / 5 + 1;
  const unsigned month = static_cast<unsigned>(static_cast<int>(mp) + (mp < 10 ? 3 : -9));
  year += month <= 2;
  return {year, month, day};
}

std::optional<CivilDate> legacy_mission_date(const std::vector<std::uint8_t>& payload) {
  if (payload.size() < 39) return std::nullopt;
  const auto year = static_cast<int>((static_cast<unsigned>(payload[35]) << 8U) | payload[36]);
  const auto month = static_cast<unsigned>(payload[37]);
  const auto day = static_cast<unsigned>(payload[38]);
  if (year < 1900 || month < 1 || month > 12 || day < 1 || day > 31) return std::nullopt;
  return CivilDate{year, month, day};
}

std::string format_timestamp(std::int64_t epoch_ms) {
  constexpr std::int64_t day_ms = 86400000;
  std::int64_t days = epoch_ms / day_ms;
  std::int64_t rem = epoch_ms % day_ms;
  if (rem < 0) { rem += day_ms; --days; }
  const auto date = civil_from_days(days);
  const int hour = static_cast<int>(rem / 3600000);
  const int minute = static_cast<int>((rem % 3600000) / 60000);
  std::ostringstream out;
  out << std::setfill('0') << std::setw(2) << date.month << '/' << std::setw(2) << date.day << '/'
      << std::setw(4) << date.year << ' ' << std::setw(2) << hour << ':' << std::setw(2) << minute << 'Z';
  return out.str();
}

std::string csv_escape(const std::string& value) {
  if (value.find_first_of(",\"\r\n") == std::string::npos) return value;
  std::string out = "\"";
  for (char ch : value) { if (ch == '\"') out += "\"\""; else out += ch; }
  out += '\"';
  return out;
}

struct SummaryStats {
  std::optional<std::int64_t> start_ms, end_ms;
  std::optional<double> min_lat, max_lat, min_lon, max_lon;
  std::optional<double> min_snr, max_snr, min_rdot, max_rdot, min_xrng, max_xrng;
  double sum_snr{}, sum_rdot{};
  std::size_t n_snr{}, n_rdot{};
  std::map<int, std::size_t> segment_types;
};

void update_minmax(std::optional<double>& minimum, std::optional<double>& maximum, double value) {
  if (!minimum || value < *minimum) minimum = value;
  if (!maximum || value > *maximum) maximum = value;
}

void print_csv_summary(const std::string& path, const std::vector<stanag4607::Packet>& packets, bool include_header = true) {
  SummaryStats stats;
  std::map<std::pair<std::string,std::uint32_t>, CivilDate> mission_dates;
  std::size_t dwell_count = 0;
  std::size_t target_count = 0;
  for (const auto& packet : packets) {
    const auto mission_key = std::make_pair(packet.header.platform_id, packet.header.mission_id);
    std::optional<CivilDate> packet_date;
    if (packet.header.reference_year && packet.header.reference_month && packet.header.reference_day) {
      packet_date = CivilDate{static_cast<int>(*packet.header.reference_year), *packet.header.reference_month, *packet.header.reference_day};
    }
    for (const auto& segment : packet.segments) {
      const int type = segment.header.segment_type_wire_value();
      ++stats.segment_types[type];
      if (type == 1 && packet.header.framing_family == "legacy") {
        if (const auto date = legacy_mission_date(segment.payload)) { mission_dates[mission_key] = *date; packet_date = *date; }
      }
      if (type != 2 || !supports_dwell_semantics(packet.header.version_id, packet.header.framing_family)) continue;
      const auto dwell = stanag4607::decode_dwell_segment(segment.payload, true, packet.header.version_id, packet.header.framing_family);
      ++dwell_count;
      target_count += dwell.target_reports.size();
      auto date = packet_date;
      if (!date) { const auto it = mission_dates.find(mission_key); if (it != mission_dates.end()) date = it->second; }
      const auto time_ms = dwell.dwell_time_ms ? dwell.dwell_time_ms : packet.header.timestamp_ms;
      if (date && time_ms) {
        const auto stamp = days_from_civil(date->year, date->month, date->day) * 86400000LL + static_cast<std::int64_t>(*time_ms);
        if (!stats.start_ms || stamp < *stats.start_ms) stats.start_ms = stamp;
        if (!stats.end_ms || stamp > *stats.end_ms) stats.end_ms = stamp;
      }
      for (const auto& target : dwell.target_reports) {
        if (target.latitude_deg) update_minmax(stats.min_lat, stats.max_lat, *target.latitude_deg);
        if (target.longitude_deg) { const double lon = *target.longitude_deg >= 180.0 ? *target.longitude_deg - 360.0 : *target.longitude_deg; update_minmax(stats.min_lon, stats.max_lon, lon); }
        if (target.snr_db) { update_minmax(stats.min_snr, stats.max_snr, *target.snr_db); stats.sum_snr += *target.snr_db; ++stats.n_snr; }
        if (target.line_of_sight_velocity_mps) { update_minmax(stats.min_rdot, stats.max_rdot, *target.line_of_sight_velocity_mps); stats.sum_rdot += *target.line_of_sight_velocity_mps; ++stats.n_rdot; }
        // Preserve compatibility with the established .info summary convention.
        if (target.cross_range_uncertainty_m) update_minmax(stats.min_xrng, stats.max_xrng, *target.cross_range_uncertainty_m / 10.0);
      }
    }
  }
  const std::array<const char*,19> headers = {"filename","start-time","end-time","length-hours","min-lat","max-lat","min-lon","max-lon","total-dwells","total-gmti","minSnr","maxSnr","avgSnr","minRdot","maxRdot","avgRdot","minXrngErr","maxXrngErr","packetCount"};
  if (include_header) {
    for (std::size_t i=0;i<headers.size();++i) { if (i) std::cout << ','; std::cout << headers[i]; }
    for (std::size_t i=0;i<stats.segment_types.size();++i) std::cout << ",segmentType:count";
    std::cout << '\n';
  }
  std::cout << csv_escape(std::filesystem::path(path).filename().string()) << ',';
  if (stats.start_ms) std::cout << format_timestamp(*stats.start_ms); std::cout << ',';
  if (stats.end_ms) std::cout << format_timestamp(*stats.end_ms); std::cout << ',';
  if (stats.start_ms && stats.end_ms) std::cout << std::fixed << std::setprecision(2) << static_cast<double>(*stats.end_ms-*stats.start_ms)/3600000.0; std::cout << ',';
  auto print_opt=[&](const std::optional<double>& v,int precision){ if(v) std::cout<<std::fixed<<std::setprecision(precision)<<*v; };
  print_opt(stats.min_lat,2); std::cout << ','; print_opt(stats.max_lat,2); std::cout << ','; print_opt(stats.min_lon,2); std::cout << ','; print_opt(stats.max_lon,2); std::cout << ',';
  std::cout << dwell_count << ',' << target_count << ',';
  print_opt(stats.min_snr,3); std::cout << ','; print_opt(stats.max_snr,3); std::cout << ','; if(stats.n_snr) std::cout<<std::fixed<<std::setprecision(3)<<stats.sum_snr/static_cast<double>(stats.n_snr); std::cout << ',';
  print_opt(stats.min_rdot,3); std::cout << ','; print_opt(stats.max_rdot,3); std::cout << ','; if(stats.n_rdot) std::cout<<std::fixed<<std::setprecision(3)<<stats.sum_rdot/static_cast<double>(stats.n_rdot); std::cout << ',';
  print_opt(stats.min_xrng,3); std::cout << ','; print_opt(stats.max_xrng,3); std::cout << ',' << packets.size();
  for (const auto& [type,count] : stats.segment_types) std::cout << ',' << type << ':' << count;
  std::cout << '\n';
}


std::string visible_text(const std::string& value) {
  std::ostringstream out;
  out << '"';
  for (const unsigned char ch : value) {
    if (ch == '\\') out << "\\\\";
    else if (ch == '"') out << "\\\"";
    else if (ch >= 0x20 && ch <= 0x7e) out << static_cast<char>(ch);
    else out << "\\x" << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
             << static_cast<unsigned>(ch) << std::dec << std::nouppercase << std::setfill(' ');
  }
  out << '"';
  return out.str();
}

template <typename T>
std::string raw_value(const T& value) {
  std::ostringstream out;
  if constexpr (std::is_same_v<T, bool>) out << (value ? "true" : "false");
  else if constexpr (std::is_integral_v<T>) out << +value;
  else out << std::setprecision(15) << value;
  return out.str();
}
std::string raw_value(const std::string& value) { return visible_text(value); }

std::string wire_hex(std::span<const std::uint8_t> bytes);

template <typename T>
void raw_field(std::ostream& out, const std::string& id, const std::string& title,
               const std::string& units, const T& value,
               std::span<const std::uint8_t> wire = {}) {
  out << "    " << std::left << std::setw(10) << id << std::setw(44) << title
      << std::setw(12) << (units.empty() ? "-" : units) << raw_value(value);
  if (!wire.empty()) out << "  [wire: " << wire_hex(wire) << "]";
  out << '\n';
}
template <typename T>
void raw_field(std::ostream& out, const std::string& id, const std::string& title,
               const std::string& units, const std::optional<T>& value,
               std::span<const std::uint8_t> wire = {}) {
  if (value) raw_field(out, id, title, units, *value, wire);
}
std::string wire_hex(std::span<const std::uint8_t> bytes) {
  std::ostringstream out;
  for (std::size_t i=0;i<bytes.size();++i) {
    if (i) out << ' ';
    out << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
        << static_cast<unsigned>(bytes[i]);
  }
  return out.str();
}
void raw_bcs_field(std::ostream& out, const std::string& id, const std::string& title,
                   const std::string& value, std::span<const std::uint8_t> wire) {
  out << "    " << std::left << std::setw(10) << id << std::setw(44) << title
      << std::setw(12) << "-" << visible_text(value) << "  [wire: " << wire_hex(wire) << "]\n";
}

void raw_hex_field(std::ostream& out, const std::string& id, const std::string& title,
                   std::uint64_t value, unsigned digits,
                   std::span<const std::uint8_t> wire = {}) {
  std::ostringstream v;
  v << "0x" << std::uppercase << std::hex << std::setw(static_cast<int>(digits))
    << std::setfill('0') << value;
  raw_field(out, id, title, "-", v.str(), wire);
}

class RawCursor {
 public:
  explicit RawCursor(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}
  std::span<const std::uint8_t> take(std::size_t width) {
    if (position_ + width > bytes_.size()) throw std::invalid_argument("raw field exceeds payload");
    auto result = bytes_.subspan(position_, width); position_ += width; return result;
  }
  [[nodiscard]] std::size_t position() const { return position_; }
 private:
  std::span<const std::uint8_t> bytes_; std::size_t position_{};
};

bool raw_present(std::uint64_t mask, std::uint64_t field) { return (mask & field) != 0U; }

template <typename T>
void raw_optional_take(std::ostream& out, RawCursor& c, std::uint64_t mask, std::uint64_t field,
                       std::size_t width, const std::string& id, const std::string& title,
                       const std::string& units, const std::optional<T>& value) {
  if (!raw_present(mask, field)) return;
  const auto wire = c.take(width);
  if (value) raw_field(out,id,title,units,*value,wire);
}

void raw_target(std::ostream& out, const stanag4607::TargetReport& t, std::size_t index,
                std::uint64_t mask, bool edition_b) {
  out << "    Target Report " << index << "\n";
  RawCursor c(t.raw);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_1_mti_report_index,2,"D32.1","MTI Report Index","-",t.mti_report_index);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_2_target_location_hi_res_latitude,4,"D32.2","Target Latitude","deg",t.latitude_deg);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_3_target_location_hi_res_longitude,4,"D32.3","Target Longitude","deg",t.longitude_deg);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_4_target_location_delta_latitude,2,"D32.4","Target Delta Latitude","scaled",t.delta_latitude);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_5_target_location_delta_longitude,2,"D32.5","Target Delta Longitude","scaled",t.delta_longitude);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_6_target_location_geodetic_height,edition_b?4:2,"D32.6","Target Geodetic Height","m",t.geodetic_height_m);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_7_target_velocity_line_of_sight_component,2,"D32.7","Target Radial Velocity","m/s",t.line_of_sight_velocity_mps);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_8_target_wrap_velocity,2,"D32.8","Target Wrap Velocity","m/s",t.wrap_velocity_mps);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_9_target_snr,edition_b?2:1,"D32.9","Target SNR","dB",t.snr_db);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_10_target_classification,1,"D32.10","Target Classification","enum",t.classification);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_11_target_classification_probability,1,"D32.11","Classification Probability","%",t.classification_probability_pct);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_12_target_measurement_uncertainty_slant_range,2,"D32.12","Slant Range Uncertainty","m",t.slant_range_uncertainty_m);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_13_target_measurement_uncertainty_cross_range,2,"D32.13","Cross Range Uncertainty","m",t.cross_range_uncertainty_m);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_14_target_measurement_uncertainty_height,1,"D32.14","Height Uncertainty","m",t.height_uncertainty_m);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_15_target_measurement_uncertainty_radial_velocity,2,"D32.15","Radial Velocity Uncertainty","m/s",t.radial_velocity_uncertainty_mps);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_16_truth_tag_application,1,"D32.16","Truth Tag Application","enum",t.truth_tag_application);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_17_truth_tag_entity,4,"D32.17","Truth Tag Entity","-",t.truth_tag_entity);
  raw_optional_take(out,c,mask,stanag4607::dwell_mask::d32_18_target_radar_cross_section,edition_b?2:1,"D32.18","Radar Cross Section","dBsm",t.radar_cross_section_dbsm);
}

void raw_dwell(std::ostream& out, const stanag4607::DwellSegment& d, bool edition_b) {
  RawCursor c(d.raw);
  const auto d1wire = c.take(8);
  raw_hex_field(out,"D1","Dwell Existence Mask",d.existence_mask,16,d1wire);
  const auto m=d.existence_mask;
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d2_revisit_index,2,"D2","Revisit Index","-",d.revisit_index);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d3_dwell_index,2,"D3","Dwell Index","-",d.dwell_index);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d4_last_dwell_of_revisit,1,"D4","Last Dwell of Revisit","-",d.last_dwell_of_revisit);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d5_target_report_count,2,"D5","Target Report Count","reports",d.target_report_count);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d6_dwell_time,4,"D6","Dwell Time","ms",d.dwell_time_ms);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d7_sensor_position_latitude,4,"D7","Sensor Latitude","deg",d.sensor_latitude_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d8_sensor_position_longitude,4,"D8","Sensor Longitude","deg",d.sensor_longitude_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d9_sensor_position_altitude,4,"D9","Sensor Altitude","m",d.sensor_altitude_m);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d10_latitude_scale_factor,4,"D10","Latitude Scale","deg",d.latitude_scale_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d11_longitude_scale_factor,4,"D11","Longitude Scale","deg",d.longitude_scale_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d12_sensor_position_uncertainty_along_track,4,"D12","Sensor Position Uncertainty Along Track","m",d.sensor_position_uncertainty_along_track_m);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d13_sensor_position_uncertainty_cross_track,4,"D13","Sensor Position Uncertainty Cross Track","m",d.sensor_position_uncertainty_cross_track_m);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d14_sensor_position_uncertainty_altitude,2,"D14","Sensor Position Uncertainty Altitude","m",d.sensor_position_uncertainty_altitude_m);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d15_sensor_track,2,"D15","Sensor Track","deg",d.sensor_track_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d16_sensor_speed,4,"D16","Sensor Speed","m/s",d.sensor_speed_mps);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d17_sensor_vertical_velocity,1,"D17","Sensor Vertical Velocity","m/s",d.sensor_vertical_velocity_mps);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d18_sensor_track_uncertainty,1,"D18","Sensor Track Uncertainty","deg",d.sensor_track_uncertainty_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d19_sensor_speed_uncertainty,2,"D19","Sensor Speed Uncertainty","m/s",d.sensor_speed_uncertainty_mps);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d20_sensor_vertical_velocity_uncertainty,2,"D20","Sensor Vertical Velocity Uncertainty","m/s",d.sensor_vertical_velocity_uncertainty_mps);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d21_platform_orientation_heading,2,"D21","Platform Heading","deg",d.platform_heading_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d22_platform_orientation_pitch,2,"D22","Platform Pitch","deg",d.platform_pitch_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d23_platform_orientation_roll,2,"D23","Platform Roll","deg",d.platform_roll_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d24_dwell_area_center_latitude,4,"D24","Dwell Area Center Latitude","deg",d.dwell_area_center_latitude_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d25_dwell_area_center_longitude,4,"D25","Dwell Area Center Longitude","deg",d.dwell_area_center_longitude_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d26_dwell_area_range_half_extent,2,"D26","Dwell Area Range Half Extent","km",d.dwell_area_range_half_extent_km);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d27_dwell_area_dwell_angle_half_extent,2,"D27","Dwell Area Angle Half Extent","deg",d.dwell_area_angle_half_extent_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d28_sensor_orientation_heading,2,"D28","Sensor Orientation Heading","deg",d.sensor_orientation_heading_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d29_sensor_orientation_pitch,2,"D29","Sensor Orientation Pitch","deg",d.sensor_orientation_pitch_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d30_sensor_orientation_roll,2,"D30","Sensor Orientation Roll","deg",d.sensor_orientation_roll_deg);
  raw_optional_take(out,c,m,stanag4607::dwell_mask::d31_minimum_detectable_velocity,1,"D31","Minimum Detectable Velocity","m/s",d.minimum_detectable_velocity_mps);
  for (std::size_t i=0;i<d.target_reports.size();++i) raw_target(out,d.target_reports[i],i+1,m,edition_b);
}

void raw_segment_fields(std::ostream& out, const stanag4607::Packet& packet,
                        const stanag4607::Segment& segment) {
  const auto type=segment.header.segment_type_wire_value();
  const auto name=segment_name(packet.header.version_id,type,packet.header.framing_family);
  const bool edb=packet.header.framing_family=="edition-b";
  try {
    if(name=="MISSION") {
      auto m=stanag4607::decode_mission_segment(segment.payload,edb,true);
      const auto mw=std::span<const std::uint8_t>(segment.payload);
      raw_bcs_field(out,"M1","Mission Plan",m.mission_plan,mw.subspan(0,12)); raw_bcs_field(out,"M2","Flight Plan",m.flight_plan,mw.subspan(12,12));
      raw_field(out,"M3","Platform Type","enum",m.platform_type,mw.subspan(24,1)); raw_bcs_field(out,"M4","Platform Configuration",m.platform_configuration,mw.subspan(25,10));
      if(!edb){raw_field(out,"M5","Reference Year","year",m.reference_year,mw.subspan(35,2)); raw_field(out,"M6","Reference Month","month",m.reference_month,mw.subspan(37,1)); raw_field(out,"M7","Reference Day","day",m.reference_day,mw.subspan(38,1));}
    } else if(name=="DWELL") raw_dwell(out,stanag4607::decode_dwell_segment(segment.payload,true,packet.header.version_id,packet.header.framing_family),edb);
    else if(name=="FREE_TEXT") {
      auto f=stanag4607::decode_free_text_segment(segment.payload,true);
      raw_bcs_field(out,"F1","Originator ID",f.originator_id,std::span<const std::uint8_t>(segment.payload).subspan(0,10)); raw_bcs_field(out,"F2","Recipient ID",f.recipient_id,std::span<const std::uint8_t>(segment.payload).subspan(10,10)); raw_bcs_field(out,"F3","Free Text",f.text,std::span<const std::uint8_t>(segment.payload).subspan(20));
    } else if(name=="TEST_AND_STATUS") {
      auto t=stanag4607::decode_test_status_segment(segment.payload,edb,true);
      raw_field(out,"T1","Job ID","-",t.job_id); raw_field(out,"T2","Revisit Index","-",t.revisit_index); raw_field(out,"T3","Dwell Index","-",t.dwell_index);
      raw_field(out,"T4","Dwell Time","ms",t.dwell_time_ms); raw_field(out,"T5","Hardware Status","flags",t.hardware_status); raw_field(out,"T6","Mode Status","flags",t.mode_status);
    } else if(name=="PLATFORM_LOCATION") {
      auto l=stanag4607::decode_platform_location_segment(segment.payload,edb,true);
      raw_field(out,"L1","Location Time","ms",l.location_time_ms); raw_field(out,"L2","Latitude","deg",l.latitude_deg); raw_field(out,"L3","Longitude","deg",l.longitude_deg);
      raw_field(out,"L4","Altitude","m",l.altitude_m); raw_field(out,"L5","Track","deg",l.track_deg); raw_field(out,"L6","Speed","m/s",l.speed_mps); raw_field(out,"L7","Vertical Velocity","m/s",l.vertical_velocity_mps);
    } else if(name=="JOB_REQUEST") {
      auto r=stanag4607::decode_job_request_segment(segment.payload,true);
      raw_field(out,"R1","Requestor ID","-",r.requestor_id); raw_field(out,"R2","Requestor Task ID","-",r.requestor_task_id); raw_field(out,"R3","Priority","-",r.priority);
      for(std::size_t i=0;i<r.bounding_area.size();++i){raw_field(out,"R"+std::to_string(4+i*2),"Bounding Area Latitude "+std::to_string(i+1),"deg",r.bounding_area[i].first);raw_field(out,"R"+std::to_string(5+i*2),"Bounding Area Longitude "+std::to_string(i+1),"deg",r.bounding_area[i].second);}
      raw_field(out,"R12","Radar Mode","enum",r.radar_mode); raw_field(out,"R13","Range Resolution","cm",r.range_resolution_cm); raw_field(out,"R14","Cross-Range Resolution","dm",r.cross_range_resolution_dm);
      raw_field(out,"R15","Start Year","year",r.start_year); raw_field(out,"R16","Start Month","month",r.start_month); raw_field(out,"R17","Start Day","day",r.start_day); raw_field(out,"R18","Start Hour","hour",r.start_hour); raw_field(out,"R19","Start Minute","min",r.start_minute); raw_field(out,"R20","Start Second","s",r.start_second);
      raw_field(out,"R21","Allowed Delay","s",r.allowed_delay_s); raw_field(out,"R22","Duration","s",r.duration_s); raw_field(out,"R23","Revisit Interval","0.1 s",r.revisit_interval_ds); raw_field(out,"R24","Sensor ID Type","enum",r.sensor_type); raw_field(out,"R25","Sensor ID Model","-",r.sensor_model); raw_field(out,"R26","Request Type","flag",r.request_type);
    } else if(name=="JOB_ACKNOWLEDGE") {
      auto a=stanag4607::decode_job_acknowledge_segment(segment.payload,true);
      raw_field(out,"A1","Job ID","-",a.job_id); raw_field(out,"A2","Requestor ID","-",a.requestor_id); raw_field(out,"A3","Requestor Task ID","-",a.requestor_task_id); raw_field(out,"A4","Sensor Type","enum",a.sensor_type); raw_field(out,"A5","Sensor Model","-",a.sensor_model); raw_field(out,"A6","Priority","-",a.priority);
      for(std::size_t i=0;i<a.bounding_area.size();++i){raw_field(out,"A"+std::to_string(7+i*2),"Bounding Area Latitude "+std::to_string(i+1),"deg",a.bounding_area[i].first);raw_field(out,"A"+std::to_string(8+i*2),"Bounding Area Longitude "+std::to_string(i+1),"deg",a.bounding_area[i].second);}
      raw_field(out,"A15","Radar Mode","enum",a.radar_mode); raw_field(out,"A16","Duration","s",a.duration_s); raw_field(out,"A17","Revisit Interval","0.1 s",a.revisit_interval_ds); raw_field(out,"A18","Request Status","enum",a.request_status); raw_field(out,"A19","Start Year","year",a.start_year); raw_field(out,"A20","Start Month","month",a.start_month); raw_field(out,"A21","Start Day","day",a.start_day); raw_field(out,"A22","Start Hour","hour",a.start_hour); raw_field(out,"A23","Start Minute","min",a.start_minute); raw_field(out,"A24","Start Second","s",a.start_second); raw_field(out,"A25","Requestor Nationality ID","-",a.requestor_nationality);
    } else if(name=="JOB_DEFINITION") {
      auto j=stanag4607::decode_job_definition_segment(segment.payload,edb,true);
      RawCursor c(segment.payload);
      std::uint64_t jm=0;
      if(edb){jm=j.existence_mask.value_or(0);const auto w=c.take(4);raw_field(out,"J1","Existence Mask","-",jm,w);}
      auto emit=[&](bool present,std::size_t width,const std::string&id,const std::string&title,const std::string&units,const auto& value){if(!present)return;auto w=c.take(width);raw_field(out,id,title,units,value,w);};
      const auto jp=[&](stanag4607::job_definition_mask::Mask field){return !edb||raw_present(jm,field);};
      emit(jp(stanag4607::job_definition_mask::j2_job_id),4,"J2","Job ID","-",j.job_id); emit(jp(stanag4607::job_definition_mask::j3_sensor_type),1,"J3","Sensor Type","enum",j.sensor_type);
      if(jp(stanag4607::job_definition_mask::j4_sensor_model)){auto w=c.take(6);if(j.sensor_model) raw_bcs_field(out,"J4","Sensor Model",*j.sensor_model,w);} emit(jp(stanag4607::job_definition_mask::j5_target_filtering_flag),1,"J5","Target Filtering Flag","flags",j.target_filtering_flag); emit(jp(stanag4607::job_definition_mask::j6_priority),1,"J6","Priority","-",j.priority);
      std::size_t bi=0;
      constexpr std::array<std::pair<stanag4607::job_definition_mask::Mask,stanag4607::job_definition_mask::Mask>,4> bounds{{
        {stanag4607::job_definition_mask::j7_bounding_area_latitude_1,stanag4607::job_definition_mask::j8_bounding_area_longitude_1},
        {stanag4607::job_definition_mask::j9_bounding_area_latitude_2,stanag4607::job_definition_mask::j10_bounding_area_longitude_2},
        {stanag4607::job_definition_mask::j11_bounding_area_latitude_3,stanag4607::job_definition_mask::j12_bounding_area_longitude_3},
        {stanag4607::job_definition_mask::j13_bounding_area_latitude_4,stanag4607::job_definition_mask::j14_bounding_area_longitude_4}
      }};
      for(std::size_t i=0;i<bounds.size();++i){const auto [latitude_field,longitude_field]=bounds[i];std::optional<double> lat,lon;if(jp(latitude_field)){auto w=c.take(4);if(bi<j.bounding_area.size())lat=j.bounding_area[bi].first;raw_field(out,"J"+std::to_string(7+i*2),"Bounding Area Latitude "+std::to_string(i+1),"deg",lat,w);}if(jp(longitude_field)){auto w=c.take(4);if(bi<j.bounding_area.size())lon=j.bounding_area[bi].second;raw_field(out,"J"+std::to_string(8+i*2),"Bounding Area Longitude "+std::to_string(i+1),"deg",lon,w);}if(lat&&lon)++bi;}
      emit(jp(stanag4607::job_definition_mask::j15_radar_mode),1,"J15","Radar Mode","enum",j.radar_mode); emit(jp(stanag4607::job_definition_mask::j16_nominal_revisit_interval),2,"J16","Nominal Revisit Interval","0.1 s",j.nominal_revisit_interval_ds);
      emit(jp(stanag4607::job_definition_mask::j17_position_uncertainty_along_track),2,"J17","Position Uncertainty Along Track","m",j.position_uncertainty_along_track_m); emit(jp(stanag4607::job_definition_mask::j18_position_uncertainty_cross_track),2,"J18","Position Uncertainty Cross Track","m",j.position_uncertainty_cross_track_m); emit(jp(stanag4607::job_definition_mask::j19_position_uncertainty_altitude),2,"J19","Position Uncertainty Altitude","m",j.position_uncertainty_altitude_m); emit(jp(stanag4607::job_definition_mask::j20_track_heading_uncertainty),1,"J20","Track Heading Uncertainty","deg",j.track_heading_uncertainty_deg); emit(jp(stanag4607::job_definition_mask::j21_sensor_speed_uncertainty),2,"J21","Sensor Speed Uncertainty","m/s",j.sensor_speed_uncertainty_mps); emit(jp(stanag4607::job_definition_mask::j22_slant_range_standard_deviation),2,"J22","Slant Range Standard Deviation","m",j.slant_range_stddev_m); emit(jp(stanag4607::job_definition_mask::j23_cross_range_standard_deviation),2,"J23","Cross Range Standard Deviation","deg",j.cross_range_stddev_deg); emit(jp(stanag4607::job_definition_mask::j24_target_velocity_los_standard_deviation),2,"J24","Target Velocity LOS Standard Deviation","m/s",j.target_velocity_los_stddev_mps); emit(jp(stanag4607::job_definition_mask::j25_minimum_detectable_velocity),1,"J25","Minimum Detectable Velocity","m/s",j.minimum_detectable_velocity_mps); emit(jp(stanag4607::job_definition_mask::j26_detection_probability),1,"J26","Detection Probability","%",j.detection_probability_pct); emit(jp(stanag4607::job_definition_mask::j27_false_alarm_density),1,"J27","False Alarm Density","dB",j.false_alarm_density_db); emit(jp(stanag4607::job_definition_mask::j28_terrain_elevation_model),1,"J28","Terrain Elevation Model","enum",j.terrain_elevation_model); emit(jp(stanag4607::job_definition_mask::j29_geoid_model),1,"J29","Geoid Model","enum",j.geoid_model);
    } else if(name=="PROCESSING_HISTORY") {
      auto h=stanag4607::decode_processing_history_segment(segment.payload,true);
      raw_field(out,"C1","Processing Record Count","records",h.count); raw_field(out,"C2","Based-on Nationality","-",h.based_on_nationality); raw_field(out,"C3","Based-on Platform ID","-",h.based_on_platform_id); raw_field(out,"C4","Based-on Mission ID","-",h.based_on_mission_id); raw_field(out,"C5","Based-on Job ID","-",h.based_on_job_id);
      for(std::size_t i=0;i<h.records.size();++i){const auto&r=h.records[i];out<<"    Processing Record "<<i+1<<"\n";raw_field(out,"C6.1","Sequence","-",r.sequence);raw_field(out,"C6.2","Nationality","-",r.nationality);raw_field(out,"C6.3","Platform ID","-",r.platform_id);raw_field(out,"C6.4","Mission ID","-",r.mission_id);raw_field(out,"C6.5","Job ID","-",r.job_id);raw_field(out,"C6.6","Processing Performed","flags",r.processing_performed);}
    } else if(name=="HRR") {
      auto h=stanag4607::decode_hrr_segment(segment.payload,true,edb);
      raw_hex_field(out,"H1","HRR Existence Mask",h.existence_mask,10); raw_field(out,"H2","Revisit Index","-",h.revisit_index); raw_field(out,"H3","Dwell Index","-",h.dwell_index); raw_field(out,"H4","Last Dwell of Revisit","-",h.last_dwell_of_revisit); raw_field(out,"H5","MTI Report Index","-",h.mti_report_index); raw_field(out,"H6","Number Target Scatterers","scatterers",h.number_target_scatterers); raw_field(out,"H7","Number Range Samples","samples",h.number_range_samples); raw_field(out,"H8","Number Doppler Samples","samples",h.number_doppler_samples); raw_field(out,"H9","Mean Clutter Power","dB",h.mean_clutter_power_db); raw_field(out,"H10","Detection Threshold","dB",h.detection_threshold_db); raw_field(out,"H11","Range Resolution","cm",h.range_resolution_cm); raw_field(out,"H12","Range Bin Spacing","cm",h.range_bin_spacing_cm); raw_field(out,"H13","Doppler Resolution","Hz",h.doppler_resolution_hz); raw_field(out,"H14","Doppler Bin Spacing","Hz",h.doppler_bin_spacing_hz); raw_field(out,"H15","Center Frequency","GHz",h.center_frequency_ghz); raw_field(out,"H16","Compression Type","enum",h.compression_type); raw_field(out,"H17","Range Weighting Type","enum",h.range_weighting_type); raw_field(out,"H18","Doppler Weighting Type","enum",h.doppler_weighting_type); raw_field(out,"H19","Maximum Pixel Power","dB",h.maximum_pixel_power_db); raw_field(out,"H20","Maximum RCS","dBsm",h.maximum_rcs_dbsm); raw_field(out,"H21","Range of Origin","m",h.range_of_origin_m); raw_field(out,"H22","Doppler of Origin","Hz",h.doppler_of_origin_hz); raw_field(out,"H23","HRR Type","enum",h.hrr_type); raw_field(out,"H24","Processing Mask","flags",h.processing_mask); raw_field(out,"H25","Magnitude Bytes","bytes",h.magnitude_bytes); raw_field(out,"H26","Phase Bytes","bytes",h.phase_bytes); raw_field(out,"H27","Range Extent Pixels","pixels",h.range_extent_pixels); raw_field(out,"H28","Range to Nearest Edge","cm",h.range_to_nearest_edge_cm); raw_field(out,"H29","Zero Velocity Bin Index","-",h.zero_velocity_bin_index); raw_field(out,"H30","Target Radial Electrical Length","m",h.target_radial_electrical_length_m); raw_field(out,"H31","Electrical Length Uncertainty","m",h.electrical_length_uncertainty_m); raw_field(out,"H32","Packet Index","-",h.packet_index); raw_field(out,"H33","Total Packets","packets",h.total_packets);
      for(std::size_t i=0;i<h.scatterers.size();++i){
        const auto&s=h.scatterers[i];
        out<<"    HRR Scatterer "<<i+1<<"\n";
        if(stanag4607::hrr_mask::contains(h.existence_mask,stanag4607::hrr_mask::h34_1_magnitude)){
          raw_field(out,"H34.1","Magnitude Raw","-",s.magnitude_raw);
          raw_field(out,"H34.1","Magnitude","dB",s.magnitude_db);
        }
        if(stanag4607::hrr_mask::contains(h.existence_mask,stanag4607::hrr_mask::h34_2_phase)){
          raw_field(out,"H34.2","Phase Raw","-",s.phase_raw);
          raw_field(out,"H34.2","Phase","deg",s.phase_deg);
        }
        if(stanag4607::hrr_mask::contains(h.existence_mask,stanag4607::hrr_mask::h34_3_range_index))raw_field(out,"H34.3","Range Index","-",s.range_index);
        if(stanag4607::hrr_mask::contains(h.existence_mask,stanag4607::hrr_mask::h34_4_doppler_index))raw_field(out,"H34.4","Doppler Index","-",s.doppler_index);
      }
    } else if(name=="MARITIME_MODE") {
      auto m=stanag4607::decode_maritime_mode_segment(segment.payload,true);
      raw_hex_field(out,"MM1","Maritime Mode Existence Mask",m.existence_mask,8); raw_field(out,"MM2","Revisit Index","-",m.revisit_index); raw_field(out,"MM3","Dwell Index","-",m.dwell_index); raw_field(out,"MM4","MTI Report Index","-",m.mti_report_index); raw_field(out,"MM5","Dwell Time","ms",m.dwell_time_ms); raw_field(out,"MM6","Target Length","m",m.target_length_m); raw_field(out,"MM7","Target Width","m",m.target_width_m); raw_field(out,"MM8","Ship Type","enum",m.ship_type); raw_field(out,"MM9","Ship Type Probability","%",m.ship_type_probability_pct); raw_field(out,"MM10","Location Type","enum",m.location_type); raw_field(out,"MM11","Shoreline Database","enum",m.shoreline_database); raw_field(out,"MM12","CRV Screening Enabled","-",m.crv_screening_enabled); raw_field(out,"MM13","CRV Range Batches","batches",m.crv_range_batches); raw_field(out,"MM14","Average CRV","m/s",m.average_crv_mps); raw_field(out,"MM15","Sea State","enum",m.sea_state); raw_field(out,"MM16","Wind Direction","deg",m.wind_direction_deg); raw_field(out,"MM17","Wind Speed Code","enum",m.wind_speed_code); raw_field(out,"MM18","Wave Direction","deg",m.wave_direction_deg); raw_field(out,"MM19","Wave Height","m",m.wave_height_m); raw_field(out,"MM20","Wave Velocity","m/s",m.wave_velocity_mps); raw_field(out,"MM21","Extension Flag","-",m.extension_flag);
      for(std::size_t i=0;i<m.clutter_detections.size();++i){const auto&c=m.clutter_detections[i];out<<"    Maritime Clutter Detection "<<i+1<<"\n";raw_field(out,"MM22.1","Report Index","-",c.report_index);raw_field(out,"MM22.2","Range Batch Size","dm",c.range_batch_size_dm);raw_field(out,"MM22.3","Notch Half Width","dm/s",c.notch_half_width_dmps);raw_field(out,"MM22.4","Radial Velocity","dm/s",c.radial_velocity_dmps);}
    } else if(name=="PACKET_SECURITY") {
      auto p=stanag4607::decode_packet_security_segment(segment.payload,true); raw_field(out,"PS1","Security Syntax","enum",p.syntax); raw_field(out,"PS2","Security Content","UTF-8",p.text);
    } else {
      out << "    [No semantic field decoder is available for this segment type.]\n";
    }
  } catch(const std::exception& e) {
    out << "    [Semantic decode failed: " << e.what() << "]\n";
  }
}

int process_raw_file(const std::string& path, std::ostream& out) {
  const auto bytes=read_file(path); const auto packets=stanag4607::read_packets(bytes);
  out << "File: " << path << "\nBytes: " << bytes.size() << "\nPackets: " << packets.size() << "\n";
  for(std::size_t pi=0;pi<packets.size();++pi){const auto&p=packets[pi];const bool edb=p.header.framing_family=="edition-b";
    out << "\nPacket " << pi+1 << "  offset=" << p.offset << "  size=" << p.header.packet_size << "\n";
    out << "    " << std::left << std::setw(10) << "Field" << std::setw(44) << "Title" << std::setw(12) << "Units" << "Value\n";
    const auto ph=std::span<const std::uint8_t>(p.header.raw);
    if(edb) raw_bcs_field(out,"P1","Synchronization Pattern",std::string("NATO4607"),ph.subspan(0,8));
    raw_bcs_field(out,edb?"P2":"P1","Version ID",p.header.version_id,ph.subspan(edb?8:0,2)); raw_field(out,edb?"P3":"P2","Packet Size","bytes",p.header.packet_size,ph.subspan(edb?10:2,4));
    raw_bcs_field(out,edb?"P4":"P3","Nationality",p.header.nationality,ph.subspan(edb?14:6,2)); raw_field(out,edb?"P5":"P4","Security Classification","enum",p.header.security_classification_wire_value(),ph.subspan(edb?16:8,1));
    raw_bcs_field(out,edb?"P6":"P5","Security Classification System",p.header.security_classification_system,ph.subspan(edb?17:9,2)); raw_hex_field(out,edb?"P7":"P6","Security Code",p.header.security_code,4,ph.subspan(edb?19:11,2));
    raw_field(out,edb?"P8":"P7","Exercise Indicator","enum",p.header.exercise_indicator_wire_value(),ph.subspan(edb?21:13,1)); raw_bcs_field(out,edb?"P9":"P8","Platform ID",p.header.platform_id,ph.subspan(edb?22:14,10));
    raw_field(out,edb?"P10":"P9","Mission ID","-",p.header.mission_id,ph.subspan(edb?32:24,4)); raw_field(out,edb?"P11":"P10","Job ID","-",p.header.job_id,ph.subspan(edb?36:28,4));
    if(edb){raw_field(out,"P12","Reference Year","year",p.header.reference_year,ph.subspan(40,2));raw_field(out,"P13","Reference Month","month",p.header.reference_month,ph.subspan(42,1));raw_field(out,"P14","Reference Day","day",p.header.reference_day,ph.subspan(43,1));raw_field(out,"P15","Timestamp","ms",p.header.timestamp_ms,ph.subspan(44,4));}
    for(std::size_t si=0;si<p.segments.size();++si){const auto&s=p.segments[si];const auto type=s.header.segment_type_wire_value();out<<"\n  Segment "<<si+1<<"  "<<segment_name(p.header.version_id,type,p.header.framing_family)<<"  offset="<<s.offset<<"  size="<<s.header.segment_size<<"\n";const auto sh=std::span<const std::uint8_t>(s.header.raw);raw_field(out,"S1","Segment Type","enum",type,sh.subspan(0,1));raw_field(out,"S2","Segment Size","bytes",s.header.segment_size,sh.subspan(1,4));raw_segment_fields(out,p,s);}
  }
  return 0;
}

int process_file(const std::string& path, bool summary, const std::string& format, bool csv_header) {
  const auto bytes = read_file(path);
  const auto packets = stanag4607::read_packets(bytes);
  if (format == "csv") { print_csv_summary(path, packets, csv_header); return 0; }
  std::map<std::string, std::size_t> versions;
  std::map<std::string, std::size_t> segments;
  std::map<std::string, std::size_t> platform_packets;
  std::map<std::tuple<int,std::string,int>, std::size_t> security_packets;
  std::map<int, std::size_t> exercise_packets;
  std::size_t dwell_count = 0;
  std::size_t target_count = 0;
  for (const auto& packet : packets) {
    ++versions[packet.header.version_id];
    ++platform_packets[packet.header.platform_id];
    ++security_packets[{packet.header.security_classification_wire_value(), packet.header.security_classification_system, packet.header.security_code}];
    ++exercise_packets[packet.header.exercise_indicator_wire_value()];
    for (const auto& segment : packet.segments) {
      const auto type = segment.header.segment_type_wire_value();
      ++segments[segment_name(packet.header.version_id, type, packet.header.framing_family)];
      if (type == 2 && supports_dwell_semantics(packet.header.version_id, packet.header.framing_family)) {
        const auto dwell = stanag4607::decode_dwell_segment(segment.payload, true, packet.header.version_id, packet.header.framing_family);
        ++dwell_count;
        target_count += dwell.target_reports.size();
      }
    }
  }
  const auto validation_issues = stanag4607::validate_packets(packets);
  if (format == "text") {
    std::cout << "File: " << path << "\nPackets: " << packets.size()
              << "\nPlatforms: " << platform_packets.size() << "\n";
    for (const auto& [platform, count] : platform_packets) {
      std::cout << "  " << (platform.empty() ? "<blank>" : platform)
                << ": " << count << " packet" << (count == 1 ? "" : "s") << "\n";
    }
    std::cout << "Versions:";
    for (const auto& [version, count] : versions) {
      std::cout << " " << (version.empty() ? "<blank>" : version) << "=" << count;
    }
    std::cout << "\nBytes: " << bytes.size() << "\nSegments:";
    for (const auto& [name, count] : segments) std::cout << " " << name << "=" << count;
    std::cout << "\nSecurity:\n";
    auto class_name=[](int v){switch(v){case 1:return "TOP SECRET";case 2:return "SECRET";case 3:return "CONFIDENTIAL";case 4:return "RESTRICTED";case 5:return "UNCLASSIFIED";default:return "UNKNOWN";}};
    for (const auto& [key,count] : security_packets) { const auto& [cl,sys,code]=key; std::cout << "  " << class_name(cl) << " (" << cl << "), system=" << (sys.empty()?"<blank>":sys) << ", code=0x" << std::hex << std::setw(4) << std::setfill('0') << code << std::dec << std::setfill(' ') << ": " << count << " packets\n"; }
    std::cout << "Exercise Indicator:\n";
    for (const auto& [value,count] : exercise_packets) {
      std::cout << "  " << stanag4607::exercise_indicator_name(static_cast<std::uint8_t>(value))
                << " (" << value << ", 0x" << std::hex << std::setw(2) << std::setfill('0') << value
                << std::dec << std::setfill(' ') << "): " << count << " packets\n";
    }
    std::map<std::string,std::size_t> validation_counts; std::size_t validation_errors=0;
    for(const auto& issue:validation_issues){++validation_counts[issue.code + (issue.field_id.empty()?"":":"+issue.field_id)]; if(issue.severity=="error")++validation_errors;}
    std::cout << "Validation:\n  issues: " << validation_issues.size() << "\n  errors: " << validation_errors << "\n";
    for(const auto& [name,count]:validation_counts) std::cout << "  " << name << ": " << count << "\n";
    std::cout << "Dwells: " << dwell_count
              << "\nTarget reports: " << target_count << '\n';
    return 0;
  }
  std::cout << "{\"byte_count\":" << bytes.size() << ",\"dwell_count\":" << dwell_count
            << ",\"file\":\"" << json_escape(path) << "\",\"packet_count\":" << packets.size();
  std::cout << ",\"exercise_indicators\":{"; bool eif_first=true; for(const auto& [v,c]:exercise_packets){if(!eif_first)std::cout<<',';eif_first=false;std::cout<<'\"'<<v<<"\":"<<c;} std::cout << "}";
  std::cout << ",\"validation_issue_count\":" << validation_issues.size();
  if (!summary) {
    std::cout << ",\"packets\":[";
    for (std::size_t pi = 0; pi < packets.size(); ++pi) {
      if (pi) std::cout << ',';
      const auto& packet = packets[pi];
      std::cout << "{\"index\":" << pi + 1 << ",\"job_id\":" << packet.header.job_id
                << ",\"mission_id\":" << packet.header.mission_id << ",\"offset\":" << packet.offset
                << ",\"platform_id\":\"" << json_escape(packet.header.platform_id)
                << "\",\"framing_family\":\"" << packet.header.framing_family << "\""
                << ",\"header_size\":" << packet.header.header_size
                << ",\"reference_date\":";
      if (packet.header.reference_year && packet.header.reference_month && packet.header.reference_day) {
        std::cout << "\"" << *packet.header.reference_year << "-" << std::setw(2) << std::setfill('0') << +*packet.header.reference_month << "-" << std::setw(2) << +*packet.header.reference_day << std::setfill(' ') << "\"";
      } else std::cout << "null";
      std::cout << ",\"timestamp_ms\":"; optional_json(std::cout, packet.header.timestamp_ms);
      std::cout << ",\"decode_status\":\"" << (packet.decode_status.rfind("complete",0)==0?"complete":packet.decode_status) << "\",\"issues\":[],\"segments\":[";
      for (std::size_t si = 0; si < packet.segments.size(); ++si) {
        if (si) std::cout << ',';
        const auto& segment = packet.segments[si];
        const auto type = segment.header.segment_type_wire_value();
        std::cout << "{\"index\":" << si + 1 << ",\"offset\":" << segment.offset
                  << ",\"payload_size\":" << segment.payload.size() << ",\"size\":"
                  << segment.header.segment_size << ",\"type\":" << +type
                  << ",\"type_name\":\"" << segment_name(packet.header.version_id, type, packet.header.framing_family) << '"';
        if (type == 2 && supports_dwell_semantics(packet.header.version_id, packet.header.framing_family)) { std::cout << ",\"dwell\":"; dwell_json(std::cout, stanag4607::decode_dwell_segment(segment.payload, true, packet.header.version_id, packet.header.framing_family)); }
        std::cout << '}';
      }
      std::cout << "],\"size\":" << packet.header.packet_size << ",\"version_id\":\""
                << json_escape(packet.header.version_id) << "\"}";
    }
    std::cout << ']';
  }
  std::cout << ",\"schema\":\"stanag4607-dump-v1\",\"segment_counts\":{";
  bool first = true;
  for (const auto& [name, count] : segments) {
    if (!first) std::cout << ',';
    first = false;
    std::cout << '"' << json_escape(name) << "\":" << count;
  }
  std::cout << "},\"target_report_count\":" << target_count << ",\"versions\":{";
  first = true;
  for (const auto& [version, count] : versions) {
    if (!first) std::cout << ',';
    first = false;
    std::cout << '"' << json_escape(version) << "\":" << count;
  }
  std::cout << "}}\n";
  return 0;
}

struct DwellMaskDistribution {
  std::size_t files_analyzed{};
  std::size_t files_with_dwells{};
  std::size_t files_without_dwells{};
  std::size_t files_failed{};
  std::size_t total_dwells{};
  std::map<std::uint64_t, std::size_t> dwell_counts;
  std::map<std::uint64_t, std::size_t> file_counts;
};

std::string mask_hex(std::uint64_t mask) {
  std::ostringstream out;
  out << "0x" << std::uppercase << std::hex << std::setw(16) << std::setfill('0') << mask;
  return out.str();
}

int print_dwell_mask_distribution(const std::vector<std::string>& paths, const std::string& format) {
  DwellMaskDistribution stats;
  for (const auto& path : paths) {
    try {
      const auto packets = stanag4607::read_packets(read_file(path));
      ++stats.files_analyzed;
      std::map<std::uint64_t, bool> masks_in_file;
      std::size_t file_dwells = 0;
      for (const auto& packet : packets) {
        if (!supports_dwell_semantics(packet.header.version_id, packet.header.framing_family)) continue;
        for (const auto& segment : packet.segments) {
          if (segment.header.segment_type_wire_value() != 2) continue;
          // --dwell-masks is intentionally a lightweight structural extractor.
          // The Existence Mask is the first 8 bytes of every Dwell payload, so
          // do not invoke the full semantic Dwell decoder or validate unrelated
          // fields such as Last Dwell of Revisit. Packet/segment framing must
          // still be valid so that these bytes are unambiguous.
          if (segment.payload.size() < 8) throw std::runtime_error("truncated Dwell existence mask");
          std::uint64_t mask = 0;
          for (std::size_t i = 0; i < 8; ++i) mask = (mask << 8U) | segment.payload[i];
          ++stats.dwell_counts[mask];
          ++stats.total_dwells;
          ++file_dwells;
          masks_in_file[mask] = true;
        }
      }
      if (file_dwells) {
        ++stats.files_with_dwells;
        for (const auto& [mask, _] : masks_in_file) ++stats.file_counts[mask];
      } else {
        ++stats.files_without_dwells;
      }
    } catch (const std::exception& error) {
      ++stats.files_failed;
      std::cerr << "stanag4607-dump: " << path << ": " << error.what() << '\n';
    }
  }

  struct Row { std::uint64_t mask{}; std::size_t dwells{}; std::size_t files{}; };
  std::vector<Row> rows;
  for (const auto& [mask, count] : stats.dwell_counts) rows.push_back({mask, count, stats.file_counts[mask]});
  std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
    if (a.dwells != b.dwells) return a.dwells > b.dwells;
    return a.mask < b.mask;
  });

  if (format == "csv") {
    std::cout << "mask,dwells,percent_of_dwells,files,percent_of_files_with_dwells,files_analyzed,files_with_dwells,files_without_dwells,files_failed,total_dwells,distinct_masks\n";
    for (const auto& row : rows) {
      const double dp = stats.total_dwells ? (100.0 * row.dwells / stats.total_dwells) : 0.0;
      const double fp = stats.files_with_dwells ? (100.0 * row.files / stats.files_with_dwells) : 0.0;
      std::cout << mask_hex(row.mask) << ',' << row.dwells << ',' << std::fixed << std::setprecision(6) << dp << ','
                << row.files << ',' << fp << ',' << stats.files_analyzed << ',' << stats.files_with_dwells << ','
                << stats.files_without_dwells << ',' << stats.files_failed << ',' << stats.total_dwells << ',' << rows.size() << '\n';
    }
    return stats.files_failed ? 1 : 0;
  }

  if (format == "json") {
    std::cout << "{\"schema\":\"stanag4607-dwell-mask-summary-v1\",\"files_analyzed\":" << stats.files_analyzed
              << ",\"files_with_dwells\":" << stats.files_with_dwells << ",\"files_without_dwells\":" << stats.files_without_dwells
              << ",\"files_failed\":" << stats.files_failed << ",\"total_dwells\":" << stats.total_dwells
              << ",\"distinct_masks\":" << rows.size() << ",\"masks\":[";
    bool first = true;
    for (const auto& row : rows) {
      if (!first) std::cout << ','; first = false;
      const double dp = stats.total_dwells ? (100.0 * row.dwells / stats.total_dwells) : 0.0;
      const double fp = stats.files_with_dwells ? (100.0 * row.files / stats.files_with_dwells) : 0.0;
      std::cout << "{\"mask\":\"" << mask_hex(row.mask) << "\",\"dwells\":" << row.dwells
                << ",\"percent_of_dwells\":" << std::setprecision(12) << dp << ",\"files\":" << row.files
                << ",\"percent_of_files_with_dwells\":" << fp << '}';
    }
    std::cout << "]}\n";
    return stats.files_failed ? 1 : 0;
  }

  std::cout << "Dwell Existence Mask Distribution\n"
            << "Files analyzed: " << stats.files_analyzed << "\n"
            << "Files with dwells: " << stats.files_with_dwells << "\n"
            << "Files without dwells: " << stats.files_without_dwells << "\n"
            << "Files failed: " << stats.files_failed << "\n"
            << "Dwells: " << stats.total_dwells << "\n"
            << "Distinct masks: " << rows.size() << "\n"
            << "Mask                 Dwells      % Dwells   Files    % Files-with-Dwells\n";
  for (const auto& row : rows) {
    const double dp = stats.total_dwells ? (100.0 * row.dwells / stats.total_dwells) : 0.0;
    const double fp = stats.files_with_dwells ? (100.0 * row.files / stats.files_with_dwells) : 0.0;
    std::cout << std::left << std::setw(20) << mask_hex(row.mask) << std::right << std::setw(11) << row.dwells
              << std::setw(12) << std::fixed << std::setprecision(3) << dp << std::setw(8) << row.files
              << std::setw(22) << fp << '\n';
  }
  return stats.files_failed ? 1 : 0;
}

void usage(std::ostream& out = std::cout) {
  out << "stanag4607-dump " << TOOLKIT_VERSION << R"HELP(

Usage:
  stanag4607-dump [options] FILE [FILE ...]

Inspect one or more STANAG 4607 / AEDP-4607 files. Wildcard patterns are
expanded by the application so quoted patterns work consistently on Windows
and Unix-like systems.

Options:
  --summary
      Print the compact packet/platform/version/segment/security/Dwell/target
      summary instead of a detailed dump.

  --dwell-masks, --dwell-mask-summary
      Aggregate Dwell Existence Mask usage across all selected files. Reports
      Dwell frequency and file prevalence for each distinct 64-bit mask.

  --raw
      Print packet and segment fields sequentially as field ID, title, units,
      and decoded value. Only fields in successfully decoded structures are
      printed. Fixed-width BCS/text fields also show their exact wire bytes so
      space padding and NUL padding remain visible. Unsupported segment families
      are identified but not invented.

  --output-filename FILE
      Write normal output to FILE instead of standard output. Useful with
      --raw for retaining a complete field-by-field inspection report.

  --format FORMAT
      Output format: text, json, or csv. Default: text.
      With multiple files, CSV emits one header followed by one row per file.

  --version
      Print the application version and exit.

  -h, --help
      Show this complete help and exit.

Examples:
  stanag4607-dump --summary sample.4607
  stanag4607-dump --summary "*.4607"
  stanag4607-dump --dwell-masks --format csv "../samples/*.4607"
  stanag4607-dump --format csv "../samples/*.4607"
  stanag4607-dump --format json sample.4607
  stanag4607-dump --raw sample.4607
  stanag4607-dump --raw --output-filename sample.raw.txt sample.4607

Exit status:
  0  success
  1  input/decode processing error
  2  command-line or file-selection error
)HELP";
}
} // namespace

int main(int argc, char** argv) {
  try {
    bool summary = false;
    bool dwell_masks = false;
    bool raw = false;
    std::string output_filename;
    std::string format = "text";
    std::vector<std::string> input_paths;
    for (int i = 1; i < argc; ++i) {
      const std::string arg = argv[i];
      if (arg == "--version") { std::cout << "stanag4607-dump " << TOOLKIT_VERSION << "\n"; return 0; }
      else if (arg == "--help" || arg == "-h") { usage(); return 0; }
      else if (arg == "--summary") summary = true;
      else if (arg == "--dwell-masks" || arg == "--dwell-mask-summary") dwell_masks = true;
      else if (arg == "--raw") raw = true;
      else if (arg == "--output-filename" && i + 1 < argc) output_filename = argv[++i];
      else if (arg == "--format" && i + 1 < argc) format = argv[++i];
      else if (!arg.empty() && arg[0] == '-') { std::cerr << "error: unknown option: " << arg << "\nTry 'stanag4607-dump --help' for usage.\n"; return 2; }
      else input_paths.push_back(arg);
    }
    if (input_paths.empty()) { std::cerr << "error: no input file specified\nTry 'stanag4607-dump --help' for usage.\n"; return 2; }
    if (format != "json" && format != "text" && format != "csv") { std::cerr << "error: invalid --format: " << format << "\nTry 'stanag4607-dump --help' for usage.\n"; return 2; }
    if (raw && (summary || dwell_masks || format != "text")) { std::cerr << "error: --raw cannot be combined with --summary, --dwell-masks, or non-text --format\n"; return 2; }
    // Native wildcard expansion for consistent Windows/Linux behavior.
    auto wildcard_match=[](const std::string& pat,const std::string& text){
      std::size_t p=0,t=0,star=std::string::npos,mark=0;
      while(t<text.size()){ if(p<pat.size()&&(pat[p]=='?'||pat[p]==text[t])){++p;++t;} else if(p<pat.size()&&pat[p]=='*'){star=p++;mark=t;} else if(star!=std::string::npos){p=star+1;t=++mark;} else return false;}
      while(p<pat.size()&&pat[p]=='*')++p; return p==pat.size(); };
    std::vector<std::string> expanded;
    for(const auto& spec:input_paths){
      if(spec.find_first_of("*?")==std::string::npos){expanded.push_back(spec);continue;}
      std::filesystem::path sp(spec); auto dir=sp.has_parent_path()?sp.parent_path():std::filesystem::path("."); auto pat=sp.filename().string();
      std::vector<std::string> matches; if(std::filesystem::exists(dir)) for(const auto& e:std::filesystem::directory_iterator(dir)) if(e.is_regular_file()&&wildcard_match(pat,e.path().filename().string())) matches.push_back(e.path().string());
      std::sort(matches.begin(),matches.end()); if(matches.empty()){std::cerr<<"stanag4607-dump "<<TOOLKIT_VERSION<<"\nerror: no files matched pattern: "<<spec<<"\n";return 2;} expanded.insert(expanded.end(),matches.begin(),matches.end());
    }
    std::ofstream output_file;
    std::streambuf* saved_cout = nullptr;
    if (!output_filename.empty()) {
      output_file.open(output_filename, std::ios::out | std::ios::trunc);
      if (!output_file) { std::cerr << "error: cannot open output file: " << output_filename << "\n"; return 2; }
      saved_cout = std::cout.rdbuf(output_file.rdbuf());
    }
    if (dwell_masks) { const int result=print_dwell_mask_distribution(expanded, format); if(saved_cout) std::cout.rdbuf(saved_cout); return result; }
    if (raw) {
      int raw_rc=0;
      for(std::size_t n=0;n<expanded.size();++n){if(n)std::cout<<"\n";try{process_raw_file(expanded[n],std::cout);}catch(const std::exception&e){std::cerr<<"stanag4607-dump: "<<expanded[n]<<": "<<e.what()<<'\n';raw_rc=1;}}
      if(saved_cout) std::cout.rdbuf(saved_cout);
      return raw_rc;
    }
    int rc = 0;
    for (std::size_t n = 0; n < expanded.size(); ++n) {
      if (n && format == "text") std::cout << '\n';
      try {
        const int file_rc = process_file(expanded[n], summary, format, n == 0);
        if (file_rc != 0) rc = file_rc;
      } catch (const std::exception& error) {
        std::cerr << "stanag4607-dump: " << expanded[n] << ": " << error.what() << '\n';
        rc = 1;
      }
    }
    if (saved_cout) std::cout.rdbuf(saved_cout);
    return rc;
  } catch (const std::exception& error) {
    std::cerr << "stanag4607-dump: " << error.what() << '\n';
    return 1;
  }
}
