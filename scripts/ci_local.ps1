param(
    [string]$BuildDir = "",
    [string]$BuildBin = "",
    [string]$InputJson = "",
    [string]$Configuration = "Debug",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $repoRoot "build"
}

if ([string]::IsNullOrWhiteSpace($BuildBin)) {
    $BuildBin = Join-Path $repoRoot "build\bin"
}

if ([string]::IsNullOrWhiteSpace($InputJson)) {
    $InputJson = Join-Path $repoRoot "input.json"
}

$testExe = Join-Path $BuildBin "TypeGame07_Tests.exe"
$gameExe = Join-Path $BuildBin "TypeGame07.exe"

$passCount = 0
$failCount = 0

function Invoke-CiStep {
    param(
        [scriptblock]$Step,
        [object[]]$StepArgs = @()
    )

    try {
        & $Step @StepArgs
        $script:passCount++
    } catch {
        $script:failCount++
    }
}

function Invoke-NativeQuiet {
    param(
        [string]$FilePath,
        [string[]]$ArgumentList = @()
    )

    $tempId = [System.Guid]::NewGuid().ToString("N")
    $stdoutPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_ci_${tempId}.out"
    $stderrPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_ci_${tempId}.err"

    try {
        $startInfo = @{
            FilePath = $FilePath
            NoNewWindow = $true
            Wait = $true
            PassThru = $true
            RedirectStandardOutput = $stdoutPath
            RedirectStandardError = $stderrPath
        }

        if ($ArgumentList.Count -gt 0) {
            $startInfo.ArgumentList = $ArgumentList
        }

        $process = Start-Process @startInfo

        return $process.ExitCode
    } finally {
        Remove-Item -LiteralPath $stdoutPath, $stderrPath -ErrorAction SilentlyContinue
    }
}

function Test-JsonResultPassed {
    param(
        [string]$OutputJson
    )

    if (!(Test-Path -LiteralPath $OutputJson)) {
        throw "Output JSON not found."
    }

    $result = Get-Content -LiteralPath $OutputJson -Raw | ConvertFrom-Json
    if ($null -eq $result.passCount -or $null -eq $result.failCount -or $result.failCount -ne 0) {
        throw "CLI JSON result failed."
    }
}

if (!$SkipBuild) {
    Invoke-CiStep {
        $cacheFile = Join-Path $BuildDir "CMakeCache.txt"
        $cmakeCommand = Get-Command cmake -ErrorAction SilentlyContinue

        if ($null -eq $cmakeCommand -or !(Test-Path -LiteralPath $cacheFile)) {
            return
        }

        $exitCode = Invoke-NativeQuiet `
            -FilePath $cmakeCommand.Source `
            -ArgumentList @("--build", $BuildDir, "--target", "TypeGame07", "TypeGame07_Tests", "--config", $Configuration)
        if ($exitCode -ne 0) {
            throw "Build failed."
        }
    }
}

Invoke-CiStep {
    if (!(Test-Path -LiteralPath $testExe)) {
        throw "Test executable not found."
    }
    if (!(Test-Path -LiteralPath $gameExe)) {
        throw "Game executable not found."
    }
    if (!(Test-Path -LiteralPath $InputJson)) {
        throw "Input JSON not found."
    }
}

Invoke-CiStep {
    $exitCode = Invoke-NativeQuiet -FilePath $testExe
    if ($exitCode -ne 0) {
        throw "GTest failed."
    }
}

foreach ($gameName in @("apple", "space")) {
    Invoke-CiStep -Step {
        param(
            [string]$CurrentGameName
        )

        $outputJson = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_ci_${CurrentGameName}_result.json"
        Remove-Item -LiteralPath $outputJson -ErrorAction SilentlyContinue

        $exitCode = Invoke-NativeQuiet `
            -FilePath $gameExe `
            -ArgumentList @($CurrentGameName, "--test", "--input", $InputJson, "--output", $outputJson)
        if ($exitCode -ne 0) {
            throw "$CurrentGameName CLI failed."
        }

        Test-JsonResultPassed -OutputJson $outputJson
    } -StepArgs @($gameName)
}

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"

if ($failCount -gt 0) {
    exit 1
}
