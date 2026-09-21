// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import static org.junit.jupiter.api.Assertions.*;
import org.junit.jupiter.api.Test;
class SegmentWalkerTest {
  @Test void walksDeclaredSizesAndPreservesUnknowns(){
    byte[] body={1,0,0,0,9,'a','b','c','d',(byte)250,0,0,0,8,'x','y','z'};
    var segments=PacketReader.walkSegments(body,100);
    assertEquals(2,segments.size()); assertEquals(1,segments.get(0).header().segmentTypeWireValue());
    assertEquals(9,segments.get(0).header().segmentSize()); assertEquals(132,segments.get(0).offset());
    assertTrue(segments.get(0).header().segmentType().isPresent());
    assertTrue(segments.get(1).header().segmentType().isEmpty()); assertEquals(250,segments.get(1).header().segmentTypeWireValue());
    assertArrayEquals(body,concat(segments.get(0).raw(),segments.get(1).raw()));
  }
  @Test void rejectsBoundaryCrossing(){assertThrows(IllegalArgumentException.class,
    ()->PacketReader.walkSegments(new byte[]{1,0,0,0,10,'x'},0));}
  private static byte[] concat(byte[] a,byte[] b){byte[] r=new byte[a.length+b.length];System.arraycopy(a,0,r,0,a.length);System.arraycopy(b,0,r,a.length,b.length);return r;}
}
