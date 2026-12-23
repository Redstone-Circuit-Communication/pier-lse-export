# Use the released DLL instead of nesting a second xmake install of LL.
param(
    [ValidateSet('server','client')][string]$Side = 'server',
    [string]$Destination = "$PSScriptRoot/../build/$Side/LegacyRemoteCall"
)
$ErrorActionPreference = 'Stop'
$version = '0.23.0'
$commit = 'bfd22deab4c1e727bae46dda371eeb391e590541'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'MSVC x64 tools not found' }
$tools = Get-ChildItem "$vs/VC/Tools/MSVC/*/bin/Hostx64/x64/lib.exe" | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty DirectoryName
if (!$tools) { throw 'MSVC lib.exe not found' }
function Get-VerifiedFile($url, $path, $hash) {
    $ProgressPreference = 'SilentlyContinue'
    Invoke-WebRequest -Uri $url -OutFile $path -TimeoutSec 120 -MaximumRetryCount 3
    if ((Get-FileHash -LiteralPath $path).Hash -ne $hash) { throw "Download or SHA-256 check failed for $url" }
}
$temp = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()))
try {
    $hashes = @{
        server = 'ac09fe84a3affd696f0ee8b8982a1e76ae19e07530539ba6143e7551f511d41d'
        client = '419a6e89312e6d8172c52eb0a05dc1c0441f83c35969dbd150b7dddf83cf18e5'
    }
    Get-VerifiedFile "https://github.com/LiteLDev/LegacyRemoteCall/releases/download/v$version/LegacyRemoteCall-$Side-windows-x64.zip" "$temp/lrc.zip" $hashes[$Side]
    Get-VerifiedFile "https://raw.githubusercontent.com/LiteLDev/LegacyRemoteCall/$commit/src/RemoteCallAPI.h" "$temp/RemoteCallAPI.h" 'adf9b0ab1994de70ccf4bd67a28fe7bf6c37d0ee28fce37f111401006f7396f8'
    Expand-Archive -LiteralPath "$temp/lrc.zip" -DestinationPath $temp.FullName
    $exports = & "$tools/dumpbin.exe" /nologo /exports "$temp/LegacyRemoteCall/LegacyRemoteCall.dll"
    if ($LASTEXITCODE) { throw 'Cannot read LegacyRemoteCall exports' }
    $symbols = foreach ($line in $exports) {
        if ($line -match '\s(\?(?:exportFunc|hasFunc|importFunc|removeFunc)@RemoteCall@@\S+)') { $Matches[1] }
    }
    if ($symbols.Count -ne 4) { throw 'Expected four LegacyRemoteCall entry points' }
    @('LIBRARY LegacyRemoteCall.dll', 'EXPORTS') + $symbols | Set-Content -Encoding ascii "$temp/exports.def"
    & "$tools/lib.exe" /nologo /machine:x64 "/def:$temp/exports.def" "/out:$temp/LegacyRemoteCall.lib"
    if ($LASTEXITCODE) { throw 'Cannot build LegacyRemoteCall import library' }
    New-Item -ItemType Directory -Force -Path $Destination | Out-Null
    Copy-Item -LiteralPath "$temp/RemoteCallAPI.h", "$temp/LegacyRemoteCall.lib" -Destination $Destination
} finally {
    if ($temp.Parent.FullName -eq (Get-Item -LiteralPath ([IO.Path]::GetTempPath())).FullName.TrimEnd('\')) {
        Remove-Item -LiteralPath $temp.FullName -Recurse -Force
    }
}
