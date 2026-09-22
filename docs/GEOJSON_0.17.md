# GeoJSON output (v0.17.0)

The three filter applications can emit the filtered result as an RFC 7946 GeoJSON FeatureCollection instead of a STANAG 4607 binary stream:

```text
stanag4607-filter input.4607 -o result.geojson --output-format geojson [filters]
stanag4607-filter input.4607 -o result.geojson --output-format geojson [filters]
java -jar stanag4607-filter-1.0.1.jar input.4607 -o result.geojson --output-format geojson [filters]
```

`stanag4607` remains the default output format. All existing header, time, spatial, SNR, radial-velocity, and empty-Dwell filters run before projection. The GeoJSON step additionally applies the requested time window to NAV observations, whose timestamps are carried in Platform Location Segments rather than Dwells.

## Feature mapping

| STANAG 4607 content | GeoJSON geometry | `feature_type` | Properties |
|---|---|---|---|
| Job Definition | bounding-area `Polygon` | `job` | `filename`, `start_time`, `stop_time`, `job_id` |
| Platform Location/NAV | grouped `LineString` | `nav` | `platform_id`, `mission_id`, `start_time`, `stop_time` |
| Dwell | distorted-wedge `Polygon` | `dwell` | `filename`, `timestamp` |
| Target Report | `Point` | `detection` | `filename`, `timestamp` |

Coordinates use GeoJSON order: `[longitude, latitude]`. Timestamps are UTC ISO 8601 values with millisecond precision. Job features are deduplicated by Job ID and bounding geometry. A Job is emitted only when it is referenced by retained Dwell or NAV content, when such content identifies active jobs.

The Dwell wedge is derived on a spherical Earth from sensor position, Dwell-area center, range half extent, and angle half extent. Its four corners are the near/far ranges at the two limiting bearings; the first corner is repeated to close the ring. This is an intentionally visual footprint, not a replacement for authoritative sensor coverage modeling.

Features whose required geometry cannot be constructed are omitted and counted in the command summary. A NAV track needs at least two retained observations. HRR, Maritime Mode, and all other segment types do not produce GeoJSON geometry in v0.17.0.

## Scope and interoperability

The output is standard GeoJSON JSON and is designed for common GIS viewers. v0.17.0 does not add a coordinate reference system member because RFC 7946 uses WGS 84 longitude/latitude coordinates. The binary filtering pipeline remains authoritative for selection and editing behavior; GeoJSON is a terminal visualization/export representation.
