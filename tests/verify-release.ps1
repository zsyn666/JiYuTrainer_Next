Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$exePath = Join-Path $root 'Release\JiYuTrainer.exe'
$checks = @(
    @{ Id = 130; Name = 'JiYuTrainerDriver.sys'; Path = (Join-Path $root 'Release\JiYuTrainerDriver.sys') },
    @{ Id = 131; Name = 'JiYuTrainerHooks.dll'; Path = (Join-Path $root 'Release\JiYuTrainerHooks.dll') },
    @{ Id = 134; Name = 'sciter.zip'; Path = (Join-Path $root 'Release\sciter.zip') }
)

function Get-Sha256([byte[]]$Bytes) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        return ([BitConverter]::ToString($sha.ComputeHash($Bytes)) -replace '-', '')
    }
    finally {
        $sha.Dispose()
    }
}

if (-not ('EmbeddedResourceReader' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;

public static class EmbeddedResourceReader
{
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    private static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool FreeLibrary(IntPtr module);

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    private static extern IntPtr FindResourceW(IntPtr module, IntPtr name, string type);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern uint SizeofResource(IntPtr module, IntPtr resource);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern IntPtr LoadResource(IntPtr module, IntPtr resource);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern IntPtr LockResource(IntPtr resource);

    public static byte[] Read(string exePath, int resourceId)
    {
        IntPtr module = LoadLibraryExW(exePath, IntPtr.Zero, 2);
        if (module == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        try
        {
            IntPtr resource = FindResourceW(module, new IntPtr(resourceId), "BIN");
            if (resource == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error(), "Resource " + resourceId + " not found");
            uint size = SizeofResource(module, resource);
            IntPtr data = LoadResource(module, resource);
            if (data == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            IntPtr pointer = LockResource(data);
            if (pointer == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            byte[] bytes = new byte[(int)size];
            Marshal.Copy(pointer, bytes, 0, (int)size);
            return bytes;
        }
        finally
        {
            FreeLibrary(module);
        }
    }
}
'@
}

if (-not (Test-Path -LiteralPath $exePath)) {
    throw "Missing built executable: $exePath"
}

$exeBytes = [System.IO.File]::ReadAllBytes($exePath)
if ($exeBytes.Length -lt 0x40 -or $exeBytes[0] -ne 0x4D -or $exeBytes[1] -ne 0x5A) {
    throw 'Release artifact is not a PE file'
}
$peOffset = [BitConverter]::ToInt32($exeBytes, 0x3C)
if ([BitConverter]::ToUInt32($exeBytes, $peOffset) -ne 0x00004550) {
    throw 'Release artifact has no PE signature'
}
if ([BitConverter]::ToUInt16($exeBytes, $peOffset + 4) -ne 0x014C) {
    throw 'Release artifact is not x86'
}

foreach ($check in $checks) {
    if (-not (Test-Path -LiteralPath $check.Path)) {
        throw "Missing $($check.Name)"
    }
    $diskBytes = [System.IO.File]::ReadAllBytes($check.Path)
    $embeddedBytes = [EmbeddedResourceReader]::Read($exePath, $check.Id)
    if ((Get-Sha256 $diskBytes) -ne (Get-Sha256 $embeddedBytes)) {
        throw "Embedded $($check.Name) does not match the built file"
    }
    Write-Host "OK $($check.Name) ($($embeddedBytes.Length) bytes)"
}

$exeText = [Text.Encoding]::ASCII.GetString($exeBytes)
if (-not $exeText.Contains('check_fake_screen')) {
    throw 'The built executable does not contain the image replacement UI'
}

$hookBytes = [System.IO.File]::ReadAllBytes((Join-Path $root 'Release\JiYuTrainerHooks.dll'))
$hookText = [Text.Encoding]::Unicode.GetString($hookBytes)
if (-not $hookText.Contains('FakeScreenEnabled')) {
    throw 'The built hook does not contain the replacement setting'
}

$header = Get-Content (Join-Path $root 'JiYuTrainer\AppPublic.h') -Raw
if ($header -notmatch '#define\s+CURRENT_VERSION\s+"([^"]+)"') {
    throw 'CURRENT_VERSION not found'
}
$expectedVersion = $Matches[1]
$versionInfo = (Get-Item -LiteralPath $exePath).VersionInfo
if ($versionInfo.ProductName -ne 'JiYuTrainer_Next' -or
    $versionInfo.FileVersion.Trim() -ne $expectedVersion -or
    $versionInfo.ProductVersion.Trim() -ne $expectedVersion) {
    throw "Version metadata mismatch: product=$($versionInfo.ProductName) file=$($versionInfo.FileVersion) productVersion=$($versionInfo.ProductVersion)"
}
if (-not $exeText.Contains('JiYuTrainer_Next')) {
    throw 'The built executable does not contain the new product name'
}

Write-Host "OK Release/Win32 artifact"
