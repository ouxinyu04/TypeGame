param(
    [string]$BuildBin = "",
    [string]$InputJson = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($BuildBin)) {
    $BuildBin = Join-Path $repoRoot "build\bin"
}

if ([string]::IsNullOrWhiteSpace($InputJson)) {
    $InputJson = Join-Path $repoRoot "input.json"
}

$testExe = Join-Path $BuildBin "TypeGame07_Tests.exe"
$gameExe = Join-Path $BuildBin "TypeGame07.exe"

if (!(Test-Path -LiteralPath $testExe)) {
    throw "Test executable not found: $testExe"
}

if (!(Test-Path -LiteralPath $gameExe)) {
    throw "Game executable not found: $gameExe"
}

if (!(Test-Path -LiteralPath $InputJson)) {
    throw "Input JSON not found: $InputJson"
}

$passCount = 0
$failCount = 0

& $testExe | Out-Null
if ($LASTEXITCODE -eq 0) {
    $passCount++
} else {
    $failCount++
}

foreach ($gameName in @("apple", "space")) {
    $outputJson = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_${gameName}_result.json"
    Remove-Item -LiteralPath $outputJson -ErrorAction SilentlyContinue

    & $gameExe $gameName --test --input $InputJson --output $outputJson | Out-Null
    if ($LASTEXITCODE -ne 0) {
        $failCount++
        continue
    }

    try {
        $result = Get-Content -LiteralPath $outputJson -Raw | ConvertFrom-Json
        if ($null -ne $result.passCount -and $null -ne $result.failCount -and $result.failCount -eq 0) {
            $passCount++
        } else {
            $failCount++
        }
    } catch {
        $failCount++
    }
}

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"

if ($failCount -gt 0) {
    exit 1
}
