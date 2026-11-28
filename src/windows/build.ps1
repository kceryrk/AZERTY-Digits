<#
.SYNOPSIS
    Builds AZERTY-Digits Windows keyboard layout DLLs (x64, WOW64/x86, ARM64)
    and the standalone Windows GUI Installer using MSVC + Windows SDK.

.EXAMPLE
    .\build.ps1
    .\build.ps1 -Arch x64
    .\build.ps1 -Arch all
#>

[CmdletBinding()]
param(
    [ValidateSet("x64", "arm64", "all")]
    [string]$Arch = "all"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$WinDir     = $PSScriptRoot
$RootDir    = (Resolve-Path (Join-Path $WinDir "..\..")).Path
$LayoutsDir = Join-Path $WinDir "layouts"
$InstDir    = Join-Path $WinDir "installer"
$BuildDir   = Join-Path $WinDir "build"
$DistDir    = Join-Path $WinDir "dist"

function Find-VsDevCmd {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        throw "Visual Studio Build Tools / vswhere.exe not found."
    }
    $installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $installPath) {
        throw "Visual Studio C++ tools not found."
    }
    $devCmd = Join-Path $installPath "Common7\Tools\VsDevCmd.bat"
    if (-not (Test-Path $devCmd)) { throw "VsDevCmd.bat not found at $devCmd" }
    return $devCmd
}

function Invoke-InVsEnv {
    param([string]$DevCmd, [string]$TargetArch, [string]$Command)
    $cmdLine = "`"$DevCmd`" -no_logo -host_arch=amd64 -arch=$TargetArch && $Command"
    & cmd.exe /c $cmdLine
    if ($LASTEXITCODE -ne 0) {
        throw "Build command failed for arch=$TargetArch (exit code $LASTEXITCODE)"
    }
}

$devCmd = Find-VsDevCmd
New-Item -ItemType Directory -Force -Path $BuildDir, $DistDir, (Join-Path $BuildDir "obj") | Out-Null

# Generate app.ico from shared icon PNG
$icoPath = Join-Path $InstDir "app.ico"
$srcPng  = Join-Path $RootDir "src\icons\green-terminal-7.png"
python (Join-Path $InstDir "make_icon.py") $srcPng $icoPath
if ($LASTEXITCODE -ne 0) { throw "Failed to generate app.ico" }

$variants = @(
    @{ Name = "kbdazfr";   Src = "kbd_fr.c"; Id = 1; Defs = "" },
    @{ Name = "kbdazfrd";  Src = "kbd_fr.c"; Id = 2; Defs = "/DOPT_DEGREE" },
    @{ Name = "kbdazfrp";  Src = "kbd_fr.c"; Id = 7; Defs = "/DOPT_PLUS" },
    @{ Name = "kbdazfrdp"; Src = "kbd_fr.c"; Id = 8; Defs = "/DOPT_DEGREE /DOPT_PLUS" },
    @{ Name = "kbdazbe";   Src = "kbd_be.c"; Id = 3; Defs = "" },
    @{ Name = "kbdazbed";  Src = "kbd_be.c"; Id = 4; Defs = "/DOPT_DEGREE" },
    @{ Name = "kbdazbeu";  Src = "kbd_be.c"; Id = 5; Defs = "/DOPT_UNDERSCORE" },
    @{ Name = "kbdazbedu"; Src = "kbd_be.c"; Id = 6; Defs = "/DOPT_DEGREE /DOPT_UNDERSCORE" }
)

function Build-KbdSet {
    param([string]$VsArch, [string]$OutSubdir, [string]$ExtraDefs, [string]$LinkMachine)
    $outDir = Join-Path $BuildDir $OutSubdir
    $objDir = Join-Path $BuildDir "obj\$OutSubdir"
    New-Item -ItemType Directory -Force -Path $outDir, $objDir | Out-Null

    $cmds = @()
    foreach ($v in $variants) {
        $srcFile = Join-Path $LayoutsDir $v.Src
        $rcFile  = Join-Path $LayoutsDir "kbd_res.rc"
        $defFile = Join-Path $LayoutsDir "kbd.def"
        $objFile = Join-Path $objDir "$($v.Name).obj"
        $resFile = Join-Path $objDir "$($v.Name).res"
        $dllFile = Join-Path $outDir "$($v.Name).dll"

        $cmds += "rc /nologo /DLAYOUT_ID=$($v.Id) /fo`"$resFile`" `"$rcFile`""
        $cmds += "cl /nologo /O2 /W3 /GS- /EHa- /GR- /TC $ExtraDefs $($v.Defs) /I`"$LayoutsDir`" /c /Fo`"$objFile`" `"$srcFile`""
        $cmds += "link /nologo /DLL /NOENTRY /NODEFAULTLIB /INCREMENTAL:NO /MANIFEST:NO /MACHINE:$LinkMachine /MERGE:.rdata=.data /MERGE:.bss=.data /IGNORE:4254 /DEF:`"$defFile`" /OUT:`"$dllFile`" `"$objFile`" `"$resFile`""
    }
    Write-Host "=== Building keyboard layout DLLs ($OutSubdir / $VsArch) ===" -ForegroundColor Cyan
    Invoke-InVsEnv -DevCmd $devCmd -TargetArch $VsArch -Command ($cmds -join " && ")
}

function Build-Installer {
    param([string]$VsArch, [string]$OutSubdir, [bool]$IncludeWow64)
    $objDir  = Join-Path $BuildDir "obj\inst_$OutSubdir"
    New-Item -ItemType Directory -Force -Path $objDir | Out-Null

    $rcFile  = Join-Path $InstDir "installer.rc"
    $resFile = Join-Path $objDir "installer.res"
    $exeName = if ($OutSubdir -eq "x64") { "AZERTY-Digits-Installer.exe" } else { "AZERTY-Digits-Installer-$OutSubdir.exe" }
    $exeFile = Join-Path $DistDir $exeName

    $rcDefs = "/DEMBED_DLLS"
    if ($OutSubdir -eq "arm64") {
        $rcDefs += " /DARCH_ARM64"
    }
    if ($IncludeWow64) {
        $rcDefs += " /DEMBED_WOW64_DLLS"
    }

    $rawTag = $env:GITHUB_REF_NAME
    if (-not $rawTag -or -not $rawTag.StartsWith("v")) {
        $gitTag = (& git describe --tags --exact-match 2>$null)
        if ($LASTEXITCODE -eq 0 -and $gitTag) { $rawTag = $gitTag.Trim() }
    }
    $cleanTag = if ($rawTag -and $rawTag.StartsWith("v")) { $rawTag.Substring(1) } else { "1.3.0" }
    Set-Content -Path (Join-Path $objDir "version_tag.h") -Value "#define AZERTY_TAG_STR `"$cleanTag`"" -Encoding ASCII

    $srcs = "`"$InstDir\main.cpp`" `"$InstDir\kbd_manager.cpp`" `"$InstDir\keyboard_preview.cpp`""
    $libs = "comctl32.lib gdiplus.lib gdi32.lib user32.lib shell32.lib advapi32.lib dwmapi.lib winhttp.lib ole32.lib uxtheme.lib"

    $cmds = @(
        "rc /nologo /I`"$InstDir`" $rcDefs /fo`"$resFile`" `"$rcFile`"",
        "cl /nologo /O2 /MT /std:c++17 /utf-8 /EHsc /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /DWINVER=0x0A00 /D_WIN32_WINNT=0x0A00 /I`"$objDir`" /I`"$InstDir`" $srcs `"$resFile`" /Fe`"$exeFile`" /Fo`"$objDir\\`" /link /SUBSYSTEM:WINDOWS /MANIFEST:NO $libs"
    )

    Write-Host "=== Building Windows GUI Installer ($OutSubdir) ===" -ForegroundColor Cyan
    Invoke-InVsEnv -DevCmd $devCmd -TargetArch $VsArch -Command ($cmds -join " && ")

    # Package portable ZIP
    $pkgName = "AZERTY-Digits-Windows-$OutSubdir"
    $pkgDir  = Join-Path $DistDir $pkgName
    if (Test-Path $pkgDir) { Remove-Item -Recurse -Force $pkgDir }
    New-Item -ItemType Directory -Force -Path (Join-Path $pkgDir "layouts\$OutSubdir"), (Join-Path $pkgDir "klc") | Out-Null
    Copy-Item $exeFile (Join-Path $pkgDir "AZERTY-Digits-Installer.exe")
    Copy-Item (Join-Path $WinDir "install.ps1") $pkgDir
    Copy-Item (Join-Path $BuildDir "$OutSubdir\*.dll") (Join-Path $pkgDir "layouts\$OutSubdir")
    if ($IncludeWow64) {
        New-Item -ItemType Directory -Force -Path (Join-Path $pkgDir "layouts\wow64") | Out-Null
        Copy-Item (Join-Path $BuildDir "wow64\*.dll") (Join-Path $pkgDir "layouts\wow64")
    }
    Copy-Item (Join-Path $LayoutsDir "*.klc") (Join-Path $pkgDir "klc")

    $zipPath = Join-Path $DistDir "$pkgName.zip"
    if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
    Compress-Archive -Path "$pkgDir\*" -DestinationPath $zipPath -Force
    Write-Host "Packaged $zipPath" -ForegroundColor Green
}

try {
    if ($Arch -eq "x64" -or $Arch -eq "all") {
        Build-KbdSet -VsArch "amd64" -OutSubdir "x64"   -ExtraDefs ""                -LinkMachine "X64"
        Build-KbdSet -VsArch "x86"   -OutSubdir "wow64" -ExtraDefs "/DBUILD_WOW6432" -LinkMachine "X86"
        Build-Installer -VsArch "amd64" -OutSubdir "x64" -IncludeWow64 $true
    }
    if ($Arch -eq "arm64" -or $Arch -eq "all") {
        Build-KbdSet -VsArch "arm64" -OutSubdir "arm64" -ExtraDefs "" -LinkMachine "ARM64"
        Build-Installer -VsArch "arm64" -OutSubdir "arm64" -IncludeWow64 $false
    }
} finally {
    if (Test-Path $icoPath) { Remove-Item -Force $icoPath }
}

Write-Host "`nWindows build complete! Artifacts in $DistDir" -ForegroundColor Green
Get-ChildItem $DistDir -File | Format-Table Name, Length
