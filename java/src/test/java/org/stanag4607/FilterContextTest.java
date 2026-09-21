// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;

import static org.junit.jupiter.api.Assertions.assertEquals;
import java.time.LocalDate;
import java.util.List;
import org.junit.jupiter.api.Test;

class FilterContextTest {
  private static Packet packet(Integer day) {
    byte[] h={0x34,0x30,0,0,0,32,0x55,0x53,5,0x55,0x53,0,0,(byte)129,
      'P','L','A','T','F','O','R','M',' ',' ',0,0,0,1,0,0,0,1};
    PacketHeader header=PacketHeader.decode(h);
    if(day==null)return new Packet(header,List.of(),0,h);
    var mission=new SemanticDecoders.MissionSegment("MISSION","FLIGHT",1,"CONFIG",2026,10,day,new byte[0]);
    byte[] payload=Writer.encodeMission(mission,false,false);
    byte[] sh={1,0,0,0,(byte)(payload.length+5)};
    Segment segment=new Segment(SegmentHeader.decode(sh),payload,32,new byte[0]);
    return new Packet(header,List.of(segment),0,h);
  }

  @Test void missionDateChangesRemainLocalToTheirStreamPosition() {
    var dates=Filter.resolveReferenceDates(List.of(packet(4),packet(null),packet(5),packet(null)));
    assertEquals(List.of(LocalDate.of(2026,10,4),LocalDate.of(2026,10,4),
      LocalDate.of(2026,10,5),LocalDate.of(2026,10,5)),dates);
  }

  @Test void singleFutureMissionDateCanResolveEarlierPackets() {
    var dates=Filter.resolveReferenceDates(List.of(packet(null),packet(4)));
    assertEquals(List.of(LocalDate.of(2026,10,4),LocalDate.of(2026,10,4)),dates);
  }
}
