// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import static org.junit.jupiter.api.Assertions.*;
import org.junit.jupiter.api.Test;
class PrimitivesTest{
 @Test void integers(){assertEquals(0x123456,Primitives.decodeUnsigned(Primitives.encodeUnsigned(0x123456,3)));assertEquals(-2,Primitives.decodeSigned(Primitives.encodeSigned(-2,3)));}
 @Test void angles(){assertEquals(16384,Primitives.encodeUnsignedBinaryAngle(90,16));assertEquals(-180.0,Primitives.decodeSignedBinaryAngle(-32768,16));}
 @Test void ascii(){assertEquals("US",Primitives.decodeAscii(Primitives.encodeAscii("US",4)));assertEquals("A B",Primitives.decodeAscii(new byte[]{'A',0,'B',' '}));}
}
