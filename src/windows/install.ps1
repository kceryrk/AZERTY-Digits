<#
.SYNOPSIS
    Installs, updates, checks, or uninstalls the AZERTY-Digits native Windows keyboard layout.

.DESCRIPTION
    CLI counterpart to src/install.sh for Windows 10 and Windows 11.
    Installs native keyboard layout DLLs (zero background process, lock screen support)
    into System32 (and SysWOW64 for 32-bit apps on x64 Windows) and registers them in Windows.

.EXAMPLE
    .\install.ps1 install
    .\install.ps1 install -Variant BE -Degree -LockScreen
    .\install.ps1 update -Variant FR -Degree
    .\install.ps1 status
    .\install.ps1 uninstall
    .\install.ps1 check-update
#>

[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [ValidateSet("install", "update", "uninstall", "status", "check-update", "help")]
    [string]$Action = "help",

    [ValidateSet("FR", "BE")]
    [string]$Variant = "FR",

    [switch]$NoDegree,
    [switch]$SwapRightKey,
    [switch]$Plus,
    [switch]$Underscore,
    [switch]$LockScreen,
    [switch]$NoActivate
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$Version = "1.3.0"
$ProviderTag = "AZERTY-Digits"
$RegLayoutsPath = "HKLM:\SYSTEM\CurrentControlSet\Control\Keyboard Layouts"
$DefaultPreloadPath = "Registry::HKEY_USERS\.DEFAULT\Keyboard Layout\Preload"
$CurrentPreloadPath = "HKCU:\Keyboard Layout\Preload"
$KnownDlls = @(
    "kbdazfr.dll", "kbdazfrd.dll", "kbdazfrp.dll", "kbdazfrdp.dll",
    "kbdazbe.dll", "kbdazbed.dll", "kbdazbeu.dll", "kbdazbedu.dll"
)

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class AzertyNative {
    public const uint ILOT_UNINSTALL               = 0x00000001;
    public const uint ILOT_DEFUSER4                = 0x00000004;
    public const uint ILOT_NOAPPLYTOCURRENTSESSION = 0x00000020;
    public const uint MOVEFILE_REPLACE_EXISTING    = 0x00000001;
    public const uint MOVEFILE_DELAY_UNTIL_REBOOT  = 0x00000004;

    [DllImport("input.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern bool InstallLayoutOrTip(string psz, uint dwFlags);

    [DllImport("input.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern bool SetDefaultLayoutOrTip(string psz, uint dwFlags);

    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern IntPtr LoadKeyboardLayout(string pwszKLID, uint Flags);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern bool MoveFileEx(string lpExistingFileName, string lpNewFileName, uint dwFlags);
}
"@

function Test-IsAdmin {
    $id = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($id)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Assert-Admin {
    if (-not (Test-IsAdmin)) {
        Write-Error "Administrator privileges are required for '$Action'. Re-run PowerShell as Administrator."
        exit 1
    }
}

function Get-NativeArch {
    $arch = $env:PROCESSOR_ARCHITECTURE
    if ($arch -eq "ARM64") { return "arm64" }
    if ([Environment]::Is64BitOperatingSystem) { return "x64" }
    return "x86"
}

function Get-LayoutSpec {
    param([string]$Var, [bool]$Deg, [bool]$RightKey)
    if ($Var -eq "FR") {
        if ($Deg -and $RightKey) { return @{ Dll = "kbdazfrdp.dll"; Lang = "040c"; Text = "AZERTY Digits (France)" } }
        if ($Deg)                { return @{ Dll = "kbdazfrd.dll";  Lang = "040c"; Text = "AZERTY Digits (France)" } }
        if ($RightKey)           { return @{ Dll = "kbdazfrp.dll";  Lang = "040c"; Text = "AZERTY Digits (France)" } }
        return @{ Dll = "kbdazfr.dll"; Lang = "040c"; Text = "AZERTY Digits (France)" }
    }
    if ($Deg -and $RightKey) { return @{ Dll = "kbdazbedu.dll"; Lang = "080c"; Text = "AZERTY Digits (Belgium)" } }
    if ($Deg)                { return @{ Dll = "kbdazbed.dll";  Lang = "080c"; Text = "AZERTY Digits (Belgium)" } }
    if ($RightKey)           { return @{ Dll = "kbdazbeu.dll";  Lang = "080c"; Text = "AZERTY Digits (Belgium)" } }
    return @{ Dll = "kbdazbe.dll"; Lang = "080c"; Text = "AZERTY Digits (Belgium)" }
}

function Find-DllPath {
    param([string]$ArchSubdir, [string]$DllName)
    $candidates = @(
        (Join-Path $PSScriptRoot "layouts\$ArchSubdir\$DllName"),
        (Join-Path $PSScriptRoot "build\$ArchSubdir\$DllName"),
        (Join-Path $PSScriptRoot "$ArchSubdir\$DllName"),
        (Join-Path $PSScriptRoot $DllName)
    )
    foreach ($p in $candidates) {
        if (Test-Path -LiteralPath $p) { return $p }
    }
    return $null
}

function Copy-DllSafe {
    param([string]$Source, [string]$Dest, [ref]$NeedsReboot)
    if (Test-Path -LiteralPath $Dest) {
        try {
            $srcBytes = [IO.File]::ReadAllBytes($Source)
            $dstBytes = [IO.File]::ReadAllBytes($Dest)
            if ($srcBytes.Length -eq $dstBytes.Length -and [Linq.Enumerable]::SequenceEqual($srcBytes, $dstBytes)) {
                return
            }
        } catch {}
    }
    try {
        Copy-Item -LiteralPath $Source -Destination $Dest -Force -ErrorAction Stop
    } catch {
        $tmp = Join-Path $env:TEMP ("azerty_" + [IO.Path]::GetFileName($Dest))
        Copy-Item -LiteralPath $Source -Destination $tmp -Force
        if (-not [AzertyNative]::MoveFileEx($tmp, $Dest, [AzertyNative]::MOVEFILE_DELAY_UNTIL_REBOOT -bor [AzertyNative]::MOVEFILE_REPLACE_EXISTING)) {
            throw "Failed to install or schedule replacement for $Dest"
        }
        $NeedsReboot.Value = $true
    }
}

function Remove-DllSafe {
    param([string]$Path, [ref]$NeedsReboot)
    if (-not (Test-Path -LiteralPath $Path)) { return }
    try {
        Remove-Item -LiteralPath $Path -Force -ErrorAction Stop
    } catch {
        [void][AzertyNative]::MoveFileEx($Path, $null, [AzertyNative]::MOVEFILE_DELAY_UNTIL_REBOOT)
        $NeedsReboot.Value = $true
    }
}

function Add-PreloadEntry {
    param([string]$RegPath, [string]$Klid)
    if (-not (Test-Path $RegPath)) { New-Item -Path $RegPath -Force | Out-Null }
    $props = Get-ItemProperty -Path $RegPath
    $maxIdx = 0
    foreach ($p in $props.PSObject.Properties) {
        if ($p.Name -match '^\d+$') {
            $n = [int]$p.Name
            if ($n -gt $maxIdx) { $maxIdx = $n }
            if ($p.Value -and $p.Value.ToString().ToLowerInvariant() -eq $Klid.ToLowerInvariant()) {
                return
            }
        }
    }
    New-ItemProperty -Path $RegPath -Name ([string]($maxIdx + 1)) -Value $Klid.ToLowerInvariant() -PropertyType String -Force | Out-Null
}

function Remove-PreloadEntry {
    param([string]$RegPath, [string]$Klid)
    if (-not (Test-Path $RegPath)) { return }
    $props = Get-ItemProperty -Path $RegPath
    $kept = @()
    $names = @()
    $changed = $false
    foreach ($p in $props.PSObject.Properties) {
        if ($p.Name -match '^\d+$') {
            $names += $p.Name
            if ($p.Value -and $p.Value.ToString().ToLowerInvariant() -eq $Klid.ToLowerInvariant()) {
                $changed = $true
            } else {
                $kept += [PSCustomObject]@{ Idx = [int]$p.Name; Val = $p.Value.ToString() }
            }
        }
    }
    if ($changed) {
        foreach ($n in $names) { Remove-ItemProperty -Path $RegPath -Name $n -ErrorAction SilentlyContinue }
        $i = 1
        foreach ($item in ($kept | Sort-Object Idx)) {
            New-ItemProperty -Path $RegPath -Name ([string]$i) -Value $item.Val -PropertyType String -Force | Out-Null
            $i++
        }
    }
}

function Get-InstalledLayouts {
    $results = @()
    foreach ($key in (Get-ChildItem -Path $RegLayoutsPath -ErrorAction SilentlyContinue)) {
        $p = Get-ItemProperty -Path $key.PSPath -ErrorAction SilentlyContinue
        $file = if ($p.PSObject.Properties["Layout File"]) { $p."Layout File".ToString().ToLowerInvariant() } else { "" }
        $prov = if ($p.PSObject.Properties["AZERTY-Digits Provider"]) { $p."AZERTY-Digits Provider".ToString() } else { "" }
        if ($prov -eq $ProviderTag -or ($KnownDlls -contains $file)) {
            $klid = $key.PSChildName.ToLowerInvariant()
            $lock = $false
            if (Test-Path $DefaultPreloadPath) {
                $dp = Get-ItemProperty -Path $DefaultPreloadPath -ErrorAction SilentlyContinue
                foreach ($prop in $dp.PSObject.Properties) {
                    if ($prop.Name -match '^\d+$' -and $prop.Value.ToString().ToLowerInvariant() -eq $klid) {
                        $lock = $true
                    }
                }
            }
            $results += [PSCustomObject]@{
                KLID       = $klid
                File       = $file
                Text       = if ($p.PSObject.Properties["Layout Text"]) { $p."Layout Text" } else { "" }
                LayoutId   = if ($p.PSObject.Properties["Layout Id"]) { $p."Layout Id" } else { "" }
                Version    = if ($p.PSObject.Properties["AZERTY-Digits Version"]) { $p."AZERTY-Digits Version" } else { $Version }
                Variant    = if ($p.PSObject.Properties["AZERTY-Digits Variant"]) { $p."AZERTY-Digits Variant" } else { if ($file.StartsWith("kbdazbe")) { "BE" } else { "FR" } }
                LockScreen = $lock
            }
        }
    }
    return $results
}

function Invoke-InstallOrUpdate {
    Assert-Admin
    $effDegree = -not [bool]$NoDegree
    $effRight  = [bool]($SwapRightKey -or $Plus -or $Underscore)
    $spec = Get-LayoutSpec -Var $Variant -Deg $effDegree -RightKey $effRight
    $targetDll = $spec.Dll.ToLowerInvariant()
    $arch = Get-NativeArch

    $nativeSrc = Find-DllPath -ArchSubdir $arch -DllName $spec.Dll
    if (-not $nativeSrc) {
        Write-Error "Could not find $($spec.Dll) for architecture '$arch'. Run .\build.ps1 first or download a release build."
        exit 1
    }

    $needsReboot = $false
    $baseLang = [Convert]::ToUInt32($spec.Lang, 16)

    # Scan existing layouts to allocate unique KLID & Layout Id (rotate KLID if DLL changed)
    $usedKlids = New-Object 'System.Collections.Generic.HashSet[uint32]'
    $usedLids  = New-Object 'System.Collections.Generic.HashSet[uint32]'
    [uint32]$maxLid = 0x00BF
    [uint32]$reuseKlid = 0
    [uint32]$reuseLid  = 0
    $oldToReplace = @()

    foreach ($key in (Get-ChildItem -Path $RegLayoutsPath)) {
        $p = Get-ItemProperty -Path $key.PSPath -ErrorAction SilentlyContinue
        $kName = $key.PSChildName
        [uint32]$kVal = 0
        try { $kVal = [Convert]::ToUInt32($kName, 16) } catch { continue }

        if ($p.PSObject.Properties["Layout Id"]) {
            try {
                [uint32]$lid = [Convert]::ToUInt32($p."Layout Id".ToString(), 16)
                if ($lid -ne 0) {
                    [void]$usedLids.Add($lid)
                    if ($lid -gt $maxLid -and $lid -lt 0x0FFE) { $maxLid = $lid }
                }
            } catch {}
        }

        $file = if ($p.PSObject.Properties["Layout File"]) { $p."Layout File".ToString().ToLowerInvariant() } else { "" }
        $prov = if ($p.PSObject.Properties["AZERTY-Digits Provider"]) { $p."AZERTY-Digits Provider".ToString() } else { "" }
        $isOurs = ($prov -eq $ProviderTag) -or ($KnownDlls -contains $file)

        if (($kVal -band 0xFFFF) -eq $baseLang) {
            [void]$usedKlids.Add($kVal)
            if ($isOurs) {
                if ($file -eq $targetDll -and $reuseKlid -eq 0) {
                    $reuseKlid = $kVal
                    if ($p.PSObject.Properties["Layout Id"]) {
                        try {
                            [uint32]$candReuse = [Convert]::ToUInt32($p."Layout Id".ToString(), 16)
                            if ($candReuse -ge 0x0001 -and $candReuse -le 0x0FFE) { $reuseLid = $candReuse }
                        } catch {}
                    }
                } else {
                    $oldToReplace += [PSCustomObject]@{ KlidHex = $kName.ToLowerInvariant(); File = $file }
                }
            }
        } elseif ($isOurs) {
            $oldToReplace += [PSCustomObject]@{ KlidHex = $kName.ToLowerInvariant(); File = $file }
        }
    }

    [uint32]$finalKlid = $reuseKlid
    if ($finalKlid -eq 0) {
        for ([uint32]$pref = 0xA0000000; $pref -lt 0xB0000000; $pref += 0x00010000) {
            [uint32]$cand = $pref -bor $baseLang
            if (-not $usedKlids.Contains($cand)) { $finalKlid = $cand; break }
        }
    }
    [uint32]$finalLid = $reuseLid
    if ($finalLid -eq 0) {
        [uint32]$cand = if ($maxLid -ge 0x00BF -and $maxLid -lt 0x0FFE) { $maxLid + 1 } else { 0x00C0 }
        for ($t = 0; $t -lt 0x0F40; $t++) {
            if ($cand -ge 0x00C0 -and $cand -le 0x0FFE -and -not $usedLids.Contains($cand)) {
                $finalLid = $cand
                break
            }
            $cand = if ($cand -ge 0x0FFE) { 0x00C0 } else { $cand + 1 }
        }
    }

    $klidHex = $finalKlid.ToString("x8")
    $lidHex  = $finalLid.ToString("x4")

    # Copy native DLL to System32
    $sys32Dest = Join-Path "$env:SystemRoot\System32" $spec.Dll
    Copy-DllSafe -Source $nativeSrc -Dest $sys32Dest -NeedsReboot ([ref]$needsReboot)

    # Copy WOW64 DLL to SysWOW64 on 64-bit Windows
    if ([Environment]::Is64BitOperatingSystem -and (Test-Path "$env:SystemRoot\SysWOW64")) {
        $wowSrc = Find-DllPath -ArchSubdir "wow64" -DllName $spec.Dll
        if ($wowSrc) {
            $wowDest = Join-Path "$env:SystemRoot\SysWOW64" $spec.Dll
            Copy-DllSafe -Source $wowSrc -Dest $wowDest -NeedsReboot ([ref]$needsReboot)
        }
    }

    # Register NEW KLID in HKLM BEFORE removing any old KLID
    $subPath = Join-Path $RegLayoutsPath $klidHex
    New-Item -Path $subPath -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "Layout File" -Value $spec.Dll -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "Layout Text" -Value $spec.Text -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "Layout Display Name" -Value "@%SystemRoot%\system32\$($spec.Dll),-1000" -PropertyType ExpandString -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "Layout Id" -Value $lidHex -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits Provider" -Value $ProviderTag -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits Version" -Value $Version -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits Variant" -Value $Variant -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits Degree" -Value ($(if ($effDegree) { "1" } else { "0" })) -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits RightKey" -Value ($(if ($effRight) { "1" } else { "0" })) -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits Underscore" -Value ($(if ($effRight) { "1" } else { "0" })) -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $subPath -Name "AZERTY-Digits LockScreen" -Value ($(if ($LockScreen) { "1" } else { "0" })) -PropertyType String -Force | Out-Null

    $profile = "$($spec.Lang):$klidHex"
    if ($LockScreen) {
        [void][AzertyNative]::InstallLayoutOrTip($profile, [AzertyNative]::ILOT_DEFUSER4 -bor [AzertyNative]::ILOT_NOAPPLYTOCURRENTSESSION)
        Add-PreloadEntry -RegPath $DefaultPreloadPath -Klid $klidHex
    } else {
        [void][AzertyNative]::InstallLayoutOrTip($profile, [AzertyNative]::ILOT_UNINSTALL -bor [AzertyNative]::ILOT_DEFUSER4 -bor [AzertyNative]::ILOT_NOAPPLYTOCURRENTSESSION)
        Remove-PreloadEntry -RegPath $DefaultPreloadPath -Klid $klidHex
    }

    if (-not $NoActivate) {
        [void][AzertyNative]::InstallLayoutOrTip($profile, 0)
        [void][AzertyNative]::SetDefaultLayoutOrTip($profile, 0)
        if ($oldToReplace.Count -gt 0) { Start-Sleep -Milliseconds 150 }
    }

    # NOW cleanly unregister & remove any superseded old KLIDs and try immediate old DLL cleanup
    foreach ($old in $oldToReplace) {
        $oldLang = $old.KlidHex.Substring(4, 4)
        $oldProf = "$oldLang`:$($old.KlidHex)"
        [void][AzertyNative]::InstallLayoutOrTip($oldProf, [AzertyNative]::ILOT_UNINSTALL)
        [void][AzertyNative]::InstallLayoutOrTip($oldProf, [AzertyNative]::ILOT_UNINSTALL -bor [AzertyNative]::ILOT_DEFUSER4 -bor [AzertyNative]::ILOT_NOAPPLYTOCURRENTSESSION)
        Remove-PreloadEntry -RegPath $DefaultPreloadPath -Klid $old.KlidHex
        Remove-PreloadEntry -RegPath $CurrentPreloadPath -Klid $old.KlidHex
        Remove-Item -Path (Join-Path $RegLayoutsPath $old.KlidHex) -Recurse -Force -ErrorAction SilentlyContinue
        if ($old.File -and $old.File -ne $targetDll) {
            Remove-Item -LiteralPath (Join-Path "$env:SystemRoot\System32" $old.File) -Force -ErrorAction SilentlyContinue
            if (Test-Path "$env:SystemRoot\SysWOW64") {
                Remove-Item -LiteralPath (Join-Path "$env:SystemRoot\SysWOW64" $old.File) -Force -ErrorAction SilentlyContinue
            }
        }
    }

    Write-Host "Installed $($spec.Text) (v$Version, KLID $klidHex, DLL $($spec.Dll))" -ForegroundColor Green
    if ($LockScreen) { Write-Host "Enabled on Lock screen & Welcome screen." -ForegroundColor Cyan }
    if ($needsReboot) {
        Write-Warning "Previous DLL was in use; sign out or restart Windows to complete replacement."
    } else {
        Write-Host "Press Win + Space to switch to AZERTY Digits."
    }
}

function Invoke-Uninstall {
    Assert-Admin
    $installed = @(Get-InstalledLayouts)
    $needsReboot = $false

    foreach ($item in $installed) {
        $lang = $item.KLID.Substring(4, 4)
        $profile = "$lang`:$($item.KLID)"
        [void][AzertyNative]::InstallLayoutOrTip($profile, [AzertyNative]::ILOT_UNINSTALL)
        [void][AzertyNative]::InstallLayoutOrTip($profile, [AzertyNative]::ILOT_UNINSTALL -bor [AzertyNative]::ILOT_DEFUSER4 -bor [AzertyNative]::ILOT_NOAPPLYTOCURRENTSESSION)
        Remove-PreloadEntry -RegPath $DefaultPreloadPath -Klid $item.KLID
        Remove-PreloadEntry -RegPath $CurrentPreloadPath -Klid $item.KLID
        Remove-Item -Path (Join-Path $RegLayoutsPath $item.KLID) -Recurse -Force -ErrorAction SilentlyContinue
    }

    foreach ($dll in $KnownDlls) {
        Remove-DllSafe -Path (Join-Path "$env:SystemRoot\System32" $dll) -NeedsReboot ([ref]$needsReboot)
        if (Test-Path "$env:SystemRoot\SysWOW64") {
            Remove-DllSafe -Path (Join-Path "$env:SystemRoot\SysWOW64" $dll) -NeedsReboot ([ref]$needsReboot)
        }
    }

    if ($installed.Count -eq 0) {
        Write-Host "AZERTY Digits is not installed."
    } else {
        Write-Host "Uninstalled AZERTY Digits ($($installed.Count) layout(s) removed)." -ForegroundColor Green
    }
    if ($needsReboot) {
        Write-Warning "One or more DLLs were in use and are scheduled for deletion on reboot."
    }
}

function Show-Status {
    $installed = @(Get-InstalledLayouts)
    if ($installed.Count -eq 0) {
        Write-Host "AZERTY Digits: not installed."
        return
    }
    foreach ($item in $installed) {
        Write-Host ("Installed: {0} | Version: v{1} | Variant: {2} | KLID: {3} | Layout Id: {4} | DLL: {5} | Lock Screen: {6}" -f `
            $item.Text, $item.Version, $item.Variant, $item.KLID, $item.LayoutId, $item.File, $item.LockScreen)
    }
}

function Check-Update {
    try {
        $headers = @{ "User-Agent" = "AZERTY-Digits-Windows/$Version"; "Accept" = "application/vnd.github+json" }
        $rels = Invoke-RestMethod -Uri "https://api.github.com/repos/kceryrk/AZERTY-Digits/releases?per_page=20" -Headers $headers -TimeoutSec 10
        $isCurrentPre = $Version.Contains("-")
        $valid = @($rels | Where-Object {
            (-not $_.draft) -and
            ($isCurrentPre -or (-not $_.prerelease)) -and
            (@($_.assets | Where-Object { $_.name -like "AZERTY-Digits-Installer*.exe" }).Count -gt 0)
        })
        if ($valid.Count -eq 0) {
            Write-Host "AZERTY Digits is up to date (v$Version)." -ForegroundColor Green
            return
        }
        $latest = $valid[0]
        $latestTag = $latest.tag_name.TrimStart("v", "V")
        if ($latestTag -ne $Version) {
            Write-Host "Update available: v$latestTag (current: v$Version) -> $($latest.html_url)" -ForegroundColor Yellow
        } else {
            Write-Host "AZERTY Digits is up to date (v$Version)." -ForegroundColor Green
        }
    } catch {
        Write-Warning "Failed to check GitHub for updates: $_"
    }
}

switch ($Action) {
    "install"      { Invoke-InstallOrUpdate }
    "update"       { Invoke-InstallOrUpdate }
    "uninstall"    { Invoke-Uninstall }
    "status"       { Show-Status }
    "check-update" { Check-Update }
    default {
        Write-Host "AZERTY-Digits Windows CLI Installer (v$Version)"
        Write-Host ""
        Write-Host "Usage:"
        Write-Host "  .\install.ps1 install [-Variant FR|BE] [-NoDegree] [-Plus|-Underscore|-SwapRightKey] [-LockScreen] [-NoActivate]"
        Write-Host "  .\install.ps1 update  [-Variant FR|BE] [-NoDegree] [-Plus|-Underscore|-SwapRightKey] [-LockScreen]"
        Write-Host "  .\install.ps1 uninstall"
        Write-Host "  .\install.ps1 status"
        Write-Host "  .\install.ps1 check-update"
    }
}
