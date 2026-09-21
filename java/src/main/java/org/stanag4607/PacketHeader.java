// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Optional;

public final class PacketHeader {
  public static final int LEGACY_SIZE=32;
  public static final int EDITION_B_SIZE=48;
  public static final byte[] SYNC="NATO4607".getBytes(StandardCharsets.US_ASCII);
  private final String versionId; private final long packetSize; private final String nationality;
  private final int securityClassificationWireValue; private final String securityClassificationSystem;
  private final int securityCode; private final int exerciseIndicatorWireValue; private final String platformId;
  private final long missionId; private final long jobId; private final String framingFamily; private final int headerSize;
  private final Integer referenceYear, referenceMonth, referenceDay; private final Long timestampMs; private final byte[] raw;

  private PacketHeader(String versionId,long packetSize,String nationality,int classification,String system,int securityCode,int exercise,
      String platformId,long missionId,long jobId,String framingFamily,int headerSize,Integer y,Integer m,Integer d,Long ts,byte[] raw){
    this.versionId=versionId;this.packetSize=packetSize;this.nationality=nationality;this.securityClassificationWireValue=classification;
    this.securityClassificationSystem=system;this.securityCode=securityCode;this.exerciseIndicatorWireValue=exercise;this.platformId=platformId;
    this.missionId=missionId;this.jobId=jobId;this.framingFamily=framingFamily;this.headerSize=headerSize;this.referenceYear=y;this.referenceMonth=m;this.referenceDay=d;this.timestampMs=ts;this.raw=raw.clone();
  }
  public static boolean hasEditionBSync(byte[] bytes,int offset){
    if(bytes.length-offset<SYNC.length)return false; for(int i=0;i<SYNC.length;i++)if(bytes[offset+i]!=SYNC[i])return false; return true;
  }
  public static PacketHeader decode(byte[] b){
    boolean edb=hasEditionBSync(b,0); int size=edb?EDITION_B_SIZE:LEGACY_SIZE;
    if(b.length!=size)throw new IllegalArgumentException(edb?"Edition B packet header requires exactly 48 bytes":"packet header requires exactly 32 bytes");
    if(edb){long ps=u32(b,10);if(ps<48)throw new IllegalArgumentException("packet size is smaller than Edition B header");String version=text(b,8,2);String family=version.startsWith("5")?"edition-b":"sync-unknown";return new PacketHeader(version,ps,text(b,14,2),u8(b[16]),text(b,17,2),u16(b,19),u8(b[21]),text(b,22,10),u32(b,32),u32(b,36),family,48,u16(b,40),u8(b[42]),u8(b[43]),u32(b,44),b);}
    long ps=u32(b,2);if(ps<32)throw new IllegalArgumentException("packet size is smaller than header");return new PacketHeader(text(b,0,2),ps,text(b,6,2),u8(b[8]),text(b,9,2),u16(b,11),u8(b[13]),text(b,14,10),u32(b,24),u32(b,28),"legacy",32,null,null,null,null,b);
  }
  private static int u8(byte b){return Byte.toUnsignedInt(b);} private static int u16(byte[]b,int o){return(u8(b[o])<<8)|u8(b[o+1]);}
  private static long u32(byte[]b,int o){return((long)u8(b[o])<<24)|((long)u8(b[o+1])<<16)|((long)u8(b[o+2])<<8)|u8(b[o+3]);}
  private static String text(byte[]b,int o,int n){return Primitives.decodeAscii(Arrays.copyOfRange(b,o,o+n));}
  public String versionId(){return versionId;} public long packetSize(){return packetSize;} public String nationality(){return nationality;}
  public Optional<SecurityClassification> securityClassification(){return Optional.ofNullable(SecurityClassification.fromWire(securityClassificationWireValue));}
  public int securityClassificationWireValue(){return securityClassificationWireValue;} public String securityClassificationSystem(){return securityClassificationSystem;} public String securitySystem(){return securityClassificationSystem;}
  public int securityCode(){return securityCode;} public Optional<ExerciseIndicator> exerciseIndicator(){return Optional.ofNullable(ExerciseIndicator.fromWire(exerciseIndicatorWireValue));}
  public int exerciseIndicatorWireValue(){return exerciseIndicatorWireValue;} public String platformId(){return platformId;} public long missionId(){return missionId;} public long jobId(){return jobId;}
  public String framingFamily(){return framingFamily;} public int headerSize(){return headerSize;} public Integer referenceYear(){return referenceYear;} public Integer referenceMonth(){return referenceMonth;} public Integer referenceDay(){return referenceDay;} public Long timestampMs(){return timestampMs;}
  public String referenceDate(){return referenceYear==null?null:String.format("%04d-%02d-%02d",referenceYear,referenceMonth,referenceDay);} public byte[] raw(){return raw.clone();}
  @Override public boolean equals(Object o){return o instanceof PacketHeader p&&Arrays.equals(raw,p.raw);}@Override public int hashCode(){return Arrays.hashCode(raw);}
}
