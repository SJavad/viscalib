<#
.SYNOPSIS
    Sets the VISCALIB_ROOT environment variable and adds viscalib's bin
    directory to PATH, so the DLL can be found at runtime and VISCALIB_ROOT
    can be used by downstream CMake projects.

.PARAMETER InstallPrefix
    The directory viscalib was installed to (CMAKE_INSTALL_PREFIX).

.PARAMETER Scope
    "User" (default, no admin rights needed) or "Machine" (all users,
    requires running this script as Administrator).

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File set_env_windows.ps1 -InstallPrefix "C:\viscalib" -Scope User
#>
param(
    [Parameter(Mandatory = $true)][string]$InstallPrefix,
    [ValidateSet("User", "Machine")][string]$Scope = "User"
)

$ErrorActionPreference = "Stop"

Write-Host "Setting VISCALIB_ROOT = $InstallPrefix  (scope: $Scope)"
[Environment]::SetEnvironmentVariable("VISCALIB_ROOT", $InstallPrefix, $Scope)

$binPath = Join-Path $InstallPrefix "bin"
$existingPath = [Environment]::GetEnvironmentVariable("Path", $Scope)
if ([string]::IsNullOrEmpty($existingPath)) {
    $existingPath = ""
}

if ($existingPath -notlike "*$binPath*") {
    $separator = if ($existingPath -eq "") { "" } else { ";" }
    $newPath = "$existingPath$separator$binPath"
    [Environment]::SetEnvironmentVariable("Path", $newPath, $Scope)
    Write-Host "Added '$binPath' to the $Scope PATH."
} else {
    Write-Host "'$binPath' is already in the $Scope PATH."
}

Write-Host "Done. Open a new terminal (or sign out/in) for the changes to take effect."
