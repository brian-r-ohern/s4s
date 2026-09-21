// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import static org.junit.jupiter.api.Assertions.*;
import java.nio.file.Files;
import java.nio.file.Path;
import org.junit.jupiter.api.Test;

class DwellDecoderTest {
 @Test void decodesPrecisionTargetingProfile() throws Exception {
   byte[] bytes=Files.readAllBytes(Path.of("../test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607"));
   var packets=PacketReader.readAll(bytes); boolean first=true, found=false;
   for(var packet:packets) for(var segment:packet.segments()) {
     if(segment.header().segmentTypeWireValue()!=2) continue;
     var dwell=DwellDecoder.decode(segment.payload());
     if(first){
       assertEquals(0xff3fffff9ffe0000L,dwell.existenceMask());
       assertEquals(28802150L,dwell.dwellTimeMs());
       assertEquals(40.211052,dwell.sensorLatitudeDeg(),1e-6);
       assertEquals(4266.88,dwell.sensorAltitudeM(),1e-6);
       first=false;
     }
     if(!found&&!dwell.targetReports().isEmpty()){
       var target=dwell.targetReports().get(0);
       assertEquals(40.704068,target.latitudeDeg(),1e-6);
       assertEquals(14.12,target.lineOfSightVelocityMps(),1e-6);
       assertEquals(3L,target.truthTagEntity());
       found=true;
     }
   }
   assertTrue(found);
 }
}
