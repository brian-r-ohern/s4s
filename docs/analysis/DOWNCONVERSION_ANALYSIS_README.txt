STANAG 4607 Edition-B Down-Conversion Analysis
================================================

Purpose
-------
This script pair is the reverse-analysis companion to the existing forward
V40/V50 analysis scripts.

It processes the three Version-50 data sets already created by the forward
analysis:

  results\50\
  results\50-HR\
  results\50-4774\

and down-converts each representation independently to V40.

Why all three V50 variants?
---------------------------
The plain V50 path measures V50 -> V40 round-trip behavior without Packet
Security. The HR and 4774 paths additionally verify that Packet Security is
removed from the legacy stream, uniquely preserved in the .pss.utf8 companion,
and does not alter the resulting V40 content.

Invocation
----------
From the analysis working directory:

  .\run_4607_downconversion_analysis.bat ^
    .\results\40 ^
    .\results\50 ^
    .\results\50-HR ^
    .\results\50-4774 ^
    ..\4607 ^
    .\results\downconversion

Adjust the toolkit path to match your tree.

Output tree
-----------
results\downconversion\
  40-from-50\
  40-from-50-HR\
  40-from-50-4774\
  pss\
    plain\
    HR\
    4774\
  conversion-reports\
    plain\
    HR\
    4774\
  logs\
    plain\
    HR\
    4774\
  summaries\
    baseline\
    plain\
    HR\
    4774\
  downconvert_status.csv
  downconvert_comparison.csv
  downconversion_analysis.out

downconvert_status.csv
----------------------
One row per file per Version-50 representation. It records conversion success,
the first useful error message, companion/report paths, Packet Security counts,
dropped HRR/Maritime counts, reconstructed Mission dates, re-encoded
Dwell/Target counts, and precision-reduction counts.

downconvert_comparison.csv
--------------------------
One row per file. It compares each down-converted V40 output with the original
V40 baseline and records:

  * bytes;
  * packet/dwell/target counts;
  * non-Packet-Security segment structural match;
  * SHA-256 hashes;
  * byte-exact match to the original V40 baseline;
  * whether plain/HR/XML down-conversions are byte-identical to each other;
  * unique Packet Security representation counts;
  * dropped HRR counts;
  * target height/SNR/RCS precision-reduction counts;
  * any per-variant conversion error.

Interpretation
--------------
A structural match is not the same thing as a byte-exact match. The V0.16
down-converter deliberately reconstructs V40 representation from Edition-B
semantics, removes Packet Security into a companion file, drops Edition-B-only
constructs when required, and quantizes expanded precision where necessary.
The conversion report is the authoritative action ledger for each file.

This script stops only for fatal setup problems. Individual file conversion
failures are captured in the CSV/log output; the process continues across the
rest of the data set and returns exit code 1 when one or more sets are partial.

Original-source-version restoration
-----------------------------------
This package intentionally stops at the V50 -> V40 phase implemented by
stanag4607-downconvert-cpp v0.16.1. Restoring the reconstructed V40 data to each
original 1x/2x/3x source version should be a separate analysis stage after the
V50 -> V40 results are reviewed, so that representational loss introduced by
the Edition-B down-conversion is not conflated with a second legacy-version
rewrite.


Revision 1.1
------------
Corrected the per-variant status collation loop. The original PowerShell used
nested arrays which PowerShell could enumerate/flatten, causing a scalar or
result object to be treated as the status tuple and ultimately passing an empty
string to Test-Path -LiteralPath on the first input file. The revised script
uses PSCustomObject records for each variant and adds defensive empty-path
checks.


Revision 1.2
------------
Fixed the actual first-file failure: Convert-One used $input as a function
parameter. $input is an automatic PowerShell variable and can resolve as an
empty pipeline enumerator inside a function, causing Test-Path -LiteralPath to
receive an empty string. The parameter is now $inputPath (and related output
parameters were renamed for clarity). Additional empty-path guards were added
to Read-Report and Invoke-Capture.


Revision 1.3
------------
Fixed Windows PowerShell native-command stderr handling. S4S native tools write
their banner and diagnostics to stderr. With $ErrorActionPreference='Stop',
PowerShell can convert that stderr stream into NativeCommandError even when the
native executable itself is functioning normally. Native execution is now
performed with System.Diagnostics.Process and stdout/stderr are captured
explicitly; the script decides success from the executable's actual exit code.


Revision 1.4
------------
Removed the short RV helper and all positional calls such as
`RV $r.Report 'packet_security_segments_dropped'`. On Windows PowerShell those
calls were producing a positional-parameter binding failure during status-row
construction. Report values are now retrieved with Get-ReportValue using
explicit named parameters. The baseline segment-signature calculation was also
expanded into separate statements to avoid nested command-expression ambiguity.

Revision 1.5
------------
Fixed the root cause of the all-file "no input file specified" results.
Invoke-Capture used $args as its native argument-list parameter. $args is a
PowerShell automatic variable, just as $input is, so both native S4S tools were
launched with an empty argument list. The parameter is now $argumentList.
A defensive assertion stops immediately if Invoke-Capture is called without
native-tool arguments.
