# SPDX-License-Identifier: Apache-2.0
param(
    [Parameter(Mandatory=$true)][string]$V40Dir,
    [Parameter(Mandatory=$true)][string]$V50Dir,
    [Parameter(Mandatory=$true)][string]$V50HRDir,
    [Parameter(Mandatory=$true)][string]$V504774Dir,
    [Parameter(Mandatory=$true)][string]$ToolkitDir,
    [Parameter(Mandatory=$true)][string]$OutputDir
)

$ErrorActionPreference = 'Stop'

$down = Join-Path $ToolkitDir 'build\cpp\stanag4607-downconvert.exe'
$dump = Join-Path $ToolkitDir 'build\cpp\stanag4607-dump.exe'

if (-not (Test-Path -LiteralPath $down -PathType Leaf)) {
    Write-Error "down-converter not found: $down"
    exit 2
}
if (-not (Test-Path -LiteralPath $dump -PathType Leaf)) {
    Write-Error "dump utility not found: $dump"
    exit 2
}
if (-not (Test-Path -LiteralPath $V40Dir -PathType Container)) {
    Write-Error "V40 baseline directory not found: $V40Dir"
    exit 2
}
if (-not (Test-Path -LiteralPath $V50Dir -PathType Container)) {
    Write-Error "plain V50 directory not found: $V50Dir"
    exit 2
}

$dirs = @{
    Plain40 = Join-Path $OutputDir '40-from-50'
    HR40    = Join-Path $OutputDir '40-from-50-HR'
    X40     = Join-Path $OutputDir '40-from-50-4774'
    Logs    = Join-Path $OutputDir 'logs'
    Summ    = Join-Path $OutputDir 'summaries'
    Reports = Join-Path $OutputDir 'conversion-reports'
    PSS     = Join-Path $OutputDir 'pss'
}
$extraDirs = @(
    (Join-Path $dirs.Logs 'plain'), (Join-Path $dirs.Logs 'HR'), (Join-Path $dirs.Logs '4774'),
    (Join-Path $dirs.Summ 'baseline'), (Join-Path $dirs.Summ 'plain'), (Join-Path $dirs.Summ 'HR'), (Join-Path $dirs.Summ '4774'),
    (Join-Path $dirs.Reports 'plain'), (Join-Path $dirs.Reports 'HR'), (Join-Path $dirs.Reports '4774'),
    (Join-Path $dirs.PSS 'plain'), (Join-Path $dirs.PSS 'HR'), (Join-Path $dirs.PSS '4774')
)
@($OutputDir) + $dirs.Values + $extraDirs | ForEach-Object {
    if (-not (Test-Path -LiteralPath $_)) { New-Item -ItemType Directory -Path $_ -Force | Out-Null }
}

$statusCsv = Join-Path $OutputDir 'downconvert_status.csv'
$comparisonCsv = Join-Path $OutputDir 'downconvert_comparison.csv'
$runLog = Join-Path $OutputDir 'downconversion_analysis.out'

"STANAG 4607 down-conversion analysis" | Set-Content -LiteralPath $runLog
"Started: $(Get-Date -Format o)" | Add-Content -LiteralPath $runLog
"V40 baseline: $V40Dir" | Add-Content -LiteralPath $runLog
"V50 plain: $V50Dir" | Add-Content -LiteralPath $runLog
"V50 HR: $V50HRDir" | Add-Content -LiteralPath $runLog
"V50 4774: $V504774Dir" | Add-Content -LiteralPath $runLog
"" | Add-Content -LiteralPath $runLog

function Invoke-Capture([string]$exe, [string[]]$argumentList, [string]$logPath) {
    # Do not invoke native tools with "& ... 2>&1" while ErrorActionPreference
    # is Stop. Windows PowerShell can promote stderr output from a successful
    # native program to a NativeCommandError. S4S writes its version/banner and
    # diagnostics to stderr, so capture stdout/stderr explicitly through
    # System.Diagnostics.Process instead.
    if ($null -eq $argumentList -or $argumentList.Count -eq 0) {
        throw "Invoke-Capture called without native-tool arguments: $exe"
    }

    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $exe
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true

    foreach ($a in $argumentList) {
        # ArgumentList is not available on older Windows PowerShell/.NET, so
        # quote arguments for ProcessStartInfo.Arguments.
        if ($a -match '[\s"]') {
            $q = '"' + ($a -replace '(\\*)"', '$1$1\"' -replace '(\\+)$', '$1$1') + '"'
        } else {
            $q = $a
        }
        if ([string]::IsNullOrEmpty($psi.Arguments)) {
            $psi.Arguments = $q
        } else {
            $psi.Arguments += ' ' + $q
        }
    }

    $proc = New-Object System.Diagnostics.Process
    $proc.StartInfo = $psi
    [void]$proc.Start()

    $stdout = $proc.StandardOutput.ReadToEnd()
    $stderr = $proc.StandardError.ReadToEnd()
    $proc.WaitForExit()
    $rc = $proc.ExitCode

    $lines = New-Object System.Collections.Generic.List[string]
    if (-not [string]::IsNullOrEmpty($stdout)) {
        foreach ($line in ($stdout -split "`r?`n")) {
            if ($line -ne '') { [void]$lines.Add($line) }
        }
    }
    if (-not [string]::IsNullOrEmpty($stderr)) {
        foreach ($line in ($stderr -split "`r?`n")) {
            if ($line -ne '') { [void]$lines.Add($line) }
        }
    }

    if (-not [string]::IsNullOrWhiteSpace($logPath)) {
        $lines | Set-Content -LiteralPath $logPath
    }
    return [pscustomobject]@{ ExitCode=$rc; Text=@($lines) }
}

function First-Error([object[]]$lines) {
    foreach ($line in $lines) {
        $s = [string]$line
        if ($s -match '^\s*error:\s*(.+)$') { return $Matches[1].Trim() }
    }
    if ($lines.Count -gt 0) { return ([string]$lines[-1]).Trim() }
    return ''
}

function Get-Summary([string]$file, [string]$outPath) {
    $r = Invoke-Capture $dump @('--summary',$file) $outPath
    if ($r.ExitCode -ne 0) { throw "dump summary failed: $(First-Error $r.Text)" }
    $h = @{}
    foreach ($line in $r.Text) {
        $s = [string]$line
        if ($s -match '^Packets:\s*(\d+)') { $h.Packets=[int64]$Matches[1] }
        elseif ($s -match '^Bytes:\s*(\d+)') { $h.Bytes=[int64]$Matches[1] }
        elseif ($s -match '^Segments:\s*(.*)$') { $h.Segments=$Matches[1].Trim() }
        elseif ($s -match '^Dwells:\s*(\d+)') { $h.Dwells=[int64]$Matches[1] }
        elseif ($s -match '^Target reports:\s*(\d+)') { $h.Targets=[int64]$Matches[1] }
        elseif ($s -match '^Versions:\s*(.*)$') { $h.Versions=$Matches[1].Trim() }
    }
    return $h
}

function Parse-Segments([string]$text) {
    $h=@{}
    if ([string]::IsNullOrWhiteSpace($text)) { return $h }
    foreach ($tok in ($text -split '\s+')) {
        if ($tok -match '^([^=]+)=(\d+)$') { $h[$Matches[1]]=[int64]$Matches[2] }
    }
    return $h
}

function Segment-Signature($h, [bool]$excludePss=$false) {
    $parts=@()
    foreach ($k in ($h.Keys | Sort-Object)) {
        if ($excludePss -and $k -eq 'PACKET_SECURITY') { continue }
        $parts += ("{0}={1}" -f $k,$h[$k])
    }
    return ($parts -join ';')
}

function Read-Report([string]$path) {
    $h=@{}
    if ([string]::IsNullOrWhiteSpace($path)) { return $h }
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return $h }
    foreach ($line in Get-Content -LiteralPath $path) {
        if ($line -match '^([a-z0-9_]+)=(.*)$') { $h[$Matches[1]]=$Matches[2].Trim() }
    }
    return $h
}

function Get-ReportValue {
    param(
        [Parameter(Mandatory=$false)]$Report,
        [Parameter(Mandatory=$true)][string]$Key
    )
    if ($null -eq $Report) { return '' }
    if ($Report -is [System.Collections.IDictionary]) {
        if ($Report.Contains($Key)) { return [string]$Report[$Key] }
        return ''
    }
    $prop = $Report.PSObject.Properties[$Key]
    if ($null -ne $prop) { return [string]$prop.Value }
    return ''
}

function Hash([string]$path) {
    if ([string]::IsNullOrWhiteSpace($path)) { return '' }
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return '' }
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash.ToLowerInvariant()
}

function Convert-One(
    [string]$tag, [string]$inputPath, [string]$outputPath, [string]$pssPath, [string]$reportPath,
    [string]$logPath, [string]$summaryPath
) {
    # Do not use $input as a parameter name. $input is an automatic PowerShell
    # variable and can resolve as an empty enumerator inside a function.
    if ([string]::IsNullOrWhiteSpace($inputPath) -or
        -not (Test-Path -LiteralPath $inputPath -PathType Leaf)) {
        return [pscustomobject]@{OK=$false; ExitCode=''; Error='input missing'; Summary=$null; Report=@{}}
    }
    foreach ($pathToRemove in @($outputPath,$pssPath,$reportPath,$logPath,$summaryPath)) {
        if (-not [string]::IsNullOrWhiteSpace($pathToRemove)) {
            if (Test-Path -LiteralPath $pathToRemove) {
                Remove-Item -LiteralPath $pathToRemove -Force
            }
        }
    }

    $r = Invoke-Capture $down @($inputPath,'-o',$outputPath,'--target-version','40','--pss-output',$pssPath,'--conversion-report',$reportPath) $logPath
    if ($r.ExitCode -ne 0 -or
        [string]::IsNullOrWhiteSpace($outputPath) -or
        -not (Test-Path -LiteralPath $outputPath -PathType Leaf)) {
        return [pscustomobject]@{OK=$false; ExitCode=$r.ExitCode; Error=(First-Error $r.Text); Summary=$null; Report=(Read-Report $reportPath)}
    }
    try {
        $s = Get-Summary $outputPath $summaryPath
        return [pscustomobject]@{OK=$true; ExitCode=0; Error=''; Summary=$s; Report=(Read-Report $reportPath)}
    } catch {
        return [pscustomobject]@{OK=$false; ExitCode=1; Error=$_.Exception.Message; Summary=$null; Report=(Read-Report $reportPath)}
    }
}

$files = @(Get-ChildItem -LiteralPath $V50Dir -Filter '*.4607' -File | Sort-Object Name)
if ($files.Count -eq 0) {
    Write-Error "no plain V50 files found in $V50Dir"
    exit 2
}

$statusRows = New-Object System.Collections.Generic.List[object]
$cmpRows = New-Object System.Collections.Generic.List[object]
$complete=0
$partial=0

$index=0
foreach ($f in $files) {
    $index++
    $name=$f.Name
    $base=$f.BaseName
    Write-Host ("[{0}/{1}] {2}" -f $index,$files.Count,$name)

    $v40 = Join-Path $V40Dir $name
    $hrIn = Join-Path $V50HRDir $name
    $xIn = Join-Path $V504774Dir $name

    $plainOut = Join-Path $dirs.Plain40 $name
    $hrOut = Join-Path $dirs.HR40 $name
    $xOut = Join-Path $dirs.X40 $name

    $plainPss = Join-Path (Join-Path $dirs.PSS 'plain') ($name + '.pss.utf8')
    $hrPss = Join-Path (Join-Path $dirs.PSS 'HR') ($name + '.pss.utf8')
    $xPss = Join-Path (Join-Path $dirs.PSS '4774') ($name + '.pss.utf8')

    $plainRep = Join-Path (Join-Path $dirs.Reports 'plain') ($name + '.conversion.txt')
    $hrRep = Join-Path (Join-Path $dirs.Reports 'HR') ($name + '.conversion.txt')
    $xRep = Join-Path (Join-Path $dirs.Reports '4774') ($name + '.conversion.txt')

    $plainLog = Join-Path (Join-Path $dirs.Logs 'plain') ($name + '.txt')
    $hrLog = Join-Path (Join-Path $dirs.Logs 'HR') ($name + '.txt')
    $xLog = Join-Path (Join-Path $dirs.Logs '4774') ($name + '.txt')

    $plainSum = Join-Path (Join-Path $dirs.Summ 'plain') ($name + '.summary.txt')
    $hrSum = Join-Path (Join-Path $dirs.Summ 'HR') ($name + '.summary.txt')
    $xSum = Join-Path (Join-Path $dirs.Summ '4774') ($name + '.summary.txt')
    $baseSum = Join-Path (Join-Path $dirs.Summ 'baseline') ($name + '.summary.txt')

    $baseline=$null
    $baselineErr=''
    if (Test-Path -LiteralPath $v40 -PathType Leaf) {
        try { $baseline = Get-Summary $v40 $baseSum } catch { $baselineErr=$_.Exception.Message }
    } else { $baselineErr='V40 baseline missing' }

    $p = Convert-One 'plain' $f.FullName $plainOut $plainPss $plainRep $plainLog $plainSum
    $h = Convert-One 'HR' $hrIn $hrOut $hrPss $hrRep $hrLog $hrSum
    $x = Convert-One '4774' $xIn $xOut $xPss $xRep $xLog $xSum

    # Use PSCustomObjects here rather than nested arrays. PowerShell can
    # enumerate/flatten nested arrays in a pipeline context, which caused
    # individual elements to be treated as $item and produced an empty
    # LiteralPath on the first file.
    $variantResults = @(
        [pscustomobject]@{ Tag='plain'; Result=$p; Input=$f.FullName; Output=$plainOut; Report=$plainRep; PSS=$plainPss },
        [pscustomobject]@{ Tag='HR';    Result=$h; Input=$hrIn;      Output=$hrOut;    Report=$hrRep;    PSS=$hrPss },
        [pscustomobject]@{ Tag='4774';  Result=$x; Input=$xIn;      Output=$xOut;     Report=$xRep;     PSS=$xPss }
    )

    foreach ($item in $variantResults) {
        $tag=$item.Tag
        $r=$item.Result
        $inputExists = (-not [string]::IsNullOrWhiteSpace($item.Input)) -and
                       (Test-Path -LiteralPath $item.Input -PathType Leaf)

        $statusRows.Add([pscustomobject][ordered]@{
            file=$name
            variant=$tag
            input_exists=$inputExists
            conversion_ok=$r.OK
            exit_code=$r.ExitCode
            error=$r.Error
            output=$item.Output
            conversion_report=$item.Report
            pss_companion=$item.PSS
            packet_security_segments_dropped=(Get-ReportValue -Report $r.Report -Key 'packet_security_segments_dropped')
            unique_pss_preserved=(Get-ReportValue -Report $r.Report -Key 'unique_packet_security_representations_preserved')
            hrr_segments_dropped=(Get-ReportValue -Report $r.Report -Key 'hrr_segments_dropped')
            maritime_mode_segments_dropped=(Get-ReportValue -Report $r.Report -Key 'maritime_mode_segments_dropped')
            mission_reference_dates_reconstructed=(Get-ReportValue -Report $r.Report -Key 'mission_reference_dates_reconstructed')
            dwells_reencoded=(Get-ReportValue -Report $r.Report -Key 'dwells_reencoded')
            target_reports_reencoded=(Get-ReportValue -Report $r.Report -Key 'target_reports_reencoded')
            height_precision_reductions=(Get-ReportValue -Report $r.Report -Key 'height_precision_reductions')
            snr_precision_reductions=(Get-ReportValue -Report $r.Report -Key 'snr_precision_reductions')
            rcs_precision_reductions=(Get-ReportValue -Report $r.Report -Key 'rcs_precision_reductions')
        })
    }

    $allOK = ($null -ne $baseline -and $p.OK -and $h.OK -and $x.OK)
    if ($allOK) { $complete++ } else { $partial++ }

    $bp = if($null -ne $baseline){$baseline.Packets}else{''}
    $bd = if($null -ne $baseline){$baseline.Dwells}else{''}
    $bt = if($null -ne $baseline){$baseline.Targets}else{''}
    if ($null -ne $baseline) {
        $baselineSegmentMap = Parse-Segments $baseline.Segments
        $bs = Segment-Signature $baselineSegmentMap $true
    } else {
        $bs = ''
    }

    function Match-Baseline($s) {
        if ($null -eq $baseline -or $null -eq $s) { return $false }
        $segmentMap = Parse-Segments $s.Segments
        $sig = Segment-Signature $segmentMap $true
        return ($baseline.Packets -eq $s.Packets -and $baseline.Dwells -eq $s.Dwells -and $baseline.Targets -eq $s.Targets -and $bs -eq $sig)
    }

    $hb=Hash $v40; $hp=Hash $plainOut; $hh=Hash $hrOut; $hx=Hash $xOut

    $cmpRows.Add([pscustomobject][ordered]@{
        file=$name
        complete_set=$allOK
        baseline_error=$baselineErr
        baseline_bytes=if($null -ne $baseline){$baseline.Bytes}else{''}
        plain_down_bytes=if($p.Summary){$p.Summary.Bytes}else{''}
        hr_down_bytes=if($h.Summary){$h.Summary.Bytes}else{''}
        x4774_down_bytes=if($x.Summary){$x.Summary.Bytes}else{''}
        baseline_packets=$bp
        baseline_dwells=$bd
        baseline_targets=$bt
        baseline_segments=if($null -ne $baseline){$baseline.Segments}else{''}
        plain_structural_match=(Match-Baseline $p.Summary)
        hr_structural_match=(Match-Baseline $h.Summary)
        x4774_structural_match=(Match-Baseline $x.Summary)
        baseline_sha256=$hb
        plain_down_sha256=$hp
        hr_down_sha256=$hh
        x4774_down_sha256=$hx
        plain_byte_exact_to_baseline=([bool]($hb -and $hp -and $hb -eq $hp))
        hr_byte_exact_to_baseline=([bool]($hb -and $hh -and $hb -eq $hh))
        x4774_byte_exact_to_baseline=([bool]($hb -and $hx -and $hb -eq $hx))
        all_downconverted_variants_byte_identical=([bool]($hp -and $hh -and $hx -and $hp -eq $hh -and $hp -eq $hx))
        plain_pss_unique=(Get-ReportValue -Report $p.Report -Key 'unique_packet_security_representations_preserved')
        hr_pss_unique=(Get-ReportValue -Report $h.Report -Key 'unique_packet_security_representations_preserved')
        x4774_pss_unique=(Get-ReportValue -Report $x.Report -Key 'unique_packet_security_representations_preserved')
        plain_hrr_dropped=(Get-ReportValue -Report $p.Report -Key 'hrr_segments_dropped')
        hr_hrr_dropped=(Get-ReportValue -Report $h.Report -Key 'hrr_segments_dropped')
        x4774_hrr_dropped=(Get-ReportValue -Report $x.Report -Key 'hrr_segments_dropped')
        plain_height_precision_reductions=(Get-ReportValue -Report $p.Report -Key 'height_precision_reductions')
        plain_snr_precision_reductions=(Get-ReportValue -Report $p.Report -Key 'snr_precision_reductions')
        plain_rcs_precision_reductions=(Get-ReportValue -Report $p.Report -Key 'rcs_precision_reductions')
        plain_error=$p.Error
        hr_error=$h.Error
        x4774_error=$x.Error
    })
}

$statusRows | Export-Csv -LiteralPath $statusCsv -NoTypeInformation -Encoding UTF8
$cmpRows | Export-Csv -LiteralPath $comparisonCsv -NoTypeInformation -Encoding UTF8

"" | Add-Content -LiteralPath $runLog
"Completed: $(Get-Date -Format o)" | Add-Content -LiteralPath $runLog
"Input plain V50 files: $($files.Count)" | Add-Content -LiteralPath $runLog
"Complete three-variant down-conversion sets: $complete" | Add-Content -LiteralPath $runLog
"Partial/error sets: $partial" | Add-Content -LiteralPath $runLog
"Status CSV: $statusCsv" | Add-Content -LiteralPath $runLog
"Comparison CSV: $comparisonCsv" | Add-Content -LiteralPath $runLog

Write-Host ""
Write-Host "============================================================================"
Write-Host "Down-conversion analysis complete"
Write-Host ("Plain V50 inputs                         : {0}" -f $files.Count)
Write-Host ("Complete three-variant down-convert sets : {0}" -f $complete)
Write-Host ("Partial/error sets                       : {0}" -f $partial)
Write-Host ("Status CSV                               : {0}" -f $statusCsv)
Write-Host ("Comparison CSV                           : {0}" -f $comparisonCsv)
Write-Host ("Run log                                  : {0}" -f $runLog)
Write-Host "============================================================================"

if ($partial -gt 0) { exit 1 }
exit 0
