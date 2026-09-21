// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
public enum ExerciseIndicator {
  OPERATION_REAL(0), OPERATION_SIMULATED(1), OPERATION_SYNTHESIZED(2),
  EXERCISE_REAL(128), EXERCISE_SIMULATED(129), EXERCISE_SYNTHESIZED(130),
  OPERATIONAL(128), EXERCISE(129);
  private final int wire; ExerciseIndicator(int wire){this.wire=wire;} public int wire(){return wire;}
  public static ExerciseIndicator fromWire(int value){for(var e:values())if(e.wire==value)return e;return null;}
}
