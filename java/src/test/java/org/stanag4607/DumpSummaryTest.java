// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;

import static org.junit.jupiter.api.Assertions.*;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.regex.Pattern;
import org.junit.jupiter.api.Test;

class DumpSummaryTest {
  private static final Path SAMPLE = Path.of("../test-data/4607/Ed_4_pr_scenario_10tgts_precisionTargetingMaskPlusRCS.4607");

  private static String run(String... args) {
    PrintStream original = System.out;
    var bytes = new ByteArrayOutputStream();
    try {
      System.setOut(new PrintStream(bytes, true, StandardCharsets.UTF_8));
      Dump.main(args);
    } finally {
      System.setOut(original);
    }
    return bytes.toString(StandardCharsets.UTF_8).trim();
  }

  private static String value(String json, String key) {
    var matcher = Pattern.compile("\\\"" + key + "\\\":([^,}]+)").matcher(json);
    String result = null;
    while (matcher.find()) result = matcher.group(1);
    assertNotNull(result, "missing key " + key);
    return result;
  }

  @Test void summaryMatchesDetailedAggregatesWithoutPacketTree() {
    String detailed = run("--format", "json", SAMPLE.toString());
    String summary = run("--summary", "--format", "json", SAMPLE.toString());

    assertTrue(detailed.contains("\"packets\":"));
    assertFalse(summary.contains("\"packets\":"));
    for (String key : new String[] {"byte_count", "dwell_count", "packet_count", "target_report_count"}) {
      assertEquals(value(detailed, key), value(summary, key), key);
    }
    assertTrue(summary.contains("\"segment_counts\":"));
    assertTrue(summary.contains("\"versions\":"));
  }
}
