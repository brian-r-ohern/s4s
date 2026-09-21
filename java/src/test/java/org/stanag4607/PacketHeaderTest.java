// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import static org.junit.jupiter.api.Assertions.*;
import org.junit.jupiter.api.Test;
class PacketHeaderTest {
  private static final byte[] RAW={0x31,0x31,0,0,0,127,0x55,0x53,5,0x55,0x53,0,0,(byte)129,0x54,0x65,0x73,0x74,0x20,0x44,0x61,0x74,0x61,0,0,0,0,1,0,0,0,1};
  @Test void decodesEveryFieldAndRetainsRaw(){
    var h=PacketHeader.decode(RAW); assertEquals("11",h.versionId()); assertEquals(127,h.packetSize());
    assertEquals("US",h.nationality()); assertEquals(SecurityClassification.UNCLASSIFIED,h.securityClassification().orElseThrow());
    assertEquals("US",h.securityClassificationSystem()); assertEquals(0,h.securityCode());
    assertEquals(ExerciseIndicator.EXERCISE_SIMULATED,h.exerciseIndicator().orElseThrow()); assertEquals("Test Data",h.platformId());
    assertEquals(1,h.missionId()); assertEquals(1,h.jobId()); assertArrayEquals(RAW,h.raw());
  }
  @Test void preservesUnknownEnums(){
    var raw=RAW.clone(); raw[8]=(byte)250; raw[13]=7; var h=PacketHeader.decode(raw);
    assertTrue(h.securityClassification().isEmpty()); assertEquals(250,h.securityClassificationWireValue());
    assertTrue(h.exerciseIndicator().isEmpty()); assertEquals(7,h.exerciseIndicatorWireValue());
  }
  @Test void embeddedNulPreservesFieldPosition(){
    var raw=RAW.clone();raw[15]=0;raw[16]='X';var h=PacketHeader.decode(raw);
    assertEquals("T Xt Data",h.platformId());
  }
}
