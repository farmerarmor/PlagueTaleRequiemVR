[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
function Get-Sha256([string]$Path) {
    $hash = [System.Security.Cryptography.SHA256]::Create()
    $stream = [System.IO.File]::OpenRead($Path)
    try { return [System.BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-', '') }
    finally { $stream.Dispose(); $hash.Dispose() }
}
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).ProviderPath
$lock = (Get-Content -LiteralPath (Join-Path $root 'dependencies.json') -Raw | ConvertFrom-Json).openxr
$cache = Join-Path $root 'vendor\.downloads'
New-Item -ItemType Directory -Path $cache -Force | Out-Null
$archive = Join-Path $cache ('openxr-' + $lock.commit + '.zip')
if (-not (Test-Path -LiteralPath $archive) -or (Get-Sha256 $archive) -ne $lock.sha256) {
    Invoke-WebRequest -UseBasicParsing -Uri $lock.url -OutFile ($archive + '.download')
    if ((Get-Sha256 ($archive + '.download')) -ne $lock.sha256) { throw 'OpenXR dependency checksum mismatch' }
    Move-Item -LiteralPath ($archive + '.download') -Destination $archive -Force
}
$sdk = [System.IO.Path]::GetFullPath((Join-Path $root 'vendor\openxr-sdk'))
$marker = Join-Path $sdk '.requiem-pinned-revision'
if ((Test-Path -LiteralPath $marker) -and (Get-Content -LiteralPath $marker -Raw).Trim() -eq $lock.commit -and (Test-Path -LiteralPath (Join-Path $sdk 'CMakeLists.txt'))) { Write-Output 'Pinned OpenXR source already verified.'; return }
if (Test-Path -LiteralPath $sdk) { throw 'An unverified vendor/openxr-sdk exists. Move it aside before fetching the pinned source.' }
New-Item -ItemType Directory -Path $sdk | Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::OpenRead($archive)
try {
    foreach ($entry in $zip.Entries) {
        if (-not $entry.FullName.StartsWith($lock.archivePrefix, [System.StringComparison]::Ordinal)) { throw 'Unexpected OpenXR archive prefix' }
        $relative = $entry.FullName.Substring($lock.archivePrefix.Length)
        if (-not $relative -or $entry.FullName.EndsWith('/')) { continue }
        $target = [System.IO.Path]::GetFullPath((Join-Path $sdk $relative))
        if (-not $target.StartsWith($sdk + [System.IO.Path]::DirectorySeparatorChar, [System.StringComparison]::OrdinalIgnoreCase)) { throw 'Unsafe dependency path' }
        New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $false)
    }
} finally { $zip.Dispose() }
Set-Content -LiteralPath $marker -Value $lock.commit -Encoding ascii
Write-Output 'Pinned OpenXR source checksum verified and extracted.'
