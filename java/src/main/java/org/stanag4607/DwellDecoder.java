// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.util.ArrayList;
import java.util.Arrays;

public final class DwellDecoder {
  private DwellDecoder(){}
  private static final class Cursor {
    final byte[] data; int pos;
    Cursor(byte[] data){this.data=data;}
    byte[] take(int n){if(pos+n>data.length)throw new IllegalArgumentException("truncated Dwell Segment field");byte[] out=Arrays.copyOfRange(data,pos,pos+n);pos+=n;return out;}
    long u(int n){return Primitives.decodeUnsigned(take(n));}
    long s(int n){return Primitives.decodeSigned(take(n));}
  }
  private static boolean p(long m,int b){return Primitives.getBit(m,b);}
  private static double sa32(long r){return Primitives.decodeSignedBinaryAngle(r,32)/2.0;}
  private static double sa16(long r){return Primitives.decodeSignedBinaryAngle(r,16)/2.0;}
  private static double ba32(long r){return Primitives.decodeUnsignedBinaryAngle(r,32);}
  private static double ba16(long r){return Primitives.decodeUnsignedBinaryAngle(r,16);}
  public static DwellSegment decode(byte[] payload){return decode(payload,true,"","legacy");}
  public static DwellSegment decode(byte[] payload,boolean strict){return decode(payload,strict,"","legacy");}
  public static DwellSegment decode(byte[] payload,boolean strict,String versionId,String framingFamily){
    boolean editionB=(!versionId.isEmpty()&&versionId.charAt(0)=='5')||(versionId.isEmpty()&&framingFamily.equals("edition-b"));
    if(payload.length<8)throw new IllegalArgumentException("Dwell Segment requires an eight-byte existence mask");
    var c=new Cursor(payload); long m=c.u(8);
    if(strict&&(m&0xffffL)!=0)throw new IllegalArgumentException("Dwell existence-mask spare bits must be zero");
    Integer revisit=p(m,63)?(int)c.u(2):null, dwell=p(m,62)?(int)c.u(2):null;
    Boolean last=null;if(p(m,61)){long v=c.u(1);if(strict&&v>1)throw new IllegalArgumentException("invalid last-dwell flag");last=v!=0;}
    Integer count=p(m,60)?(int)c.u(2):null; Long time=p(m,59)?c.u(4):null;
    Double slat=p(m,58)?sa32(c.s(4)):null, slon=p(m,57)?ba32(c.u(4)):null, salt=p(m,56)?c.s(4)/100.0:null;
    Double latScale=p(m,55)?sa32(c.s(4)):null, lonScale=p(m,54)?ba32(c.u(4)):null;
    Double ua=p(m,53)?c.u(4)/100.0:null, ux=p(m,52)?c.u(4)/100.0:null, uz=p(m,51)?c.u(2)/10.0:null;
    Double track=p(m,50)?ba16(c.u(2)):null, speed=p(m,49)?c.u(4)/1000.0:null, vv=p(m,48)?c.s(1)/10.0:null;
    Integer tu=p(m,47)?(int)c.u(1):null; Double su=p(m,46)?c.u(2)/1000.0:null, vu=p(m,45)?c.u(2)/100.0:null;
    Double ph=p(m,44)?ba16(c.u(2)):null, pp=p(m,43)?sa16(c.s(2)):null, pr=p(m,42)?sa16(c.s(2)):null;
    Double clat=p(m,41)?sa32(c.s(4)):null, clon=p(m,40)?ba32(c.u(4)):null, range=p(m,39)?c.u(2)/128.0:null;
    Double angle=p(m,38)?ba16(c.u(2)):null, sh=p(m,37)?ba16(c.u(2)):null, sp=p(m,36)?sa16(c.s(2)):null, sr=p(m,35)?sa16(c.s(2)):null, mdv=p(m,34)?c.u(1)/10.0:null;
    var targets=new ArrayList<TargetReport>();
    int targetCount=count==null?0:count;
    for(int i=0;i<targetCount;i++){
      int start=c.pos;
      Integer idx=p(m,33)?(int)c.u(2):null; Double lat=p(m,32)?sa32(c.s(4)):null, lon=p(m,31)?ba32(c.u(4)):null;
      Short dlat=p(m,30)?(short)c.s(2):null, dlon=p(m,29)?(short)c.s(2):null; Double h=p(m,28)?(editionB?c.s(4)/100.0:(double)c.s(2)):null;
      Double los=p(m,27)?c.s(2)/100.0:null, wrap=p(m,26)?c.u(2)/100.0:null; Double snr=p(m,25)?(editionB?c.s(2)/100.0:(double)c.s(1)):null;
      Integer cls=p(m,24)?(int)c.u(1):null, prob=p(m,23)?(int)c.u(1):null;
      Double ru=p(m,22)?c.u(2)/100.0:null, xu=p(m,21)?c.u(2)/10.0:null; Integer hu=p(m,20)?(int)c.u(1):null;
      Double rvu=p(m,19)?c.u(2)/100.0:null; Integer app=p(m,18)?(int)c.u(1):null; Long ent=p(m,17)?c.u(4):null; Double rcs=p(m,16)?(editionB?c.s(2)/100.0:c.s(1)/2.0):null;
      if(lat==null&&dlat!=null&&latScale!=null&&clat!=null)lat=clat+dlat*latScale;
      if(lon==null&&dlon!=null&&lonScale!=null&&clon!=null){lon=(clon+dlon*lonScale)%360.0;if(lon<0)lon+=360.0;}
      targets.add(new TargetReport(idx,lat,lon,dlat,dlon,h,los,wrap,snr,cls,prob,ru,xu,hu,rvu,app,ent,rcs,Arrays.copyOfRange(payload,start,c.pos)));
    }
    if(strict&&c.pos!=payload.length)throw new IllegalArgumentException("unconsumed Dwell Segment payload bytes");
    return new DwellSegment(m,revisit,dwell,last,count,time,slat,slon,salt,latScale,lonScale,ua,ux,uz,track,speed,vv,tu,su,vu,ph,pp,pr,clat,clon,range,angle,sh,sp,sr,mdv,targets,payload);
  }
}
