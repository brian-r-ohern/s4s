// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.util.List;
public record DwellSegment(
  long existenceMask, Integer revisitIndex, Integer dwellIndex,
  Boolean lastDwellOfRevisit, Integer targetReportCount, Long dwellTimeMs,
  Double sensorLatitudeDeg, Double sensorLongitudeDeg, Double sensorAltitudeM,
  Double latitudeScaleDeg, Double longitudeScaleDeg,
  Double sensorPositionUncertaintyAlongTrackM,
  Double sensorPositionUncertaintyCrossTrackM,
  Double sensorPositionUncertaintyAltitudeM, Double sensorTrackDeg,
  Double sensorSpeedMps, Double sensorVerticalVelocityMps,
  Integer sensorTrackUncertaintyDeg, Double sensorSpeedUncertaintyMps,
  Double sensorVerticalVelocityUncertaintyMps, Double platformHeadingDeg,
  Double platformPitchDeg, Double platformRollDeg,
  Double dwellAreaCenterLatitudeDeg, Double dwellAreaCenterLongitudeDeg,
  Double dwellAreaRangeHalfExtentKm, Double dwellAreaAngleHalfExtentDeg,
  Double sensorOrientationHeadingDeg, Double sensorOrientationPitchDeg,
  Double sensorOrientationRollDeg, Double minimumDetectableVelocityMps,
  List<TargetReport> targetReports, byte[] raw) {
  public DwellSegment { targetReports=List.copyOf(targetReports); raw=raw.clone(); }
  @Override public byte[] raw(){return raw.clone();}
}
