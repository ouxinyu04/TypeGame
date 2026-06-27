param(
    [string]$ClangTidy = "clang-tidy",
    [string]$BuildDir = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "tool_locator.ps1")

if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $repoRoot "build"
}

$passCount = 0
$failCount = 0

function Get-SourceFiles {
    $extensions = @(".c", ".cc", ".cpp", ".cxx")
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

function Get-VcpkgIncludeArgs {
    $cacheFile = Join-Path $BuildDir "CMakeCache.txt"
    $includeArgs = @()

    if (!(Test-Path -LiteralPath $cacheFile)) {
        return $includeArgs
    }

    $qtCoreLine = Select-String -LiteralPath $cacheFile -Pattern "^Qt5Core_DIR:PATH=(.+)$" | Select-Object -First 1
    if ($null -eq $qtCoreLine) {
        return $includeArgs
    }

    $qtCoreDir = $qtCoreLine.Matches[0].Groups[1].Value -replace "/", "\"
    $tripletRoot = $qtCoreDir -replace "\\share\\cmake\\Qt5Core$", ""
    $includeRoot = Join-Path $tripletRoot "include"
    $qtIncludeRoot = Join-Path $includeRoot "qt5"

    foreach ($path in @(
        $includeRoot,
        $qtIncludeRoot,
        (Join-Path $qtIncludeRoot "QtCore"),
        (Join-Path $qtIncludeRoot "QtGui"),
        (Join-Path $qtIncludeRoot "QtWidgets"),
        (Join-Path $qtIncludeRoot "QtMultimedia"),
        (Join-Path $qtIncludeRoot "QtNetwork")
    )) {
        if (Test-Path -LiteralPath $path) {
            $includeArgs += "-I$path"
        }
    }

    return $includeArgs
}

$toolPath = Resolve-TypeGameClangTool -ToolName "clang-tidy" -RequestedPath $ClangTidy
if ([string]::IsNullOrWhiteSpace($toolPath)) {
    Write-Output "clang-tidy not found. $(Get-TypeGameClangToolHint)"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

$files = @(Get-SourceFiles)

if ($files.Count -eq 0) {
    Write-Output "source files not found"
    Write-Output "pass count: 0"
    Write-Output "fail count: 1"
    exit 1
}

$compileCommands = Join-Path $BuildDir "compile_commands.json"
$hasCompileCommands = Test-Path -LiteralPath $compileCommands

$fallbackArgs = @(
    "-std=c++17",
    "-DQT_CORE_LIB",
    "-DQT_GUI_LIB",
    "-DQT_WIDGETS_LIB",
    "-DQT_MULTIMEDIA_LIB",
    "-DQT_NETWORK_LIB",
    "-I$repoRoot",
    "-I$(Join-Path $repoRoot "common")",
    "-I$(Join-Path $repoRoot "controller")",
    "-I$(Join-Path $repoRoot "games")",
    "-I$(Join-Path $repoRoot "model")"
) + (Get-VcpkgIncludeArgs)

foreach ($file in $files) {
    if ($hasCompileCommands) {
        $exitCode = Invoke-TypeGameNativeQuiet -FilePath $toolPath -ArgumentList @("--quiet", "-p", $BuildDir, $file.FullName)
    } else {
        $clangTidyArgs = @("--quiet", $file.FullName, "--") + $fallbackArgs
        $exitCode = Invoke-TypeGameNativeQuiet -FilePath $toolPath -ArgumentList $clangTidyArgs
    }

    if ($exitCode -eq 0) {
        $passCount++
    } else {
        $failCount++
    }
}

Write-Output "pass count: $passCount"
Write-Output "fail count: $failCount"

if ($failCount -gt 0) {
    exit 1
}
