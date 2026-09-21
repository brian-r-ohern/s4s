# v0.17.0 verification record

The v0.17.0 release adds GeoJSON as a terminal output representation for all three filters.

## Exercised behavior

- Public Edition 4 situation-awareness sample: 194 packets, 154 Dwells, 218 Target Reports.
- Expected GeoJSON: one Job Polygon, 154 Dwell wedge Polygons, 218 detection Points, and no omissions.
- Python, C++, and Java outputs parsed to exactly equal JSON values: 373 total features with identical properties, coordinates, order, and millisecond UTC timestamps.
- Edition B synthetic smoke sample: C++ and Python outputs were equal; the single target lacks sufficient geometry and was correctly counted as omitted.
- Synthetic NAV unit coverage: three Platform Location observations were time-filtered inclusively to two points and emitted as one LineString with the expected platform, mission, start, and stop metadata.
- Default filter output remains binary STANAG 4607 unless `--output-format geojson` is selected.

## Windows 11 acceptance

- CMake configured the project with Ninja and MSYS2 UCRT64 GNU C++ 16.1.0.
- All C++ targets built successfully.
- All eight CTest tests passed in 8.52 seconds: model, primitives, segment walker, Dwell, semantic segments, writer, validation, and Edition B.
- The C++ GeoJSON exporter processed 44,559 packets containing 43,097 Dwells and 12,076 Target Reports without validation findings, packet drops, or missing geometry.
- The resulting FeatureCollection contained 55,690 features: 517 Job polygons, 43,097 Dwell polygons, and 12,076 detection points.
- QGIS opened and visualized the GeoJSON directly by drag-and-drop without preprocessing.

## Builds

- C++20 filter, dump, and down-converter compiled successfully with GNU C++ and static libgcc/libstdc++ linkage.
- All Java main sources compiled successfully with JDK 17; both executable JARs were generated.
- The Python v0.17.0 wheel was generated without build isolation.
- Python source and test modules passed `compileall`.

The Linux packaging host did not provide CMake, Maven, or pytest. Consequently, the complete historical JUnit and pytest suites were not rerun there. The three new GeoJSON Python tests were invoked directly and passed, the GeoJSON CLI paths were exercised in every language, and the complete C++ CTest suite subsequently passed on Windows as recorded above.
