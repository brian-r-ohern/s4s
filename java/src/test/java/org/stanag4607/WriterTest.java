// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import static org.junit.jupiter.api.Assertions.*;import java.nio.file.*;import org.junit.jupiter.api.Test;
public class WriterTest{
 @Test void exactPacketAndCanonicalDwellRoundTrip()throws Exception{byte[] b=Files.readAllBytes(Path.of("../test-data/4607/Ed_2_pr_scenario_10tgts_precisionTargetingMask.4607"));var ps=PacketReader.readAll(b);assertArrayEquals(b,Writer.encodePackets(ps,true));boolean checked=false;outer:for(var p:ps)for(var s:p.segments())if(s.header().segmentTypeWireValue()==2){var d=DwellDecoder.decode(s.payload(),true,p.header().versionId(),p.header().framingFamily());assertArrayEquals(s.payload(),Writer.encodeDwell(d,p.header().versionId(),false));checked=true;break outer;}assertTrue(checked);}
 @Test void d14AltitudeUncertaintyUsesTenthMetreUnits(){var d=new DwellSegment(1L<<51,null,null,null,null,null,null,null,null,null,null,null,null,1050.0,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,null,java.util.List.of(),new byte[0]);byte[] w=Writer.encodeDwell(d,"40",false);var d2=DwellDecoder.decode(w,true,"40","legacy");assertEquals(1050.0,d2.sensorPositionUncertaintyAltitudeM());}
}
