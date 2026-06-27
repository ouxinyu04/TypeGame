param(
    [int]$Iterations = 20,
    [ValidateSet("apple", "space", "all")]
    [string]$Mode = "all",
    [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$gameExe = Join-Path $repoRoot "build\bin\TypeGame07.exe"
$inputJson = Join-Path $repoRoot "input.json"
$outputDir = Join-Path $repoRoot "reports\benchmark"

$passCount = 0
$failCount = 0

function Invoke-GameCli {
    param(
        [string]$GameMode,
        [string]$ResultJson
    )

    $tempId = [System.Guid]::NewGuid().ToString("N")
    $stdoutPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_benchmark_${tempId}.out"
    $stderrPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_benchmark_${tempId}.err"

    try {
        $watch = [System.Diagnostics.Stopwatch]::StartNew()
        $process = Start-Process `
            -FilePath $gameExe `
            -ArgumentList @($GameMode, "--test", "--input", $inputJson, "--output", $ResultJson) `
            -NoNewWindow `
            -Wait `
            -PassThru `
            -RedirectStandardOutput $stdoutPath `
            -RedirectStandardError $stderrPath
        $watch.Stop()

        if ($process.ExitCode -ne 0) {
            throw "$GameMode CLI failed."
        }

        if (!(Test-Path -LiteralPath $ResultJson)) {
            throw "$GameMode result JSON not found."
        }

        $result = Get-Content -LiteralPath $ResultJson -Raw | ConvertFrom-Json
        if ($null -eq $result.failCount -or $result.failCount -ne 0) {
            throw "$GameMode result failed."
        }

        return $watch.Elapsed.TotalMilliseconds
    } finally {
        Remove-Item -LiteralPath $stdoutPath, $stderrPath -ErrorAction SilentlyContinue
    }
}

function New-StatsObject {
    param(
        [string]$GameMode,
        [double[]]$DurationsMs,
        [string]$Timestamp
    )

    $sorted = @($DurationsMs | Sort-Object)
    $p95Index = [Math]::Ceiling($sorted.Count * 0.95) - 1
    if ($p95Index -lt 0) {
        $p95Index = 0
    }
    if ($p95Index -ge $sorted.Count) {
        $p95Index = $sorted.Count - 1
    }

    [PSCustomObject]@{
        mode = $GameMode
        timestamp = $Timestamp
        iterations = $DurationsMs.Count
        min_ms = [Math]::Round($sorted[0], 2)
        max_ms = [Math]::Round($sorted[$sorted.Count - 1], 2)
        avg_ms = [Math]::Round((($DurationsMs | Measure-Object -Average).Average), 2)
        p95_ms = [Math]::Round($sorted[$p95Index], 2)
    }
}

if ($Iterations -le 0) {
    Write-Output "Iterations must be greater than 0"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

if (!(Test-Path -LiteralPath $gameExe)) {
    Write-Output "TypeGame07.exe not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

if (!(Test-Path -LiteralPath $inputJson)) {
    Write-Output "input.json not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

New-Item -ItemType Directory -Path $outputDir -Force | Out-Null

$modes = if ($Mode -eq "all") { @("apple", "space") } else { @($Mode) }
$timestamp = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
$results = @()

foreach ($gameMode in $modes) {
    try {
        $durations = @()
        for ($i = 1; $i -le $Iterations; ++$i) {
            $resultJson = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_benchmark_${gameMode}_${i}.json"
            Remove-Item -LiteralPath $resultJson -ErrorAction SilentlyContinue
            $durations += Invoke-GameCli -GameMode $gameMode -ResultJson $resultJson
            Remove-Item -LiteralPath $resultJson -ErrorAction SilentlyContinue
        }

        $results += New-StatsObject -GameMode $gameMode -DurationsMs $durations -Timestamp $timestamp
        $passCount++
    } catch {
        $failCount++
    }
}

$safeMode = $Mode.ToLowerInvariant()
$safeTimestamp = $timestamp -replace "[:]", ""
$resultFile = Join-Path $outputDir "cli_benchmark_${safeMode}_${Configuration}_${safeTimestamp}.json"

[PSCustomObject]@{
    timestamp = $timestamp
    configuration = $Configuration
    requested_mode = $Mode
    iterations = $Iterations
    results = $results
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $resultFile -Encoding UTF8

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"
Write-Output "output: $resultFile"

if ($failCount -gt 0) {
    exit 1
}
