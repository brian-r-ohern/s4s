// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "stanag4607/model.hpp"
#include <optional>
#include <string>
#include <vector>

namespace stanag4607 {
struct GeoJsonStats { std::size_t jobs{},nav_tracks{},nav_points{},dwells{},detections{},omitted_missing_geometry{}; };
std::string filtered_geojson(const std::vector<Packet>& packets,const std::string& input_filename,
                             std::optional<long long> start_time={},std::optional<long long> end_time={},
                             GeoJsonStats* stats=nullptr);
}
