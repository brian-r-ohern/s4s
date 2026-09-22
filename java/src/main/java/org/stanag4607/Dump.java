// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;

import java.io.IOException;
import java.io.FileNotFoundException;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.RecordComponent;
import java.nio.file.Files;
import java.nio.file.NoSuchFileException;
import java.nio.file.AccessDeniedException;
import java.math.BigInteger;
import java.nio.file.Path;
import java.nio.file.DirectoryStream;
import java.util.Collections;
import java.time.LocalDate;
import java.time.ZoneOffset;
import java.time.format.DateTimeFormatter;
import java.util.Locale;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

public final class Dump {
  public static final String TOOLKIT_VERSION = "1.0.1";
  private Dump() {}

  private static String segmentName(PacketHeader header,int type) { return PacketReader.segmentTypeName(header.versionId(),type,header.framingFamily()); }

  private static boolean supportsDwellSemantics(PacketHeader header) {
    String version = header.versionId();
    if (header.framingFamily().equals("edition-b")) return version.length() == 2 && version.charAt(0) == '5';
    return header.framingFamily().equals("legacy") && version.matches("[1-4][0-9]");
  }

  private static String snakeCase(String value) {
    var out = new StringBuilder();
    for (int i = 0; i < value.length(); i++) {
      char ch = value.charAt(i);
      if (Character.isUpperCase(ch)) out.append('_').append(Character.toLowerCase(ch));
      else out.append(ch);
    }
    return out.toString();
  }

  private static Object normalize(Object value) {
    if (value == null || value instanceof String || value instanceof Number || value instanceof Boolean) return value;
    if (value instanceof byte[]) return null;
    if (value instanceof List<?> list) {
      var out = new ArrayList<>();
      for (var item : list) out.add(normalize(item));
      return out;
    }
    if (value instanceof Map<?, ?> map) {
      var out = new LinkedHashMap<String, Object>();
      for (var entry : map.entrySet()) out.put(String.valueOf(entry.getKey()), normalize(entry.getValue()));
      return out;
    }
    if (value.getClass().isRecord()) {
      var out = new LinkedHashMap<String, Object>();
      for (RecordComponent component : value.getClass().getRecordComponents()) {
        if (component.getName().equals("raw")) continue;
        try {
          Object componentValue = component.getAccessor().invoke(value);
          if (component.getName().equals("existenceMask") && componentValue instanceof Long mask) {
            out.put("existence_mask", new BigInteger(Long.toUnsignedString(mask)));
          } else {
            out.put(snakeCase(component.getName()), normalize(componentValue));
          }
        } catch (IllegalAccessException | InvocationTargetException error) {
          throw new IllegalStateException(error);
        }
      }
      return out;
    }
    throw new IllegalArgumentException("cannot serialize " + value.getClass());
  }

  private static String escape(String value) {
    var out = new StringBuilder();
    for (int i = 0; i < value.length(); i++) {
      char ch = value.charAt(i);
      switch (ch) {
        case '"' -> out.append("\\\"");
        case '\\' -> out.append("\\\\");
        case '\b' -> out.append("\\b");
        case '\f' -> out.append("\\f");
        case '\n' -> out.append("\\n");
        case '\r' -> out.append("\\r");
        case '\t' -> out.append("\\t");
        default -> {
          if (ch < 0x20) out.append(String.format("\\u%04x", (int) ch));
          else out.append(ch);
        }
      }
    }
    return out.toString();
  }

  private static void writeJson(StringBuilder out, Object value) {
    if (value == null) out.append("null");
    else if (value instanceof String text) out.append('"').append(escape(text)).append('"');
    else if (value instanceof Boolean || value instanceof Number) out.append(value);
    else if (value instanceof List<?> list) {
      out.append('[');
      for (int i = 0; i < list.size(); i++) { if (i > 0) out.append(','); writeJson(out, list.get(i)); }
      out.append(']');
    } else if (value instanceof Map<?, ?> map) {
      out.append('{');
      boolean first = true;
      for (var entry : map.entrySet()) {
        if (!first) out.append(','); first = false;
        out.append('"').append(escape(String.valueOf(entry.getKey()))).append("\":");
        writeJson(out, entry.getValue());
      }
      out.append('}');
    } else writeJson(out, normalize(value));
  }


  private static LocalDate legacyMissionDate(byte[] payload) {
    if (payload.length < 39) return null;
    int year = (Byte.toUnsignedInt(payload[35]) << 8) | Byte.toUnsignedInt(payload[36]);
    int month = Byte.toUnsignedInt(payload[37]);
    int day = Byte.toUnsignedInt(payload[38]);
    try { return LocalDate.of(year, month, day); } catch (RuntimeException error) { return null; }
  }

  private static double normalizeLon(double value) { return value >= 180.0 ? value - 360.0 : value; }

  private static final class SummaryStats {
    Long startMs, endMs;
    Double minLat, maxLat, minLon, maxLon, minSnr, maxSnr, minRdot, maxRdot, minXrng, maxXrng;
    double sumSnr, sumRdot; long nSnr, nRdot;
    final TreeMap<Integer,Integer> segmentTypes = new TreeMap<>();
  }

  private static double min(Double current, double value) { return current == null || value < current ? value : current; }
  private static double max(Double current, double value) { return current == null || value > current ? value : current; }
  private static String fmt(Double value, int precision) { return value == null ? "" : String.format(Locale.ROOT, "% ."+precision+"f", value).trim(); }
  private static String csvEscape(String value) {
    if (!value.matches(".*[,\"\\r\\n].*")) return value;
    return '"' + value.replace("\"", "\"\"") + '"';
  }
  private static String formatTimestamp(long epochMs) {
    var instant = java.time.Instant.ofEpochMilli(epochMs);
    return DateTimeFormatter.ofPattern("MM/dd/yyyy HH:mm'Z'", Locale.ROOT).withZone(ZoneOffset.UTC).format(instant);
  }

  private static void printCsvSummary(String file, byte[] bytes, List<Packet> packets) {
    var stats = new SummaryStats();
    var missionDates = new java.util.HashMap<String,LocalDate>();
    int dwellCount = 0, targetCount = 0;
    for (var packet : packets) {
      String key = packet.header().platformId() + "\u0000" + packet.header().missionId();
      LocalDate packetDate = null;
      if (packet.header().referenceYear() != null) {
        try { packetDate = LocalDate.of(packet.header().referenceYear(), packet.header().referenceMonth(), packet.header().referenceDay()); }
        catch (RuntimeException ignored) { }
      }
      for (var segment : packet.segments()) {
        int type = segment.header().segmentTypeWireValue();
        stats.segmentTypes.merge(type, 1, Integer::sum);
        if (type == 1 && packet.header().framingFamily().equals("legacy")) {
          var date = legacyMissionDate(segment.payload());
          if (date != null) { missionDates.put(key, date); packetDate = date; }
        }
        if (type != 2 || !supportsDwellSemantics(packet.header())) continue;
        var dwell = DwellDecoder.decode(segment.payload(), true, packet.header().versionId(), packet.header().framingFamily());
        dwellCount++; targetCount += dwell.targetReports().size();
        LocalDate date = packetDate != null ? packetDate : missionDates.get(key);
        Long timeMs = dwell.dwellTimeMs() != null ? dwell.dwellTimeMs() : packet.header().timestampMs();
        if (date != null && timeMs != null) {
          long stamp = date.atStartOfDay().toInstant(ZoneOffset.UTC).toEpochMilli() + timeMs;
          if (stats.startMs == null || stamp < stats.startMs) stats.startMs = stamp;
          if (stats.endMs == null || stamp > stats.endMs) stats.endMs = stamp;
        }
        for (var target : dwell.targetReports()) {
          if (target.latitudeDeg() != null) { stats.minLat=min(stats.minLat,target.latitudeDeg()); stats.maxLat=max(stats.maxLat,target.latitudeDeg()); }
          if (target.longitudeDeg() != null) { double lon=normalizeLon(target.longitudeDeg()); stats.minLon=min(stats.minLon,lon); stats.maxLon=max(stats.maxLon,lon); }
          if (target.snrDb() != null) { stats.minSnr=min(stats.minSnr,target.snrDb()); stats.maxSnr=max(stats.maxSnr,target.snrDb()); stats.sumSnr+=target.snrDb(); stats.nSnr++; }
          if (target.lineOfSightVelocityMps() != null) { stats.minRdot=min(stats.minRdot,target.lineOfSightVelocityMps()); stats.maxRdot=max(stats.maxRdot,target.lineOfSightVelocityMps()); stats.sumRdot+=target.lineOfSightVelocityMps(); stats.nRdot++; }
          if (target.crossRangeUncertaintyM() != null) { double value=target.crossRangeUncertaintyM()/10.0; stats.minXrng=min(stats.minXrng,value); stats.maxXrng=max(stats.maxXrng,value); }
        }
      }
    }
    var headers = new ArrayList<String>(List.of("filename","start-time","end-time","length-hours","min-lat","max-lat","min-lon","max-lon","total-dwells","total-gmti","minSnr","maxSnr","avgSnr","minRdot","maxRdot","avgRdot","minXrngErr","maxXrngErr","packetCount"));
    for (int ignored : stats.segmentTypes.keySet()) headers.add("segmentType:count");
    System.out.println(String.join(",", headers));
    var row = new ArrayList<String>();
    row.add(csvEscape(Path.of(file).getFileName().toString()));
    row.add(stats.startMs == null ? "" : formatTimestamp(stats.startMs));
    row.add(stats.endMs == null ? "" : formatTimestamp(stats.endMs));
    row.add(stats.startMs == null || stats.endMs == null ? "" : String.format(Locale.ROOT,"%.2f",(stats.endMs-stats.startMs)/3600000.0));
    row.add(fmt(stats.minLat,2)); row.add(fmt(stats.maxLat,2)); row.add(fmt(stats.minLon,2)); row.add(fmt(stats.maxLon,2));
    row.add(Integer.toString(dwellCount)); row.add(Integer.toString(targetCount));
    row.add(fmt(stats.minSnr,3)); row.add(fmt(stats.maxSnr,3)); row.add(stats.nSnr==0?"":String.format(Locale.ROOT,"%.3f",stats.sumSnr/stats.nSnr));
    row.add(fmt(stats.minRdot,3)); row.add(fmt(stats.maxRdot,3)); row.add(stats.nRdot==0?"":String.format(Locale.ROOT,"%.3f",stats.sumRdot/stats.nRdot));
    row.add(fmt(stats.minXrng,3)); row.add(fmt(stats.maxXrng,3)); row.add(Integer.toString(packets.size()));
    for (var entry : stats.segmentTypes.entrySet()) row.add(entry.getKey()+":"+entry.getValue());
    System.out.println(String.join(",", row));
  }


  private static String maskHex(long mask) { return String.format("0x%016X", mask); }

  private static int printDwellMaskSummary(List<String> paths, String format) {
    var dwellCounts = new TreeMap<Long, Integer>();
    var fileCounts = new TreeMap<Long, Integer>();
    int filesAnalyzed=0, filesWithDwells=0, filesWithoutDwells=0, filesFailed=0, totalDwells=0;
    for (String path : paths) {
      try {
        byte[] bytes=Files.readAllBytes(Path.of(path));
        var packets=PacketReader.readAll(bytes); filesAnalyzed++;
        var masksInFile=new java.util.HashSet<Long>(); int fileDwells=0;
        for (var packet:packets) {
          if(!supportsDwellSemantics(packet.header())) continue;
          for(var segment:packet.segments()) {
            if(segment.header().segmentTypeWireValue()!=2) continue;
            // Lightweight --dwell-masks path: Existence Mask is the first
            // eight Dwell payload bytes. Avoid unrelated semantic validation.
            byte[] payload=segment.payload();
            if(payload.length<8) throw new IllegalArgumentException("truncated Dwell existence mask");
            long mask=0L; for(int i=0;i<8;i++) mask=(mask<<8)|(payload[i]&0xFFL);
            dwellCounts.merge(mask,1,Integer::sum); masksInFile.add(mask); fileDwells++; totalDwells++;
          }
        }
        if(fileDwells>0){filesWithDwells++; for(long mask:masksInFile) fileCounts.merge(mask,1,Integer::sum);} else filesWithoutDwells++;
      } catch(Exception error){filesFailed++; System.err.println("stanag4607-dump-java "+TOOLKIT_VERSION+": "+path+": "+error.getMessage());}
    }
    var rows=new ArrayList<Long>(dwellCounts.keySet());
    rows.sort((a,b)->{int c=Integer.compare(dwellCounts.get(b),dwellCounts.get(a)); return c!=0?c:Long.compareUnsigned(a,b);});
    if(format.equals("csv")){
      System.out.println("mask,dwells,percent_of_dwells,files,percent_of_files_with_dwells,files_analyzed,files_with_dwells,files_without_dwells,files_failed,total_dwells,distinct_masks");
      for(long mask:rows){int dc=dwellCounts.get(mask),fc=fileCounts.getOrDefault(mask,0); double dp=totalDwells==0?0:100.0*dc/totalDwells,fp=filesWithDwells==0?0:100.0*fc/filesWithDwells; System.out.printf(Locale.ROOT,"%s,%d,%.6f,%d,%.6f,%d,%d,%d,%d,%d,%d%n",maskHex(mask),dc,dp,fc,fp,filesAnalyzed,filesWithDwells,filesWithoutDwells,filesFailed,totalDwells,rows.size());}
    } else if(format.equals("json")){
      var doc=new LinkedHashMap<String,Object>(); doc.put("schema","stanag4607-dwell-mask-summary-v1");doc.put("files_analyzed",filesAnalyzed);doc.put("files_with_dwells",filesWithDwells);doc.put("files_without_dwells",filesWithoutDwells);doc.put("files_failed",filesFailed);doc.put("total_dwells",totalDwells);doc.put("distinct_masks",rows.size());var masks=new ArrayList<Object>();
      for(long mask:rows){int dc=dwellCounts.get(mask),fc=fileCounts.getOrDefault(mask,0);var row=new LinkedHashMap<String,Object>();row.put("mask",maskHex(mask));row.put("dwells",dc);row.put("percent_of_dwells",totalDwells==0?0:100.0*dc/totalDwells);row.put("files",fc);row.put("percent_of_files_with_dwells",filesWithDwells==0?0:100.0*fc/filesWithDwells);masks.add(row);}doc.put("masks",masks);var json=new StringBuilder();writeJson(json,doc);System.out.println(json);
    } else {
      System.out.println("Dwell Existence Mask Distribution");System.out.println("Files analyzed: "+filesAnalyzed);System.out.println("Files with dwells: "+filesWithDwells);System.out.println("Files without dwells: "+filesWithoutDwells);System.out.println("Files failed: "+filesFailed);System.out.println("Dwells: "+totalDwells);System.out.println("Distinct masks: "+rows.size());System.out.printf("%-20s %10s %10s %7s %20s%n","Mask","Dwells","% Dwells","Files","% Files-with-Dwells");
      for(long mask:rows){int dc=dwellCounts.get(mask),fc=fileCounts.getOrDefault(mask,0);double dp=totalDwells==0?0:100.0*dc/totalDwells,fp=filesWithDwells==0?0:100.0*fc/filesWithDwells;System.out.printf(Locale.ROOT,"%-20s %10d %10.3f %7d %20.3f%n",maskHex(mask),dc,dp,fc,fp);}
    }
    return filesFailed>0?1:0;
  }

  private static void usage() {
    System.out.println("""
stanag4607-dump-java %s

Usage:
  java -jar stanag4607-VERSION.jar [options] FILE [FILE ...]

Inspect one or more STANAG 4607 / AEDP-4607 files. Wildcard patterns are
expanded by the application so quoted patterns work consistently on Windows
and Unix-like systems.

Options:
  --summary                  Print compact counts only.
  --dwell-masks              Aggregate Dwell Existence Mask frequency and file prevalence.
  --decode-all               Include implemented semantic decoders in JSON output.
  --format FORMAT            text, json, or csv. Default: text.
  --version                  Print application version and exit.
  -h, --help                 Show this complete help and exit.

Examples:
  java -jar stanag4607-VERSION.jar --summary sample.4607
  java -jar stanag4607-VERSION.jar --summary "*.4607"
  java -jar stanag4607-VERSION.jar --dwell-masks --format csv "../samples/*.4607"
  java -jar stanag4607-VERSION.jar --format csv "../samples/*.4607"

Exit status:
  0  success
  1  decode/processing error
  2  command-line or file error
""".formatted(TOOLKIT_VERSION).replace("VERSION", TOOLKIT_VERSION));
  }

  public static void main(String[] args) {
    boolean summary = false;
    boolean dwellMasks = false;
    boolean decodeAll = false;
    String format = "text";
    var inputFiles = new ArrayList<String>();
    String file = null;
    for (int i = 0; i < args.length; i++) {
      switch (args[i]) {
        case "--version" -> { System.out.println("stanag4607-dump-java " + TOOLKIT_VERSION); return; }
        case "--help", "-h" -> { usage(); return; }
        case "--summary" -> summary = true;
        case "--dwell-masks", "--dwell-mask-summary" -> dwellMasks = true;
        case "--decode-all" -> decodeAll = true;
        case "--format" -> { if (++i >= args.length) { usage(); System.exit(2); } format = args[i]; }
        default -> { if (args[i].startsWith("-")) { System.err.println("error: unknown option: "+args[i]+"\nTry 'stanag4607-dump-java --help' for usage."); System.exit(2); } inputFiles.add(args[i]); }
      }
    }
    if (inputFiles.isEmpty()) { System.err.println("error: no input file specified\nTry 'stanag4607-dump-java --help' for usage."); System.exit(2); }
    if (!format.equals("json") && !format.equals("text") && !format.equals("csv")) { System.err.println("error: invalid --format: "+format+"\nTry 'stanag4607-dump-java --help' for usage."); System.exit(2); }
    var expanded = new ArrayList<String>();
    for (String spec : inputFiles) {
      if (spec.matches(".*[*?\\[].*")) {
        Path sp=Path.of(spec); Path dir=sp.getParent()==null?Path.of("."):sp.getParent(); String pat=sp.getFileName().toString(); var matches=new ArrayList<String>();
        try (DirectoryStream<Path> ds=Files.newDirectoryStream(dir,pat)) { for(Path x:ds) if(Files.isRegularFile(x)) matches.add(x.toString()); } catch(IOException e){ System.err.println("stanag4607-dump-java "+TOOLKIT_VERSION+"\nerror: unable to expand pattern: "+spec); System.exit(2); return; }
        Collections.sort(matches); if(matches.isEmpty()){System.err.println("stanag4607-dump-java "+TOOLKIT_VERSION+"\nerror: no files matched pattern: "+spec);System.exit(2);return;} expanded.addAll(matches);
      } else expanded.add(spec);
    }
    if(dwellMasks){ int rc=printDwellMaskSummary(expanded,format); if(rc!=0)System.exit(rc); return; }
    if(expanded.size()>1){ for(int n=0;n<expanded.size();n++){ var child=new ArrayList<String>(); if(summary)child.add("--summary"); if(decodeAll)child.add("--decode-all"); if(!format.equals("text")){child.add("--format");child.add(format);} child.add(expanded.get(n)); if(n>0&&format.equals("text"))System.out.println(); main(child.toArray(String[]::new)); } return; }
    file=expanded.get(0);
    byte[] bytes;
    try { bytes = Files.readAllBytes(Path.of(file)); }
    catch (NoSuchFileException error) { System.err.println("stanag4607-dump-java " + TOOLKIT_VERSION + "\nerror: input file not found: " + file); System.exit(2); return; }
    catch (AccessDeniedException error) { System.err.println("stanag4607-dump-java " + TOOLKIT_VERSION + "\nerror: permission denied: " + file); System.exit(2); return; }
    catch (IOException error) { System.err.println("stanag4607-dump-java " + TOOLKIT_VERSION + "\nerror: unable to read " + file + ": " + error.getMessage()); System.exit(2); return; }
    final List<Packet> packets;
    try { packets = PacketReader.readAll(bytes); }
    catch (RuntimeException error) { System.err.println("stanag4607-dump-java " + TOOLKIT_VERSION + "\nerror: " + error.getMessage()); System.exit(1); return; }
    if (format.equals("csv")) { printCsvSummary(file, bytes, packets); return; }
    var versions = new TreeMap<String, Integer>();
    var platformCounts = new TreeMap<String, Integer>();
    var securityCounts = new TreeMap<String, Integer>();
    var exerciseCounts = new TreeMap<Integer, Integer>();
    var segmentCounts = new TreeMap<String, Integer>();
    boolean buildDetailed = format.equals("json") && !summary;
    var packetDocuments = buildDetailed ? new ArrayList<Object>() : null;
    int dwellCount = 0;
    int targetCount = 0;
    for (int pi = 0; pi < packets.size(); pi++) {
      var packet = packets.get(pi);
      versions.merge(packet.header().versionId(), 1, Integer::sum);
      platformCounts.merge(packet.header().platformId(), 1, Integer::sum);
      String sk = packet.header().securityClassificationWireValue()+"|"+packet.header().securityClassificationSystem()+"|"+packet.header().securityCode(); securityCounts.merge(sk,1,Integer::sum);
      exerciseCounts.merge(packet.header().exerciseIndicatorWireValue(),1,Integer::sum);
      var segmentDocuments = buildDetailed ? new ArrayList<Object>() : null;
      for (int si = 0; si < packet.segments().size(); si++) {
        var segment = packet.segments().get(si);
        int type = segment.header().segmentTypeWireValue();
        String typeName = segmentName(packet.header(),type);
        segmentCounts.merge(typeName, 1, Integer::sum);
        LinkedHashMap<String, Object> sd = null;
        if (buildDetailed) {
          sd = new LinkedHashMap<>();
          sd.put("index", si + 1); sd.put("offset", segment.offset());
          sd.put("payload_size", segment.payload().length); sd.put("size", segment.header().segmentSize());
          sd.put("type", type); sd.put("type_name", typeName);
        }
        if (type == 2 && supportsDwellSemantics(packet.header())) {
          var dwell = DwellDecoder.decode(segment.payload(), true, packet.header().versionId(), packet.header().framingFamily());
          if (buildDetailed) sd.put("dwell", normalize(dwell));
          dwellCount++; targetCount += dwell.targetReports().size();
        }
        if (decodeAll && type != 2) {
          Object semantic = SemanticDecoders.decode(type, segment.payload(), packet.header().versionId(), packet.header().framingFamily(), true);
          if (buildDetailed && semantic != null) sd.put("semantic", normalize(semantic));
        }
        if (buildDetailed) segmentDocuments.add(sd);
      }
      if (buildDetailed) {
        var pd = new LinkedHashMap<String, Object>();
        pd.put("index", pi + 1); pd.put("job_id", packet.header().jobId());
        pd.put("mission_id", packet.header().missionId()); pd.put("offset", packet.offset());
        pd.put("platform_id", packet.header().platformId()); pd.put("framing_family", packet.header().framingFamily());
        pd.put("header_size", packet.header().headerSize()); pd.put("reference_date", packet.header().referenceDate());
        pd.put("timestamp_ms", packet.header().timestampMs()); pd.put("decode_status", "complete"); pd.put("issues", List.of()); pd.put("segments", segmentDocuments);
        pd.put("size", packet.header().packetSize()); pd.put("version_id", packet.header().versionId());
        packetDocuments.add(pd);
      }
    }
    if (format.equals("text")) {
      System.out.printf("File: %s%nPackets: %d%nPlatforms: %d%n", file, packets.size(), platformCounts.size());
      for (var e : platformCounts.entrySet()) System.out.printf("  %s: %d packet%s%n", e.getKey().isEmpty()?"<blank>":e.getKey(), e.getValue(), e.getValue()==1?"":"s");
      System.out.print("Versions:"); for (var e : versions.entrySet()) System.out.printf(" %s=%d", e.getKey().isEmpty()?"<blank>":e.getKey(), e.getValue()); System.out.println();
      System.out.printf("Bytes: %d%n", bytes.length);
      System.out.print("Segments:"); for (var e : segmentCounts.entrySet()) System.out.printf(" %s=%d", e.getKey(), e.getValue()); System.out.println();
      System.out.println("Security:");
      for (var e : securityCounts.entrySet()) { String[] k=e.getKey().split("\\|",-1); int cl=Integer.parseInt(k[0]); String name=switch(cl){case 1->"TOP SECRET";case 2->"SECRET";case 3->"CONFIDENTIAL";case 4->"RESTRICTED";case 5->"UNCLASSIFIED";default->"UNKNOWN";}; System.out.printf("  %s (%d), system=%s, code=0x%04x: %d packets%n",name,cl,k[1].isEmpty()?"<blank>":k[1],Integer.parseInt(k[2]),e.getValue()); }
      System.out.println("Exercise Indicator:");
      for (var e : exerciseCounts.entrySet()) { int v=e.getKey(); String name=switch(v){case 0->"Operation - Real";case 1->"Operation - Simulated";case 2->"Operation - Synthesized";case 128->"Exercise - Real";case 129->"Exercise - Simulated";case 130->"Exercise - Synthesized";default->"Unknown";}; System.out.printf("  %s (%d, 0x%02x): %d packets%n",name,v,v,e.getValue()); }
      System.out.printf("Dwells: %d%nTarget reports: %d%n", dwellCount, targetCount);
      return;
    }
    var document = new LinkedHashMap<String, Object>();
    document.put("byte_count", bytes.length); document.put("dwell_count", dwellCount);
    document.put("file", Path.of(file).toString().replace('\\', '/'));
    document.put("packet_count", packets.size());
    if (!summary) document.put("packets", packetDocuments);
    document.put("schema", "stanag4607-dump-v1");
    var namedSegments = new LinkedHashMap<String, Object>();
    for (var entry : segmentCounts.entrySet()) namedSegments.put(entry.getKey(), entry.getValue());
    document.put("segment_counts", namedSegments); document.put("target_report_count", targetCount);
    document.put("versions", versions);
    var json = new StringBuilder(); writeJson(json, document); System.out.println(json);
  }
}
