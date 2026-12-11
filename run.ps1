<#
.SYNOPSIS
    One command: check (host unit tests) -> build (3DS .3dsx) -> run (Azahar).

.EXAMPLE
    .\run.ps1                 # test, build, launch in Azahar
    .\run.ps1 -TestsOnly      # host unit tests only (no devkitPro, no emulator)
    .\run.ps1 -SkipTests      # build + launch only
    .\run.ps1 -NoRun          # test + build, don't launch
    .\run.ps1 -DebugBuild     # DEBUG=1 build (-Og, debug libctru/citro3d)
    .\run.ps1 -Clean          # make clean + wipe host test build first
#>
param(
    [switch]$TestsOnly,
    [switch]$SkipTests,
    [switch]$NoRun,
    [switch]$DebugBuild,
    [switch]$Clean
)

# 'Continue', not 'Stop': compilers write warnings to stderr, and Windows PowerShell would turn those
# into terminating errors. Failures are caught explicitly through $LASTEXITCODE below.
$ErrorActionPreference = 'Continue'
$Root = $PSScriptRoot
$HostBuild = Join-Path $Root 'build-host'
$Target = 'AlphaCraft'

function Write-Step($msg) { Write-Host "`n==> $msg" -ForegroundColor Cyan }
function Fail($msg) { Write-Host "`nERROR: $msg" -ForegroundColor Red; exit 1 }
# Native Windows tools only: devkitPro's msys2 puts its own cmake/gcc on PATH, which mangle Windows paths.
function Find-Exe($name) {
    Get-Command $name -All -CommandType Application -ErrorAction SilentlyContinue |
        Where-Object { $_.Source -notmatch '\\(msys2|msys64|Git)\\(usr|mingw\d*)\\bin\\' } |
        Select-Object -First 1 -ExpandProperty Source
}

# ---------------------------------------------------------------- locate tools
# Pick up tools installed since this terminal opened (winget etc. only update the registry PATH).
$regPath = [Environment]::GetEnvironmentVariable('PATH', 'Machine') + ';' + [Environment]::GetEnvironmentVariable('PATH', 'User')
foreach ($p in $regPath -split ';') { if ($p -and ($env:PATH -split ';') -notcontains $p) { $env:PATH += ";$p" } }
$DevkitPro = if ($env:DEVKITPRO -and (Test-Path $env:DEVKITPRO)) { $env:DEVKITPRO } else { 'C:\devkitPro' }
$MsysBash = Join-Path $DevkitPro 'msys2\usr\bin\bash.exe'

$Azahar = Get-ChildItem (Split-Path $Root -Parent) -Directory -Filter 'azahar*' -ErrorAction SilentlyContinue |
    ForEach-Object { Join-Path $_.FullName 'azahar.exe' } | Where-Object { Test-Path $_ } | Select-Object -First 1

if ($TestsOnly -and $SkipTests) { Fail '-TestsOnly and -SkipTests cancel each other out' }
if ($TestsOnly) { $NoRun = $true }

$missing = @()
if (-not $TestsOnly -and -not (Test-Path $MsysBash)) { $missing += "devkitPro not found at $DevkitPro. Install it (with the 3DS Development group) from https://github.com/devkitPro/installer/releases" }
if (-not $NoRun -and -not $Azahar) { $missing += "Azahar not found in $(Split-Path $Root -Parent)\azahar*\azahar.exe" }
if (-not $SkipTests -and -not (Find-Exe cmake)) { $missing += "cmake not on PATH (winget install Kitware.CMake Ninja-build.Ninja), or pass -SkipTests" }
if ($missing) { Fail ($missing -join "`n       ") }

# ---------------------------------------------------------------- 1. check
if (-not $SkipTests) {
    Write-Step 'Check: host unit tests (source/core)'
    $Cmake = Find-Exe cmake
    $Ctest = Join-Path (Split-Path $Cmake) 'ctest.exe'
    if ($Clean -and (Test-Path $HostBuild)) { Remove-Item -Recurse -Force $HostBuild }

    $cfg = @('-S', $Root, '-B', $HostBuild)
    if (-not (Test-Path (Join-Path $HostBuild 'CMakeCache.txt'))) {
        $Ninja = Find-Exe ninja
        if ($Ninja) { $cfg += @('-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM=$Ninja") }
        # No gcc/clang installed? Use zig as the host C compiler (it ships clang + UBSan runtime).
        if (-not (Find-Exe gcc) -and -not (Find-Exe clang) -and (Find-Exe zig)) {
            $shims = Join-Path $HostBuild 'zig-shims'
            New-Item -ItemType Directory -Force $shims | Out-Null
            Set-Content (Join-Path $shims 'zig-ar.cmd') '@zig ar %*' -Encoding ascii
            Set-Content (Join-Path $shims 'zig-ranlib.cmd') '@zig ranlib %*' -Encoding ascii
            $env:CC = 'zig cc'
            $cfg += @("-DCMAKE_AR=$shims\zig-ar.cmd", "-DCMAKE_RANLIB=$shims\zig-ranlib.cmd")
        }
    }
    & $Cmake @cfg;                                       if ($LASTEXITCODE) { Fail 'cmake configure failed' }
    & $Cmake --build $HostBuild;                         if ($LASTEXITCODE) { Fail 'host test build failed' }
    & $Ctest --test-dir $HostBuild --output-on-failure;  if ($LASTEXITCODE) { Fail 'unit tests failed' }
    if ($TestsOnly) { Write-Host "`nDone." -ForegroundColor Green; exit 0 }
}

# ---------------------------------------------------------------- 2. build
Write-Step "Build: $Target.3dsx (devkitPro)"
$msysRoot = '/' + $Root.Substring(0, 1).ToLower() + ($Root.Substring(2) -replace '\\', '/')
$debugFlag = if ($DebugBuild) { 'DEBUG=1' } else { '' }
$jobs = [Environment]::ProcessorCount
$cmd = "export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; cd '$msysRoot' && "
if ($Clean) { $cmd += "make clean $debugFlag && " }
$cmd += "make -j$jobs $debugFlag"
& $MsysBash -lc $cmd
if ($LASTEXITCODE) { Fail '3DS build failed' }

$Output = Join-Path $Root "$Target.3dsx"
if (-not (Test-Path $Output)) { Fail "build finished but $Output is missing" }

# ---------------------------------------------------------------- 3. run
if (-not $NoRun) {
    Write-Step "Run: Azahar -> $Target.3dsx"
    Get-Process azahar -ErrorAction SilentlyContinue | Stop-Process -Force   # restart cleanly on re-run
    Start-Process -FilePath $Azahar -ArgumentList "`"$Output`"" -WorkingDirectory (Split-Path $Azahar)
}

Write-Host "`nDone." -ForegroundColor Green
