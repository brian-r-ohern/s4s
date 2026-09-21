// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
public enum SegmentType {
  MISSION(1), DWELL(2), HRR(3), RANGE_DOPPLER(4), JOB_DEFINITION(5), FREE_TEXT(6),
  LOW_REFLECTIVITY_INDEX(7), GROUP(8), ATTACHED_TARGET(9), TEST_AND_STATUS(10),
  SYSTEM_SPECIFIC(11), PROCESSING_HISTORY(12), PLATFORM_LOCATION(13),
  JOB_REQUEST(101), JOB_ACKNOWLEDGE(102);
  private final int wire;
  SegmentType(int wire){this.wire=wire;}
  public int wireValue(){return wire;}
  public static SegmentType fromWire(int value){for(var t:values())if(t.wire==value)return t;return null;}
}
