# Build both archives from an explicit allowlist, never the whole bin/ or build/ tree.
param([string]$Tag = '', [ValidateSet('server','client')][string]$Side = 'server')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$version = (Get-Content -LiteralPath "$root/manifest.json" -Raw | ConvertFrom-Json).version
if ($Tag -and $Tag -cne "v$version") {
    throw "Expected release tag v$version, got: $Tag. Update the release metadata first."
}
New-Item -ItemType Directory -Force "$root/dist" | Out-Null
function New-ModZip([string]$File, [array]$Mods) {
    $path = Join-Path $root "dist/$File"
    $stream = [IO.File]::Create($path)
    try {
        $zip = [IO.Compression.ZipArchive]::new($stream, 'Create')
        foreach ($mod in $Mods) {
            $manifest = Get-Content -Raw -LiteralPath (Join-Path $root $mod.Manifest) | ConvertFrom-Json
            $entry = Get-Item -LiteralPath (Join-Path $root $mod.Entry)
            if ($manifest.name -cne $mod.Name -or $entry.Name -cne $manifest.entry -or !$entry.Length) {
                throw "Manifest/entry mismatch for $($mod.Name)"
            }
            if ($manifest.version -cne $version) { throw "Version mismatch for $($mod.Name)" }
            $prefix = $mod.Name + '/'
            $writer = [IO.StreamWriter]::new($zip.CreateEntry($prefix + 'manifest.json').Open())
            try { $writer.WriteLine(($manifest | ConvertTo-Json -Depth 10)) } finally { $writer.Dispose() }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $entry.FullName, $prefix + $entry.Name) | Out-Null
        }
    } finally {
        if ($zip) { $zip.Dispose() }
        $stream.Dispose()
    }
    Write-Host "$File ($version)"
}
$mod = "bin/$Side/pier-lse-export"
$built = Get-Content -Raw -LiteralPath "$root/$mod/manifest.json" | ConvertFrom-Json
if ($built.platform -cne $Side) { throw "Expected a $Side build" }
New-ModZip "pier-lse-export-$Side-windows-x64.zip" @(
    @{Name='pier-lse-export'; Manifest="$mod/manifest.json"; Entry="$mod/pier-lse-export.dll"}
)
# The examples target BDS. Ship shared files from only one matrix job.
if ($Side -eq 'client') { return }
New-ModZip 'pier-lse-examples-windows-x64.zip' @(
    @{Name='PierLseDemo'; Manifest='examples/PierLseDemo/manifest.json'; Entry='examples/PierLseDemo/main.js'},
    @{Name='pier-lse-demo-rs'; Manifest='examples/rust/manifest.json'; Entry='build/rust/release/pier_lse_demo_rs.dll'}
)
Copy-Item -LiteralPath "$root/types/pier-lse-export.d.ts" -Destination "$root/dist/"
