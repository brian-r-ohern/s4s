// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.util.Arrays;
import java.util.Optional;
public final class SegmentHeader {
  public static final int SIZE=5;
  private final int segmentTypeWireValue;
  private final long segmentSize;
  private final byte[] raw;
  private SegmentHeader(int type,long size,byte[] raw){this.segmentTypeWireValue=type;this.segmentSize=size;this.raw=raw.clone();}
  public static SegmentHeader decode(byte[] bytes){
    if(bytes.length!=SIZE)throw new IllegalArgumentException("segment header requires exactly 5 bytes");
    long size=((long)Byte.toUnsignedInt(bytes[1])<<24)|((long)Byte.toUnsignedInt(bytes[2])<<16)|
      ((long)Byte.toUnsignedInt(bytes[3])<<8)|Byte.toUnsignedInt(bytes[4]);
    if(size<SIZE)throw new IllegalArgumentException("segment size is smaller than header");
    return new SegmentHeader(Byte.toUnsignedInt(bytes[0]),size,bytes);
  }
  public Optional<SegmentType> segmentType(){return Optional.ofNullable(SegmentType.fromWire(segmentTypeWireValue));}
  public int segmentTypeWireValue(){return segmentTypeWireValue;}
  public long segmentSize(){return segmentSize;}
  public byte[] raw(){return raw.clone();}
  @Override public boolean equals(Object o){return o instanceof SegmentHeader h&&Arrays.equals(raw,h.raw);}
  @Override public int hashCode(){return Arrays.hashCode(raw);}
}
