param(
    [string]$ClangFormat = "clang-format"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "tool_locator.ps1")

$passCount = 0
$failCount = 0

function Get-CheckedFiles {
    $extensions = @(".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx")
    $dirs = @("common", "controller", "games", "model", "ui", "tests")
    $files = @()

    foreach ($dir in $dirs) {
        $path = Join-Path $repoRoot $dir
        if (Test-Path -LiteralPath $path) {
            $files += Get-ChildItem -LiteralPath $path -Recurse -File |
                Where-Object { $extensions -contains $_.Extension.ToLowerInvariant() }
        }
    }

    $mainCpp = Join-Path $repoRoot "main.cpp"
    if (Test-Path -LiteralPath $mainCpp) {
        $files += Get-Item -LiteralPath $mainCpp
    }

    return $files | Sort-Object FullName -Unique
}

$toolPath = Resolve-TypeGameClangTool -ToolName "clang-format" -RequestedPath $ClangFormat
if ([string]::IsNullOrWhiteSpace($toolPath)) {
    Write-Output "clang-format not found. $(Get-TypeGameClangToolHint)"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

$files = @(Get-CheckedFiles)

if ($files.Count -eq 0) {
    Write-Output "source files not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

$formatArgs = @("--dry-run", "--Werror") + @($files | ForEach-Object { $_.FullName })
$exitCode = Invoke-TypeGameNativeQuiet -FilePath $toolPath -ArgumentList $formatArgs
if ($exitCode -eq 0) {
    $passCount++
} else {
    $failCount++
}

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"

if ($failCount -gt 0) {
    exit 1
}
