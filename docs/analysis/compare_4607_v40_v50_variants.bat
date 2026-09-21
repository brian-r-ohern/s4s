REM SPDX-License-Identifier: Apache-2.0
@echo off
setlocal EnableExtensions

rem ============================================================================
rem compare_4607_v40_v50_variants.bat
rem
rem Compares five representations:
rem   source, V40 baseline, plain V50, V50-HR, V50-STANAG4774
rem
rem Adds packet-density and per-packet security-overhead metrics and checks
rem non-security segment structure independently of Packet Security segments.
rem ============================================================================

set "SOURCE_DIR=%~1"
if not defined SOURCE_DIR set "SOURCE_DIR=.\bulk"

set "V40_DIR=%~2"
if not defined V40_DIR set "V40_DIR=.\results\40"

set "V50_DIR=%~3"
if not defined V50_DIR set "V50_DIR=.\results\50"

set "V50_HR_DIR=%~4"
if not defined V50_HR_DIR set "V50_HR_DIR=.\results\50-HR"

set "V50_4774_DIR=%~5"
if not defined V50_4774_DIR set "V50_4774_DIR=.\results\50-4774"

set "TOOLKIT_DIR=%~6"
if not defined TOOLKIT_DIR set "TOOLKIT_DIR=.\4607"

set "OUTPUT_DIR=%~7"
if not defined OUTPUT_DIR set "OUTPUT_DIR=.\results\comparison"

set "DUMP=%TOOLKIT_DIR%\build\cpp\stanag4607-dump.exe"
set "MASTER=%OUTPUT_DIR%\v40_v50_variants_comparison.csv"
set "DETAIL_DIR=%OUTPUT_DIR%\details-v3"
set "PS1=%OUTPUT_DIR%\_compare_4607_v40_v50_variants.ps1"

if not exist "%DUMP%" (
  echo ERROR: dump tool not found:
  echo   "%DUMP%"
  exit /b 2
)

if not exist "%V40_DIR%\*.4607" (
  echo ERROR: no Version 40 files found in:
  echo   "%V40_DIR%"
  exit /b 2
)

if not exist "%V50_DIR%\*.4607" (
  echo ERROR: no plain Version 50 files found in:
  echo   "%V50_DIR%"
  exit /b 2
)

if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%" >nul 2>&1
if not exist "%DETAIL_DIR%" mkdir "%DETAIL_DIR%" >nul 2>&1

set "CMP_SOURCE=%SOURCE_DIR%"
set "CMP_V40=%V40_DIR%"
set "CMP_V50=%V50_DIR%"
set "CMP_HR=%V50_HR_DIR%"
set "CMP_4774=%V50_4774_DIR%"
set "CMP_DUMP=%DUMP%"
set "CMP_MASTER=%MASTER%"
set "CMP_DETAIL=%DETAIL_DIR%"

> "%PS1%" echo $ErrorActionPreference = 'Stop'
>> "%PS1%" echo Add-Type -AssemblyName Microsoft.VisualBasic
>> "%PS1%" echo.
>> "%PS1%" echo $sourceDir = $env:CMP_SOURCE
>> "%PS1%" echo $v40Dir = $env:CMP_V40
>> "%PS1%" echo $v50Dir = $env:CMP_V50
>> "%PS1%" echo $hrDir = $env:CMP_HR
>> "%PS1%" echo $xDir = $env:CMP_4774
>> "%PS1%" echo $dump = $env:CMP_DUMP
>> "%PS1%" echo $master = $env:CMP_MASTER
>> "%PS1%" echo $detail = $env:CMP_DETAIL
>> "%PS1%" echo.
>> "%PS1%" echo function Get-Summary([string]$file,[string]$tag,[string]$base) {
>> "%PS1%" echo   $out = ^& $dump --summary $file 2^>^&1
>> "%PS1%" echo   if ($LASTEXITCODE -ne 0) { throw "dump summary failed for $file : $($out -join ' ')" }
>> "%PS1%" echo   $out ^| Set-Content -LiteralPath (Join-Path $detail ($base + '.' + $tag + '.summary.txt'))
>> "%PS1%" echo   $h = @{}
>> "%PS1%" echo   foreach ($line in $out) {
>> "%PS1%" echo     if ($line -match '^^Packets:\s*(.+)$') { $h.Packets = $Matches[1].Trim() }
>> "%PS1%" echo     elseif ($line -match '^^Versions:\s*(.+)$') { $h.Versions = $Matches[1].Trim() }
>> "%PS1%" echo     elseif ($line -match '^^Bytes:\s*(.+)$') { $h.Bytes = $Matches[1].Trim() }
>> "%PS1%" echo     elseif ($line -match '^^Segments:\s*(.*)$') { $h.Segments = $Matches[1].Trim() }
>> "%PS1%" echo     elseif ($line -match '^^Dwells:\s*(.+)$') { $h.Dwells = $Matches[1].Trim() }
>> "%PS1%" echo     elseif ($line -match '^^Target reports:\s*(.+)$') { $h.Targets = $Matches[1].Trim() }
>> "%PS1%" echo   }
>> "%PS1%" echo   return $h
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Parse-CsvLine([string]$line) {
>> "%PS1%" echo   $sr = New-Object System.IO.StringReader($line)
>> "%PS1%" echo   $p = New-Object Microsoft.VisualBasic.FileIO.TextFieldParser($sr)
>> "%PS1%" echo   $p.TextFieldType = [Microsoft.VisualBasic.FileIO.FieldType]::Delimited
>> "%PS1%" echo   $p.SetDelimiters(',')
>> "%PS1%" echo   $p.HasFieldsEnclosedInQuotes = $true
>> "%PS1%" echo   try { return ,$p.ReadFields() } finally { $p.Close(); $sr.Close() }
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Get-CsvMetrics([string]$file,[string]$tag,[string]$base) {
>> "%PS1%" echo   $out = @(^& $dump --format csv $file 2^>^&1)
>> "%PS1%" echo   if ($LASTEXITCODE -ne 0) { throw "dump csv failed for $file : $($out -join ' ')" }
>> "%PS1%" echo   $path = Join-Path $detail ($base + '.' + $tag + '.csv')
>> "%PS1%" echo   $out ^| Set-Content -LiteralPath $path
>> "%PS1%" echo   if ($out.Count -lt 2) { return @{} }
>> "%PS1%" echo   $header = Parse-CsvLine $out[0]
>> "%PS1%" echo   $data = Parse-CsvLine $out[1]
>> "%PS1%" echo   $h = @{}
>> "%PS1%" echo   $fixed = [Math]::Min(19,[Math]::Min($header.Count,$data.Count))
>> "%PS1%" echo   for($i=0;$i -lt $fixed;$i++){ $h[$header[$i]] = $data[$i] }
>> "%PS1%" echo   return $h
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function V($h,[string]$name) {
>> "%PS1%" echo   if ($null -ne $h -and $h.ContainsKey($name)) { return $h[$name] }
>> "%PS1%" echo   return ''
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Parse-Segments([string]$text) {
>> "%PS1%" echo   $h = @{}
>> "%PS1%" echo   if ([string]::IsNullOrWhiteSpace($text)) { return $h }
>> "%PS1%" echo   foreach ($tok in ($text -split '\s+')) {
>> "%PS1%" echo     if ($tok -match '^^([^^=]+)=(\d+)$') { $h[$Matches[1]] = [int64]$Matches[2] }
>> "%PS1%" echo   }
>> "%PS1%" echo   return $h
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Segment-Total($h) {
>> "%PS1%" echo   [int64]$n = 0
>> "%PS1%" echo   foreach ($v in $h.Values) { $n += [int64]$v }
>> "%PS1%" echo   return $n
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Segment-Signature($h,[bool]$excludePss=$true) {
>> "%PS1%" echo   $parts = @()
>> "%PS1%" echo   foreach ($k in ($h.Keys ^| Sort-Object)) {
>> "%PS1%" echo     if ($excludePss -and $k -eq 'PACKET_SECURITY') { continue }
>> "%PS1%" echo     $parts += ("{0}={1}" -f $k,$h[$k])
>> "%PS1%" echo   }
>> "%PS1%" echo   return ($parts -join ';')
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function N64($v) {
>> "%PS1%" echo   if ([string]::IsNullOrWhiteSpace([string]$v)) { return [int64]0 }
>> "%PS1%" echo   return [int64]$v
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function Pct([int64]$delta,[int64]$base) {
>> "%PS1%" echo   if ($base -eq 0) { return '' }
>> "%PS1%" echo   return [math]::Round(($delta/[double]$base)*100,6)
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo function PerPacket([int64]$bytes,[int64]$packets) {
>> "%PS1%" echo   if ($packets -eq 0) { return '' }
>> "%PS1%" echo   return [math]::Round($bytes/[double]$packets,6)
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo $rows = New-Object System.Collections.Generic.List[object]
>> "%PS1%" echo $complete = 0
>> "%PS1%" echo $skipped = 0
>> "%PS1%" echo $errors = 0
>> "%PS1%" echo.
>> "%PS1%" echo foreach ($v40 in Get-ChildItem -LiteralPath $v40Dir -Filter '*.4607' -File ^| Sort-Object Name) {
>> "%PS1%" echo   $name = $v40.Name
>> "%PS1%" echo   $base = $v40.BaseName
>> "%PS1%" echo   $src = Join-Path $sourceDir $name
>> "%PS1%" echo   $v50 = Join-Path $v50Dir $name
>> "%PS1%" echo   $hr = Join-Path $hrDir $name
>> "%PS1%" echo   $x = Join-Path $xDir $name
>> "%PS1%" echo.
>> "%PS1%" echo   if (-not ((Test-Path -LiteralPath $src -PathType Leaf) -and
>> "%PS1%" echo             (Test-Path -LiteralPath $v50 -PathType Leaf) -and
>> "%PS1%" echo             (Test-Path -LiteralPath $hr -PathType Leaf) -and
>> "%PS1%" echo             (Test-Path -LiteralPath $x -PathType Leaf))) {
>> "%PS1%" echo     $skipped++
>> "%PS1%" echo     Write-Host ("SKIP: {0} incomplete set" -f $name)
>> "%PS1%" echo     continue
>> "%PS1%" echo   }
>> "%PS1%" echo.
>> "%PS1%" echo   try {
>> "%PS1%" echo     $ss = Get-Summary $src 'source' $base
>> "%PS1%" echo     $s40 = Get-Summary $v40.FullName 'v40' $base
>> "%PS1%" echo     $s50 = Get-Summary $v50 'v50' $base
>> "%PS1%" echo     $shr = Get-Summary $hr 'v50-HR' $base
>> "%PS1%" echo     $sx = Get-Summary $x 'v50-4774' $base
>> "%PS1%" echo.
>> "%PS1%" echo     $cs = Get-CsvMetrics $src 'source' $base
>> "%PS1%" echo     $c40 = Get-CsvMetrics $v40.FullName 'v40' $base
>> "%PS1%" echo     $c50 = Get-CsvMetrics $v50 'v50' $base
>> "%PS1%" echo     $chr = Get-CsvMetrics $hr 'v50-HR' $base
>> "%PS1%" echo     $cx = Get-CsvMetrics $x 'v50-4774' $base
>> "%PS1%" echo.
>> "%PS1%" echo     $b40 = N64 (V $s40 'Bytes')
>> "%PS1%" echo     $b50 = N64 (V $s50 'Bytes')
>> "%PS1%" echo     $bhr = N64 (V $shr 'Bytes')
>> "%PS1%" echo     $bx = N64 (V $sx 'Bytes')
>> "%PS1%" echo.
>> "%PS1%" echo     $p40 = N64 (V $s40 'Packets')
>> "%PS1%" echo     $p50 = N64 (V $s50 'Packets')
>> "%PS1%" echo     $phr = N64 (V $shr 'Packets')
>> "%PS1%" echo     $px = N64 (V $sx 'Packets')
>> "%PS1%" echo.
>> "%PS1%" echo     $seg40 = Parse-Segments (V $s40 'Segments')
>> "%PS1%" echo     $seg50 = Parse-Segments (V $s50 'Segments')
>> "%PS1%" echo     $seghr = Parse-Segments (V $shr 'Segments')
>> "%PS1%" echo     $segx = Parse-Segments (V $sx 'Segments')
>> "%PS1%" echo.
>> "%PS1%" echo     $segTotal40 = Segment-Total $seg40
>> "%PS1%" echo     $sig40 = Segment-Signature $seg40 $true
>> "%PS1%" echo     $sig50 = Segment-Signature $seg50 $true
>> "%PS1%" echo     $sighr = Segment-Signature $seghr $true
>> "%PS1%" echo     $sigx = Segment-Signature $segx $true
>> "%PS1%" echo.
>> "%PS1%" echo     $plainDelta = $b50 - $b40
>> "%PS1%" echo     $hrSecurity = $bhr - $b50
>> "%PS1%" echo     $xSecurity = $bx - $b50
>> "%PS1%" echo     $hrTotalDelta = $bhr - $b40
>> "%PS1%" echo     $xTotalDelta = $bx - $b40
>> "%PS1%" echo.
>> "%PS1%" echo     $packetStructuralMatch = (
>> "%PS1%" echo       (V $s40 'Packets') -eq (V $s50 'Packets') -and
>> "%PS1%" echo       (V $s40 'Packets') -eq (V $shr 'Packets') -and
>> "%PS1%" echo       (V $s40 'Packets') -eq (V $sx 'Packets') -and
>> "%PS1%" echo       (V $s40 'Dwells') -eq (V $s50 'Dwells') -and
>> "%PS1%" echo       (V $s40 'Dwells') -eq (V $shr 'Dwells') -and
>> "%PS1%" echo       (V $s40 'Dwells') -eq (V $sx 'Dwells') -and
>> "%PS1%" echo       (V $s40 'Targets') -eq (V $s50 'Targets') -and
>> "%PS1%" echo       (V $s40 'Targets') -eq (V $shr 'Targets') -and
>> "%PS1%" echo       (V $s40 'Targets') -eq (V $sx 'Targets')
>> "%PS1%" echo     )
>> "%PS1%" echo     $contentSegmentMatch = ($sig40 -eq $sig50 -and $sig40 -eq $sighr -and $sig40 -eq $sigx)
>> "%PS1%" echo.
>> "%PS1%" echo     $row = [ordered]@{
>> "%PS1%" echo       file=$name
>> "%PS1%" echo       source_versions=(V $ss 'Versions')
>> "%PS1%" echo       source_bytes=(V $ss 'Bytes')
>> "%PS1%" echo       v40_bytes=$b40
>> "%PS1%" echo       v50_plain_bytes=$b50
>> "%PS1%" echo       v50_hr_bytes=$bhr
>> "%PS1%" echo       v50_4774_bytes=$bx
>> "%PS1%" echo.
>> "%PS1%" echo       plain_byte_delta_vs_v40=$plainDelta
>> "%PS1%" echo       plain_pct_vs_v40=(Pct $plainDelta $b40)
>> "%PS1%" echo       hr_security_bytes_vs_plain=$hrSecurity
>> "%PS1%" echo       hr_security_pct_vs_plain=(Pct $hrSecurity $b50)
>> "%PS1%" echo       hr_security_bytes_per_packet=(PerPacket $hrSecurity $p50)
>> "%PS1%" echo       x4774_security_bytes_vs_plain=$xSecurity
>> "%PS1%" echo       x4774_security_pct_vs_plain=(Pct $xSecurity $b50)
>> "%PS1%" echo       x4774_security_bytes_per_packet=(PerPacket $xSecurity $p50)
>> "%PS1%" echo       hr_total_byte_delta_vs_v40=$hrTotalDelta
>> "%PS1%" echo       hr_total_pct_vs_v40=(Pct $hrTotalDelta $b40)
>> "%PS1%" echo       x4774_total_byte_delta_vs_v40=$xTotalDelta
>> "%PS1%" echo       x4774_total_pct_vs_v40=(Pct $xTotalDelta $b40)
>> "%PS1%" echo.
>> "%PS1%" echo       v40_avg_bytes_per_packet=(PerPacket $b40 $p40)
>> "%PS1%" echo       v40_segment_count=$segTotal40
>> "%PS1%" echo       v40_avg_segments_per_packet=if($p40){[math]::Round($segTotal40/[double]$p40,6)}else{''}
>> "%PS1%" echo       v40_packets_per_mib=if($b40){[math]::Round($p40/($b40/1048576.0),6)}else{''}
>> "%PS1%" echo.
>> "%PS1%" echo       source_packets=(V $ss 'Packets')
>> "%PS1%" echo       v40_packets=(V $s40 'Packets')
>> "%PS1%" echo       v50_plain_packets=(V $s50 'Packets')
>> "%PS1%" echo       v50_hr_packets=(V $shr 'Packets')
>> "%PS1%" echo       v50_4774_packets=(V $sx 'Packets')
>> "%PS1%" echo.
>> "%PS1%" echo       source_dwells=(V $ss 'Dwells')
>> "%PS1%" echo       v40_dwells=(V $s40 'Dwells')
>> "%PS1%" echo       v50_plain_dwells=(V $s50 'Dwells')
>> "%PS1%" echo       v50_hr_dwells=(V $shr 'Dwells')
>> "%PS1%" echo       v50_4774_dwells=(V $sx 'Dwells')
>> "%PS1%" echo.
>> "%PS1%" echo       source_targets=(V $ss 'Targets')
>> "%PS1%" echo       v40_targets=(V $s40 'Targets')
>> "%PS1%" echo       v50_plain_targets=(V $s50 'Targets')
>> "%PS1%" echo       v50_hr_targets=(V $shr 'Targets')
>> "%PS1%" echo       v50_4774_targets=(V $sx 'Targets')
>> "%PS1%" echo.
>> "%PS1%" echo       source_start=(V $cs 'start-time')
>> "%PS1%" echo       v40_start=(V $c40 'start-time')
>> "%PS1%" echo       v50_plain_start=(V $c50 'start-time')
>> "%PS1%" echo       v50_hr_start=(V $chr 'start-time')
>> "%PS1%" echo       v50_4774_start=(V $cx 'start-time')
>> "%PS1%" echo.
>> "%PS1%" echo       source_end=(V $cs 'end-time')
>> "%PS1%" echo       v40_end=(V $c40 'end-time')
>> "%PS1%" echo       v50_plain_end=(V $c50 'end-time')
>> "%PS1%" echo       v50_hr_end=(V $chr 'end-time')
>> "%PS1%" echo       v50_4774_end=(V $cx 'end-time')
>> "%PS1%" echo.
>> "%PS1%" echo       source_hours=(V $cs 'length-hours')
>> "%PS1%" echo       v40_hours=(V $c40 'length-hours')
>> "%PS1%" echo       v50_plain_hours=(V $c50 'length-hours')
>> "%PS1%" echo       v50_hr_hours=(V $chr 'length-hours')
>> "%PS1%" echo       v50_4774_hours=(V $cx 'length-hours')
>> "%PS1%" echo.
>> "%PS1%" echo       source_min_lat=(V $cs 'min-lat'); source_max_lat=(V $cs 'max-lat'); source_min_lon=(V $cs 'min-lon'); source_max_lon=(V $cs 'max-lon')
>> "%PS1%" echo       v40_min_lat=(V $c40 'min-lat'); v40_max_lat=(V $c40 'max-lat'); v40_min_lon=(V $c40 'min-lon'); v40_max_lon=(V $c40 'max-lon')
>> "%PS1%" echo       v50_plain_min_lat=(V $c50 'min-lat'); v50_plain_max_lat=(V $c50 'max-lat'); v50_plain_min_lon=(V $c50 'min-lon'); v50_plain_max_lon=(V $c50 'max-lon')
>> "%PS1%" echo       v50_hr_min_lat=(V $chr 'min-lat'); v50_hr_max_lat=(V $chr 'max-lat'); v50_hr_min_lon=(V $chr 'min-lon'); v50_hr_max_lon=(V $chr 'max-lon')
>> "%PS1%" echo       v50_4774_min_lat=(V $cx 'min-lat'); v50_4774_max_lat=(V $cx 'max-lat'); v50_4774_min_lon=(V $cx 'min-lon'); v50_4774_max_lon=(V $cx 'max-lon')
>> "%PS1%" echo.
>> "%PS1%" echo       source_min_snr=(V $cs 'minSnr'); source_max_snr=(V $cs 'maxSnr'); source_avg_snr=(V $cs 'avgSnr')
>> "%PS1%" echo       v40_min_snr=(V $c40 'minSnr'); v40_max_snr=(V $c40 'maxSnr'); v40_avg_snr=(V $c40 'avgSnr')
>> "%PS1%" echo       v50_plain_min_snr=(V $c50 'minSnr'); v50_plain_max_snr=(V $c50 'maxSnr'); v50_plain_avg_snr=(V $c50 'avgSnr')
>> "%PS1%" echo       v50_hr_min_snr=(V $chr 'minSnr'); v50_hr_max_snr=(V $chr 'maxSnr'); v50_hr_avg_snr=(V $chr 'avgSnr')
>> "%PS1%" echo       v50_4774_min_snr=(V $cx 'minSnr'); v50_4774_max_snr=(V $cx 'maxSnr'); v50_4774_avg_snr=(V $cx 'avgSnr')
>> "%PS1%" echo.
>> "%PS1%" echo       source_min_rdot=(V $cs 'minRdot'); source_max_rdot=(V $cs 'maxRdot'); source_avg_rdot=(V $cs 'avgRdot')
>> "%PS1%" echo       v40_min_rdot=(V $c40 'minRdot'); v40_max_rdot=(V $c40 'maxRdot'); v40_avg_rdot=(V $c40 'avgRdot')
>> "%PS1%" echo       v50_plain_min_rdot=(V $c50 'minRdot'); v50_plain_max_rdot=(V $c50 'maxRdot'); v50_plain_avg_rdot=(V $c50 'avgRdot')
>> "%PS1%" echo       v50_hr_min_rdot=(V $chr 'minRdot'); v50_hr_max_rdot=(V $chr 'maxRdot'); v50_hr_avg_rdot=(V $chr 'avgRdot')
>> "%PS1%" echo       v50_4774_min_rdot=(V $cx 'minRdot'); v50_4774_max_rdot=(V $cx 'maxRdot'); v50_4774_avg_rdot=(V $cx 'avgRdot')
>> "%PS1%" echo.
>> "%PS1%" echo       source_segments=(V $ss 'Segments')
>> "%PS1%" echo       v40_segments=(V $s40 'Segments')
>> "%PS1%" echo       v50_plain_segments=(V $s50 'Segments')
>> "%PS1%" echo       v50_hr_segments=(V $shr 'Segments')
>> "%PS1%" echo       v50_4774_segments=(V $sx 'Segments')
>> "%PS1%" echo.
>> "%PS1%" echo       v40_content_segment_signature=$sig40
>> "%PS1%" echo       v50_plain_content_segment_signature=$sig50
>> "%PS1%" echo       v50_hr_content_segment_signature=$sighr
>> "%PS1%" echo       v50_4774_content_segment_signature=$sigx
>> "%PS1%" echo.
>> "%PS1%" echo       packet_dwell_target_match=$packetStructuralMatch
>> "%PS1%" echo       non_security_segment_match=$contentSegmentMatch
>> "%PS1%" echo       structural_match=($packetStructuralMatch -and $contentSegmentMatch)
>> "%PS1%" echo     }
>> "%PS1%" echo.
>> "%PS1%" echo     $rows.Add([pscustomobject]$row)
>> "%PS1%" echo     $complete++
>> "%PS1%" echo     Write-Host ("[{0}] {1}" -f $complete,$name)
>> "%PS1%" echo   }
>> "%PS1%" echo   catch {
>> "%PS1%" echo     $errors++
>> "%PS1%" echo     Write-Warning ("{0}: {1}" -f $name,$_.Exception.Message)
>> "%PS1%" echo   }
>> "%PS1%" echo }
>> "%PS1%" echo.
>> "%PS1%" echo $rows ^| Export-Csv -LiteralPath $master -NoTypeInformation -Encoding UTF8
>> "%PS1%" echo Write-Host ""
>> "%PS1%" echo Write-Host ("Complete five-representation rows: {0}" -f $complete)
>> "%PS1%" echo Write-Host ("Incomplete sets skipped: {0}" -f $skipped)
>> "%PS1%" echo Write-Host ("Processing errors: {0}" -f $errors)
>> "%PS1%" echo Write-Host ("Master CSV: {0}" -f $master)
>> "%PS1%" echo if ($errors -gt 0) { exit 1 } else { exit 0 }
powershell -NoProfile -ExecutionPolicy Bypass -File "%PS1%"
set "RC=%ERRORLEVEL%"
if "%RC%"=="0" del /q "%PS1%" >nul 2>&1
exit /b %RC%
