$TypeGameToolLocatorRoot = Split-Path -Parent $PSScriptRoot

function Resolve-TypeGameCommandPath {
    param(
        [string]$CommandName
    )

    if ([string]::IsNullOrWhiteSpace($CommandName)) {
        return $null
    }

    if (Test-Path -LiteralPath $CommandName) {
        return (Resolve-Path -LiteralPath $CommandName).Path
    }

    $command = Get-Command $CommandName -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $command) {
        return $command.Source
    }

    return $null
}

function Get-TypeGameAncestorDirs {
    $dirs = @()
    $current = Get-Item -LiteralPath $TypeGameToolLocatorRoot

    while ($null -ne $current) {
        $dirs += $current.FullName
        $current = $current.Parent
    }

    return $dirs | Sort-Object -Unique
}

function Get-TypeGameVsLlvmCandidates {
    param(
        [string]$ExecutableName
    )

    $candidates = @()
    $programRoots = @($env:ProgramFiles, ${env:ProgramFiles(x86)}) |
        Where-Object { ![string]::IsNullOrWhiteSpace($_) } |
        Sort-Object -Unique
    $versions = @("2022", "2019")
    $editions = @("Community", "Professional", "Enterprise", "BuildTools", "Preview")

    foreach ($root in $programRoots) {
        foreach ($version in $versions) {
            foreach ($edition in $editions) {
                $base = Join-Path $root "Microsoft Visual Studio\$version\$edition\VC\Tools\Llvm"
                $candidates += Join-Path $base "x64\bin\$ExecutableName"
                $candidates += Join-Path $base "bin\$ExecutableName"
            }
        }

        $candidates += Join-Path $root "LLVM\bin\$ExecutableName"
    }

    return $candidates
}

function Get-TypeGameVcpkgCandidates {
    param(
        [string]$ExecutableName
    )

    $vcpkgRoots = @()

    if (![string]::IsNullOrWhiteSpace($env:VCPKG_ROOT)) {
        $vcpkgRoots += $env:VCPKG_ROOT
    }

    foreach ($dir in Get-TypeGameAncestorDirs) {
        $vcpkgRoots += Join-Path $dir "vcpkg"
        $vcpkgRoots += Join-Path $dir "thirdparty_install\vcpkg"
    }

    $vcpkgRoots = $vcpkgRoots |
        Where-Object { ![string]::IsNullOrWhiteSpace($_) -and (Test-Path -LiteralPath $_) } |
        Sort-Object -Unique

    $candidates = @()
    foreach ($root in $vcpkgRoots) {
        $installedRoot = Join-Path $root "installed"
        if (!(Test-Path -LiteralPath $installedRoot)) {
            continue
        }

        foreach ($triplet in Get-ChildItem -LiteralPath $installedRoot -Directory -ErrorAction SilentlyContinue) {
            $candidates += Join-Path $triplet.FullName "tools\llvm\$ExecutableName"
            $candidates += Join-Path $triplet.FullName "tools\clang\$ExecutableName"
            $candidates += Join-Path $triplet.FullName "bin\$ExecutableName"
        }
    }

    return $candidates
}

function Resolve-TypeGameClangTool {
    param(
        [string]$ToolName,
        [string]$RequestedPath = ""
    )

    $exeName = if ($ToolName.EndsWith(".exe")) { $ToolName } else { "$ToolName.exe" }

    if (![string]::IsNullOrWhiteSpace($RequestedPath) -and $RequestedPath -ne $ToolName) {
        $requested = Resolve-TypeGameCommandPath -CommandName $RequestedPath
        if (![string]::IsNullOrWhiteSpace($requested)) {
            return $requested
        }
    }

    $fromPath = Resolve-TypeGameCommandPath -CommandName $ToolName
    if (![string]::IsNullOrWhiteSpace($fromPath)) {
        return $fromPath
    }

    $candidates = @()
    $candidates += Get-TypeGameVsLlvmCandidates -ExecutableName $exeName
    $candidates += Get-TypeGameVcpkgCandidates -ExecutableName $exeName

    foreach ($candidate in ($candidates | Sort-Object -Unique)) {
        if (Test-Path -LiteralPath $candidate) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }

    return $null
}

function Resolve-TypeGameOpenCppCoverage {
    param(
        [string]$RequestedPath = "OpenCppCoverage"
    )

    if (![string]::IsNullOrWhiteSpace($RequestedPath) -and $RequestedPath -ne "OpenCppCoverage") {
        $requested = Resolve-TypeGameCommandPath -CommandName $RequestedPath
        if (![string]::IsNullOrWhiteSpace($requested)) {
            return $requested
        }
    }

    $fromPath = Resolve-TypeGameCommandPath -CommandName "OpenCppCoverage"
    if (![string]::IsNullOrWhiteSpace($fromPath)) {
        return $fromPath
    }

    $candidates = @()
    $programRoots = @($env:ProgramFiles, ${env:ProgramFiles(x86)}) |
        Where-Object { ![string]::IsNullOrWhiteSpace($_) } |
        Sort-Object -Unique

    foreach ($root in $programRoots) {
        $candidates += Join-Path $root "OpenCppCoverage\OpenCppCoverage.exe"
    }

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }

    return $null
}

function Get-TypeGameClangToolHint {
    "Searched PATH, Visual Studio LLVM, standalone LLVM, and vcpkg LLVM. Install LLVM or add the tool directory to PATH."
}

function Get-TypeGameOpenCppCoverageHint {
    "Searched PATH and Program Files OpenCppCoverage folders. Install OpenCppCoverage or add OpenCppCoverage.exe to PATH."
}

function Invoke-TypeGameNativeQuiet {
    param(
        [string]$FilePath,
        [string[]]$ArgumentList = @()
    )

    $tempId = [System.Guid]::NewGuid().ToString("N")
    $stdoutPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_tool_${tempId}.out"
    $stderrPath = Join-Path ([System.IO.Path]::GetTempPath()) "typegame07_tool_${tempId}.err"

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
