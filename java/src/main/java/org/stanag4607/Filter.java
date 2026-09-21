// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.io.*;import java.nio.charset.StandardCharsets;import java.nio.file.*;import java.time.*;import java.util.*;
public final class Filter{
 static final String VERSION="1.0.0";static final double EARTH=6371008.8;
 static final class O{String in,out,platform,setPlatform,setPlan,setNat,setText,setFile,setVersion,outputFormat="stanag4607";Long mission,job,setMission,setJob;Integer setCls,syntax;Double snrMin,snrMax,rMin,rMax,radius;double[]point,ul,lr;Long start,end;boolean noEmpty;}
 static void help(){System.out.println("""
stanag4607-filter-java %s

Usage:
  java -jar stanag4607-filter-VERSION.jar [options] INPUT -o OUTPUT

Filter Target Reports/Dwells, edit metadata, and rewrite supported versions.
All active selection criteria are ANDed. Target-level filtering rebuilds
affected Dwells and updates Target Report Count, Segment Size, and Packet Size.

Selection options:
  --platform-id ID
  --mission-id ID
  --job-id ID
  --start-time ISO8601
  --end-time ISO8601
  --point LAT,LON --radius-m METERS
  --upper-left LAT,LON --lower-right LAT,LON
  --snr-min VALUE --snr-max VALUE
  --rdot-min VALUE --rdot-max VALUE
  --no-empty-dwells

Editing / output options:
  -o, --output FILE
  --output-format stanag4607|geojson
  --set-platform-id ID
  --set-mission-id ID
  --set-mission-plan TEXT
  --set-nationality XX
  --set-classification VALUE
  --set-job-id ID
  --set-version VV
  --set-security-syntax human-readable|0|1|2|3
  --set-packet-security-text TEXT
  --set-packet-security-file FILE  Read PS2 text from UTF-8 FILE (recommended for XML).
  --set-text-classification TEXT

Version policy:
  Legacy 1x/2x/3x/4x -> Edition B 5x is supported.
  Edition B -> legacy uses the separate conservative C++ down-converter.

General:
  --version
  -h, --help

Examples:
  java -jar stanag4607-filter-VERSION.jar input.4607 -o out.4607 --snr-min 12 --no-empty-dwells
  java -jar stanag4607-filter-VERSION.jar input.4607 -o edb.4607 --set-version 50
  java -jar stanag4607-filter-VERSION.jar input.4607 -o interval.geojson --output-format geojson --start-time 2026-08-20T12:00:00Z --end-time 2026-08-20T12:15:00Z

Exit status:
  0  success
  2  command-line, filtering, conversion, or write error
""".formatted(VERSION).replace("VERSION",VERSION));}
 static O args(String[]a){
  O o=new O();
  for(int i=0;i<a.length;i++){
   String x=a[i];
   if(x.startsWith("--point=")){o.point=ll(x.substring(8));continue;}
   if(x.startsWith("--upper-left=")){o.ul=ll(x.substring(13));continue;}
   if(x.startsWith("--lower-right=")){o.lr=ll(x.substring(14));continue;}
   switch(x){
    case"--version"->{System.out.println("stanag4607-filter-java "+VERSION);System.exit(0);}
    case"--help","-h"->{help();System.exit(0);}
    case"-o","--output"->o.out=a[++i];
    case"--output-format"->o.outputFormat=a[++i];
    case"--platform-id"->o.platform=a[++i];
    case"--mission-id"->o.mission=Long.valueOf(a[++i]);
    case"--job-id"->o.job=Long.valueOf(a[++i]);
    case"--set-platform-id"->o.setPlatform=a[++i];
    case"--set-mission-id"->o.setMission=Long.valueOf(a[++i]);
    case"--set-job-id"->o.setJob=Long.valueOf(a[++i]);
    case"--set-mission-plan"->o.setPlan=a[++i];
    case"--set-nationality"->o.setNat=a[++i];
    case"--set-classification"->o.setCls=cls(a[++i]);
    case"--set-version"->o.setVersion=a[++i];
    case"--set-packet-security-text","--set-text-classification"->o.setText=a[++i];
    case"--set-packet-security-file"->o.setFile=a[++i];
    case"--set-security-syntax"->{String z=a[++i];o.syntax=switch(z){case"human-readable"->-1;case"stanag4774","stanag-4774"->0;case"ism.xml"->1;case"us-human-readable"->2;case"nation-human-readable"->3;default->{try{yield Integer.valueOf(z);}catch(NumberFormatException e){throw new IllegalArgumentException("invalid value for --set-security-syntax: "+z);}}};}
    case"--snr-min"->o.snrMin=Double.valueOf(a[++i]);
    case"--snr-max"->o.snrMax=Double.valueOf(a[++i]);
    case"--rdot-min"->o.rMin=Double.valueOf(a[++i]);
    case"--rdot-max"->o.rMax=Double.valueOf(a[++i]);
    case"--point"->o.point=ll(a[++i]);
    case"--radius-m"->o.radius=Double.valueOf(a[++i]);
    case"--upper-left"->o.ul=ll(a[++i]);
    case"--lower-right"->o.lr=ll(a[++i]);
    case"--start-time"->o.start=Instant.parse(norm(a[++i])).toEpochMilli();
    case"--end-time"->o.end=Instant.parse(norm(a[++i])).toEpochMilli();
    case"--no-empty-dwells"->o.noEmpty=true;
    default->{if(x.startsWith("-"))throw new IllegalArgumentException("unknown option: "+x+"; try --help");if(o.in==null)o.in=x;else throw new IllegalArgumentException("only one input file is supported");}
   }
  }
  if(o.in==null)throw new IllegalArgumentException("no input file specified; try --help");
  if(o.out==null)throw new IllegalArgumentException("output is required (-o/--output); try --help");
  if(!o.outputFormat.equals("stanag4607")&&!o.outputFormat.equals("geojson"))throw new IllegalArgumentException("--output-format must be stanag4607 or geojson");
  if((o.point==null)!=(o.radius==null))throw new IllegalArgumentException("--point and --radius-m must be used together");
  if((o.ul==null)!=(o.lr==null))throw new IllegalArgumentException("--upper-left and --lower-right must be used together");
  if(o.setFile!=null&&o.setText!=null)throw new IllegalArgumentException("--set-packet-security-file is mutually exclusive with inline Packet Security text options");
  if(o.setFile!=null){try{byte[] raw=Files.readAllBytes(Path.of(o.setFile));if(raw.length==0)throw new IllegalArgumentException("Packet Security file is empty: "+o.setFile);o.setText=new String(raw,StandardCharsets.UTF_8);if(!Arrays.equals(raw,o.setText.getBytes(StandardCharsets.UTF_8)))throw new IllegalArgumentException("Packet Security file is not valid UTF-8: "+o.setFile);}catch(IOException e){throw new IllegalArgumentException("cannot read Packet Security file: "+o.setFile+": "+e.getMessage());}}
  return o;
 }
 static String norm(String s){return s.endsWith("Z")?s:(s.matches(".*[+-]\\d\\d:\\d\\d$")?s:s+"Z");}static double[]ll(String s){String[]p=s.split(",");if(p.length!=2)throw new IllegalArgumentException("coordinate must be LAT,LON");return new double[]{Double.parseDouble(p[0]),Double.parseDouble(p[1])};}static int cls(String s){return switch(s.toUpperCase()){case"TOP_SECRET","TOP-SECRET"->1;case"SECRET"->2;case"CONFIDENTIAL"->3;case"RESTRICTED"->4;case"UNCLASSIFIED"->5;default->Integer.parseInt(s);};}
 static double hav(double[]a,double[]b){double p1=Math.toRadians(a[0]),p2=Math.toRadians(b[0]),dp=p2-p1,dl=Math.toRadians(b[1]-a[1]);double h=Math.sin(dp/2)*Math.sin(dp/2)+Math.cos(p1)*Math.cos(p2)*Math.sin(dl/2)*Math.sin(dl/2);return 2*EARTH*Math.asin(Math.min(1,Math.sqrt(h)));}static boolean box(double[]p,double[]u,double[]l){double n=Math.max(u[0],l[0]),s=Math.min(u[0],l[0]);if(p[0]<s||p[0]>n)return false;double w=u[1],e=l[1];return w<=e?p[1]>=w&&p[1]<=e:p[1]>=w||p[1]<=e;}
 static double[]pos(TargetReport t,DwellSegment d){if(t.latitudeDeg()!=null&&t.longitudeDeg()!=null)return new double[]{t.latitudeDeg(),t.longitudeDeg()};if(t.deltaLatitude()!=null&&t.deltaLongitude()!=null&&d.latitudeScaleDeg()!=null&&d.longitudeScaleDeg()!=null&&d.dwellAreaCenterLatitudeDeg()!=null&&d.dwellAreaCenterLongitudeDeg()!=null)return new double[]{d.dwellAreaCenterLatitudeDeg()+t.deltaLatitude()*d.latitudeScaleDeg(),d.dwellAreaCenterLongitudeDeg()+t.deltaLongitude()*d.longitudeScaleDeg()};return null;}static boolean target(TargetReport t,DwellSegment d,O o){if(o.snrMin!=null&&(t.snrDb()==null||t.snrDb()<o.snrMin))return false;if(o.snrMax!=null&&(t.snrDb()==null||t.snrDb()>o.snrMax))return false;if(o.rMin!=null&&(t.lineOfSightVelocityMps()==null||t.lineOfSightVelocityMps()<o.rMin))return false;if(o.rMax!=null&&(t.lineOfSightVelocityMps()==null||t.lineOfSightVelocityMps()>o.rMax))return false;if(o.point!=null||o.ul!=null){double[]p=pos(t,d);if(p==null)return false;if(o.point!=null&&hav(o.point,p)>o.radius)return false;if(o.ul!=null&&!box(p,o.ul,o.lr))return false;}return true;}
 static DwellSegment withTargets(DwellSegment d,List<TargetReport>r){return new DwellSegment(d.existenceMask(),d.revisitIndex(),d.dwellIndex(),d.lastDwellOfRevisit(),r.size(),d.dwellTimeMs(),d.sensorLatitudeDeg(),d.sensorLongitudeDeg(),d.sensorAltitudeM(),d.latitudeScaleDeg(),d.longitudeScaleDeg(),d.sensorPositionUncertaintyAlongTrackM(),d.sensorPositionUncertaintyCrossTrackM(),d.sensorPositionUncertaintyAltitudeM(),d.sensorTrackDeg(),d.sensorSpeedMps(),d.sensorVerticalVelocityMps(),d.sensorTrackUncertaintyDeg(),d.sensorSpeedUncertaintyMps(),d.sensorVerticalVelocityUncertaintyMps(),d.platformHeadingDeg(),d.platformPitchDeg(),d.platformRollDeg(),d.dwellAreaCenterLatitudeDeg(),d.dwellAreaCenterLongitudeDeg(),d.dwellAreaRangeHalfExtentKm(),d.dwellAreaAngleHalfExtentDeg(),d.sensorOrientationHeadingDeg(),d.sensorOrientationPitchDeg(),d.sensorOrientationRollDeg(),d.minimumDetectableVelocityMps(),r,new byte[0]);}
 static byte[]seg(int t,byte[]b){var o=new ByteArrayOutputStream();o.writeBytes(Writer.encodeSegmentHeader(t,b.length+5));o.writeBytes(b);return o.toByteArray();}static void put(byte[]b,int off,long v,int n){for(int i=n-1;i>=0;i--)b[off++]=(byte)(v>>(8*i));}static void ascii(byte[]b,int off,int n,String s){Arrays.fill(b,off,off+n,(byte)' ');byte[]x=s.getBytes(StandardCharsets.US_ASCII);System.arraycopy(x,0,b,off,Math.min(n,x.length));}
 static byte[] header(PacketHeader h,String version,long size,O o,LocalDate ref,long ts){boolean eb=version.startsWith("5");byte[]b=new byte[eb?48:32];int q=0;if(eb){System.arraycopy(PacketHeader.SYNC,0,b,0,8);q=8;}ascii(b,q,2,version);put(b,q+2,size,4);ascii(b,q+6,2,o.setNat!=null?o.setNat:h.nationality());b[q+8]=(byte)(o.setCls!=null?o.setCls:h.securityClassificationWireValue());ascii(b,q+9,2,h.securityClassificationSystem());put(b,q+11,h.securityCode()|(o.setText!=null?0x8000:0),2);b[q+13]=(byte)h.exerciseIndicatorWireValue();ascii(b,q+14,10,o.setPlatform!=null?o.setPlatform:h.platformId());put(b,q+24,o.setMission!=null?o.setMission:h.missionId(),4);put(b,q+28,o.setJob!=null?o.setJob:h.jobId(),4);if(eb){if(!h.framingFamily().equals("edition-b"))ts=derivedTimes.getOrDefault(h,ts);put(b,40,ref.getYear(),2);b[42]=(byte)ref.getMonthValue();b[43]=(byte)ref.getDayOfMonth();put(b,44,ts,4);}return b;}
 static final IdentityHashMap<PacketHeader,Long> derivedTimes=new IdentityHashMap<>();
 static String missionKey(Packet p){return p.header().platformId()+"\0"+p.header().missionId();}
 static LocalDate packetMissionDate(Packet p){
  LocalDate result=null;
  for(Segment s:p.segments())if(s.header().segmentTypeWireValue()==1)try{result=missionDate(s.payload());}catch(Exception ignored){}
  return result;
 }
 static List<LocalDate> resolveReferenceDates(List<Packet> packets){
  Map<String,Set<LocalDate>> known=new HashMap<>();
  for(Packet p:packets)if(p.header().framingFamily().equals("legacy")){LocalDate d=packetMissionDate(p);if(d!=null)known.computeIfAbsent(missionKey(p),k->new LinkedHashSet<>()).add(d);}
  List<LocalDate> result=new ArrayList<>(Collections.nCopies(packets.size(),null));Map<String,LocalDate> active=new HashMap<>();
  for(int i=0;i<packets.size();i++){Packet p=packets.get(i);if(p.header().framingFamily().equals("edition-b")){try{result.set(i,LocalDate.of(p.header().referenceYear(),p.header().referenceMonth(),p.header().referenceDay()));}catch(Exception ignored){}continue;}LocalDate d=packetMissionDate(p);if(d!=null)active.put(missionKey(p),d);result.set(i,active.get(missionKey(p)));}
  for(int i=0;i<packets.size();i++)if(result.get(i)==null){Packet p=packets.get(i);Set<LocalDate> candidates=known.get(missionKey(p));if(candidates!=null&&candidates.size()==1)result.set(i,candidates.iterator().next());}
  return result;
 }
 static void prepareDerivedTimes(List<Packet> packets,List<LocalDate> dates){
  derivedTimes.clear();record Anchor(int index,long time){}Map<String,List<Anchor>> anchors=new HashMap<>();
  for(int i=0;i<packets.size();i++){Packet p=packets.get(i);if(!p.header().framingFamily().equals("legacy"))continue;Long value=null;for(Segment s:p.segments())try{Long candidate=null;int type=s.header().segmentTypeWireValue();if(type==2)candidate=DwellDecoder.decode(s.payload(),false,p.header().versionId(),p.header().framingFamily()).dwellTimeMs();else if(type==10)candidate=SemanticDecoders.decodeTestStatus(s.payload(),false,false).dwellTimeMs();else if(type==13)candidate=SemanticDecoders.decodePlatformLocation(s.payload(),false,false).locationTimeMs();if(candidate!=null&&(value==null||candidate<value))value=candidate;}catch(Exception ignored){}if(value!=null){derivedTimes.put(p.header(),value);String key=p.header().platformId()+"\0"+p.header().missionId()+"\0"+p.header().jobId()+"\0"+dates.get(i);anchors.computeIfAbsent(key,k->new ArrayList<>()).add(new Anchor(i,value));}}
  for(int i=0;i<packets.size();i++){Packet p=packets.get(i);if(!p.header().framingFamily().equals("legacy")||derivedTimes.containsKey(p.header()))continue;String key=p.header().platformId()+"\0"+p.header().missionId()+"\0"+p.header().jobId()+"\0"+dates.get(i);List<Anchor> candidates=anchors.get(key);if(candidates==null)continue;Anchor best=null;for(Anchor a:candidates)if(best==null||Math.abs(a.index()-i)<Math.abs(best.index()-i)||Math.abs(a.index()-i)==Math.abs(best.index()-i)&&a.index()<best.index())best=a;if(best!=null)derivedTimes.put(p.header(),best.time());}
 }
 static LocalDate missionDate(byte[]p){var m=SemanticDecoders.decodeMission(p,false,false);return LocalDate.of(m.referenceYear(),m.referenceMonth(),m.referenceDay());}
 static byte[] ju(long v,int n,String field){try{return Primitives.encodeUnsigned(v,n);}catch(ArithmeticException e){long max=n>=8?Long.MAX_VALUE:(1L<<(n*8))-1;throw new ArithmeticException("job_definition."+field+" value="+v+" out of range for U"+(n*8)+" (0.."+max+")");}}
 static byte[] js(long v,int n,String field){try{return Primitives.encodeSigned(v,n);}catch(ArithmeticException e){int bits=n*8;long lo=n>=8?Long.MIN_VALUE:-(1L<<(bits-1)),hi=n>=8?Long.MAX_VALUE:(1L<<(bits-1))-1;throw new ArithmeticException("job_definition."+field+" value="+v+" out of range for I"+bits+" ("+lo+".."+hi+")");}}
 static byte[] jobB(SemanticDecoders.JobDefinitionSegment j){
  var o=new ByteArrayOutputStream();long mask=0xfffffff0L;o.writeBytes(ju(mask,4,"existence_mask"));o.writeBytes(ju(j.jobId()==null?0:j.jobId(),4,"job_id"));o.writeBytes(ju(j.sensorType()==null?0:j.sensorType(),1,"sensor_type"));o.writeBytes(Primitives.encodeAscii(j.sensorModel()==null?"":j.sensorModel(),6));o.writeBytes(ju(j.targetFilteringFlag()==null?0:j.targetFilteringFlag(),1,"target_filtering_flag"));o.writeBytes(ju(j.priority()==null?0:j.priority(),1,"priority"));
  List<SemanticDecoders.Point>pts=new ArrayList<>(j.boundingArea());while(pts.size()<4)pts.add(new SemanticDecoders.Point(0,0));for(int i=0;i<4;i++){var p=pts.get(i);o.writeBytes(js(Primitives.encodeSignedBinaryAngle(p.latitudeDeg()*2,32),4,"bounding_area["+i+"].latitude"));o.writeBytes(ju(Primitives.encodeUnsignedBinaryAngle((p.longitudeDeg()%360+360)%360,32),4,"bounding_area["+i+"].longitude"));}
  o.writeBytes(ju(j.radarMode()==null?0:j.radarMode(),1,"radar_mode"));o.writeBytes(ju(j.nominalRevisitIntervalDs()==null?0:j.nominalRevisitIntervalDs(),2,"nominal_revisit_interval_ds"));
  Double[]ds={j.positionUncertaintyAlongTrackM(),j.positionUncertaintyCrossTrackM(),j.positionUncertaintyAltitudeM()};String[]dn={"position_uncertainty_along_track_m","position_uncertainty_cross_track_m","position_uncertainty_altitude_m"};for(int i=0;i<3;i++)o.writeBytes(ju(Math.round((ds[i]==null?0:ds[i])*10),2,dn[i]));
  o.writeBytes(ju(j.trackHeadingUncertaintyDeg()==null?0:j.trackHeadingUncertaintyDeg(),1,"track_heading_uncertainty_deg"));o.writeBytes(ju(Math.round((j.sensorSpeedUncertaintyMps()==null?0:j.sensorSpeedUncertaintyMps())*1000),2,"sensor_speed_uncertainty_mps"));o.writeBytes(ju(Math.round((j.slantRangeStddevM()==null?0:j.slantRangeStddevM())*100),2,"slant_range_stddev_m"));o.writeBytes(ju(Primitives.encodeUnsignedBinaryAngle(j.crossRangeStddevDeg()==null?0:j.crossRangeStddevDeg(),16),2,"cross_range_stddev_deg"));o.writeBytes(ju(Math.round((j.targetVelocityLosStddevMps()==null?0:j.targetVelocityLosStddevMps())*100),2,"target_velocity_los_stddev_mps"));o.writeBytes(ju(Math.round((j.minimumDetectableVelocityMps()==null?0:j.minimumDetectableVelocityMps())*10),1,"minimum_detectable_velocity_mps"));o.writeBytes(ju(j.detectionProbabilityPct()==null?0:j.detectionProbabilityPct(),1,"detection_probability_pct"));o.writeBytes(ju(j.falseAlarmDensityDb()==null?0:j.falseAlarmDensityDb(),1,"false_alarm_density_db"));o.writeBytes(ju(j.terrainElevationModel()==null?0:j.terrainElevationModel(),1,"terrain_elevation_model"));o.writeBytes(ju(j.geoidModel()==null?0:j.geoidModel(),1,"geoid_model"));return o.toByteArray();
 }
 public static void main(String[]aa){try{O o=args(aa);byte[]input=Files.readAllBytes(Path.of(o.in));List<Packet>ps=PacketReader.readAll(input);List<LocalDate>dates=resolveReferenceDates(ps);
 prepareDerivedTimes(ps,dates);
 var output=new ByteArrayOutputStream();long din=0,dout=0,tin=0,tout=0,pout=0,dropped=0;for(int pi=0;pi<ps.size();pi++){Packet p=ps.get(pi);long dout0=dout,tout0=tout;try{if(o.platform!=null&&!p.header().platformId().equals(o.platform))continue;if(o.mission!=null&&p.header().missionId()!=o.mission)continue;if(o.job!=null&&p.header().jobId()!=o.job)continue;String tv=o.setVersion==null?p.header().versionId():o.setVersion;boolean sb=p.header().framingFamily().equals("edition-b"),tb=tv.startsWith("5"),up=!sb&&tb;if(sb&&!tb)throw new IllegalArgumentException("Edition B down-conversion is not performed by this filter; use stanag4607-downconvert for conservative V40 conversion");LocalDate ref=tb?(sb?LocalDate.of(p.header().referenceYear(),p.header().referenceMonth(),p.header().referenceDay()):dates.get(pi)):null;if(up&&ref==null)throw new IllegalArgumentException("legacy->Edition B requires a known Mission reference date");long pts=sb&&p.header().timestampMs()!=null?p.header().timestampMs():0;List<byte[]>ss=new ArrayList<>();boolean had=false,kept=false;for(Segment s:p.segments()){int st=s.header().segmentTypeWireValue(),mt=up?(st==10?7:st==12?8:st==13?9:st):st;if(st==2){had=true;DwellSegment d=DwellDecoder.decode(s.payload(),false,p.header().versionId(),p.header().framingFamily());din++;tin+=d.targetReports().size();if(up&&d.dwellTimeMs()!=null)pts=d.dwellTimeMs();if(o.start!=null||o.end!=null){LocalDate rd=dates.get(pi);if(rd==null||d.dwellTimeMs()==null)continue;long t=rd.atStartOfDay(ZoneOffset.UTC).toInstant().toEpochMilli()+d.dwellTimeMs();if(o.start!=null&&t<o.start)continue;if(o.end!=null&&t>o.end)continue;}List<TargetReport>rr=new ArrayList<>();for(TargetReport t:d.targetReports())if(target(t,d,o))rr.add(t);if(o.noEmpty&&rr.isEmpty())continue;DwellSegment nd=withTargets(d,rr);ss.add(seg(2,Writer.encodeDwell(nd,tv,false)));dout++;tout+=rr.size();kept=true;}else if(st==1){var m=SemanticDecoders.decodeMission(s.payload(),false,false);if(o.setPlan!=null)m=new SemanticDecoders.MissionSegment(o.setPlan,m.flightPlan(),m.platformType(),m.platformConfiguration(),m.referenceYear(),m.referenceMonth(),m.referenceDay(),new byte[0]);ss.add(seg(1,Writer.encodeMission(m,up,false)));}else if(st==5&&up){var j=SemanticDecoders.decodeJobDefinition(s.payload(),false,false);if(o.setJob!=null)j=new SemanticDecoders.JobDefinitionSegment(j.existenceMask(),o.setJob,j.sensorType(),j.sensorModel(),j.targetFilteringFlag(),j.priority(),j.boundingArea(),j.radarMode(),j.nominalRevisitIntervalDs(),j.positionUncertaintyAlongTrackM(),j.positionUncertaintyCrossTrackM(),j.positionUncertaintyAltitudeM(),j.trackHeadingUncertaintyDeg(),j.sensorSpeedUncertaintyMps(),j.slantRangeStddevM(),j.crossRangeStddevDeg(),j.targetVelocityLosStddevMps(),j.minimumDetectableVelocityMps(),j.detectionProbabilityPct(),j.falseAlarmDensityDb(),j.terrainElevationModel(),j.geoidModel(),new byte[0]);ss.add(seg(5,jobB(j)));}else if(st==6){var f=SemanticDecoders.decodeFreeText(s.payload(),false);ss.add(seg(6,Writer.encodeFreeText(f,false)));}else if(st==3&&up)throw new IllegalArgumentException("legacy HRR type 3 up-conversion is not yet enabled; preserve/evaluate separately");else{byte[]b=s.payload().clone();if(st==5&&o.setJob!=null&&b.length>=4)put(b,0,o.setJob,4);ss.add(seg(mt,b));}}if(had&&!kept&&(o.start!=null||o.end!=null||o.snrMin!=null||o.snrMax!=null||o.rMin!=null||o.rMax!=null||o.point!=null||o.ul!=null||o.noEmpty))continue;if(o.setText!=null){if(!tb)throw new IllegalArgumentException("Packet Security text requires Edition B output");int sy=o.syntax==null||o.syntax<0?(p.header().securityClassificationSystem().equals("US")?2:3):o.syntax;byte[]tx=o.setText.getBytes(StandardCharsets.UTF_8);if(tx.length<1||tx.length>2048)throw new IllegalArgumentException("Packet Security text must be 1..2048 UTF-8 bytes");byte[]b=new byte[tx.length+1];b[0]=(byte)sy;System.arraycopy(tx,0,b,1,tx.length);ss.add(seg(103,b));}long size=tb?48:32;for(byte[]b:ss)size+=b.length;output.writeBytes(header(p.header(),tv,size,o,ref,pts));for(byte[]b:ss)output.writeBytes(b);pout++;}catch(ArithmeticException e){dout=dout0;tout=tout0;dropped++;System.err.printf("warning: dropped packet index=%d offset=%d platform=%s mission=%d job=%d reason=%s%n",pi,p.offset(),p.header().platformId(),p.header().missionId(),p.header().jobId(),e.getMessage());continue;}}GeoJson.Result gj=null;if(o.outputFormat.equals("geojson")){gj=GeoJson.fromPackets(PacketReader.readAll(output.toByteArray()),o.in,o.start,o.end);Files.writeString(Path.of(o.out),gj.json(),StandardCharsets.UTF_8);}else Files.write(Path.of(o.out),output.toByteArray());System.out.printf("Input packets: %d%nOutput packets: %d%nInput dwells: %d%nOutput dwells: %d%nInput target reports: %d%nOutput target reports: %d%nDropped packets (range errors): %d%n",ps.size(),pout,din,dout,tin,tout,dropped);if(gj!=null){var s=gj.stats();System.out.printf("GeoJSON jobs: %d%nGeoJSON NAV tracks: %d%nGeoJSON NAV points: %d%nGeoJSON dwells: %d%nGeoJSON detections: %d%nGeoJSON omitted (missing geometry): %d%n",s.jobs(),s.navTracks(),s.navPoints(),s.dwells(),s.detections(),s.omittedMissingGeometry());}}catch(Exception e){System.err.println("stanag4607-filter-java "+VERSION);System.err.println("error: "+e.getMessage());System.exit(2);}}
}
