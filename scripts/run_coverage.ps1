param(
    [string]$Configuration = "Debug",
    [string]$OutputDir = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "tool_locator.ps1")

if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $repoRoot "reports\coverage"
} elseif (![System.IO.Path]::IsPathRooted($OutputDir)) {
    $OutputDir = Join-Path $repoRoot $OutputDir
}

$buildBin = Join-Path $repoRoot "build\bin"
$testExe = Join-Path $buildBin "TypeGame07_Tests.exe"
$gameExe = Join-Path $buildBin "TypeGame07.exe"
$inputJson = Join-Path $repoRoot "input.json"
$summaryPath = Join-Path $OutputDir "coverage_summary.json"

$passCount = 0
$failCount = 0
$timestamp = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")

function Resolve-OpenCppCoverage {
    Resolve-TypeGameOpenCppCoverage
}

function Write-CoverageSummary {
    param(
        [string]$Tool,
        [bool]$Success,
        [object[]]$Targets,
        [string]$Message = ""
    )

    [PSCustomObject]@{
        tool = $Tool
        timestamp = $timestamp
        success = $Success
        outputDir = $OutputDir
        configuration = $Configuration
        message = $Message
        targets = $Targets
    } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $summaryPath -Encoding UTF8
}

function Invoke-CoverageTarget {
    param(
        [string]$ToolPath,
        [string]$Name,
        [string]$Program,
        [string[]]$ProgramArgs
    )

    $targetDir = Join-Path $OutputDir $Name
    $resultJson = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_coverage_${Name}.json"
    $logPath = Join-Path $targetDir "coverage.log"

    New-Item -ItemType Directory -Path $targetDir -Force | Out-Null
    Remove-Item -LiteralPath $resultJson -ErrorAction SilentlyContinue

    $coverageArgs = @(
        "--quiet",
        "--sources", (Join-Path $repoRoot "common"),
        "--sources", (Join-Path $repoRoot "controller"),
        "--sources", (Join-Path $repoRoot "games"),
        "--sources", (Join-Path $repoRoot "model"),
        "--sources", (Join-Path $repoRoot "ui"),
        "--excluded_sources", (Join-Path $repoRoot "build"),
        "--excluded_sources", (Join-Path $repoRoot "out"),
        "--excluded_sources", (Join-Path $repoRoot "assets"),
        "--excluded_sources", (Join-Path $repoRoot "translations"),
        "--export_type", "html:$targetDir",
        "--",
        $Program
    ) + $ProgramArgs

    & $ToolPath @coverageArgs > $logPath 2>&1
    $exitCode = $LASTEXITCODE

    $passed = $exitCode -eq 0
    if ($Name -eq "apple" -or $Name -eq "space") {
        if (!(Test-Path -LiteralPath $resultJson)) {
            $passed = $false
        } else {
            $cliResult = Get-Content -LiteralPath $resultJson -Raw | ConvertFrom-Json
            if ($null -eq $cliResult.failCount -or $cliResult.failCount -ne 0) {
                $passed = $false
            }
        }
    }

    Remove-Item -LiteralPath $resultJson -ErrorAction SilentlyContinue

    [PSCustomObject]@{
        name = $Name
        success = $passed
        exitCode = $exitCode
        reportDir = $targetDir
        log = $logPath
    }
}

New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null

$toolPath = Resolve-OpenCppCoverage
if ([string]::IsNullOrWhiteSpace($toolPath)) {
    $message = "OpenCppCoverage not found. $(Get-TypeGameOpenCppCoverageHint)"
    Write-CoverageSummary -Tool "OpenCppCoverage" -Success $false -Targets @() -Message $message
    Write-Output $message
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

if (!(Test-Path -LiteralPath $testExe)) {
    Write-CoverageSummary -Tool "OpenCppCoverage" -Success $false -Targets @() -Message "TypeGame07_Tests.exe not found"
    Write-Output "TypeGame07_Tests.exe not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

if (!(Test-Path -LiteralPath $gameExe)) {
    Write-CoverageSummary -Tool "OpenCppCoverage" -Success $false -Targets @() -Message "TypeGame07.exe not found"
    Write-Output "TypeGame07.exe not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

if (!(Test-Path -LiteralPath $inputJson)) {
    Write-CoverageSummary -Tool "OpenCppCoverage" -Success $false -Targets @() -Message "input.json not found"
    Write-Output "input.json not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

$targets = @()
$targets += Invoke-CoverageTarget -ToolPath $toolPath -Name "gtest" -Program $testExe -ProgramArgs @()
$targets += Invoke-CoverageTarget -ToolPath $toolPath -Name "apple" -Program $gameExe -ProgramArgs @("apple", "--test", "--input", $inputJson, "--output", (Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_coverage_apple.json"))
$targets += Invoke-CoverageTarget -ToolPath $toolPath -Name "space" -Program $gameExe -ProgramArgs @("space", "--test", "--input", $inputJson, "--output", (Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_coverage_space.json"))

foreach ($target in $targets) {
    if ($target.success) {
        $passCount++
    } else {
        $failCount++
    }
}

Write-CoverageSummary -Tool "OpenCppCoverage" -Success ($failCount -eq 0) -Targets $targets

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"
Write-Output "output: $OutputDir"

if ($failCount -gt 0) {
    exit 1
}
