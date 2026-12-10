param(
    [string]$BuildDirectory = 'build',
    [string]$OutputDirectory = 'artifacts'
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$projectText = Get-Content -LiteralPath (Join-Path $projectRoot 'CMakeLists.txt') -Raw
if ($projectText -notmatch 'project\(KeepsakesNG VERSION ([0-9.]+)') { throw 'Cannot determine version' }
$releaseVersion = $Matches[1]
if (![IO.Path]::IsPathRooted($BuildDirectory)) { $BuildDirectory = Join-Path $projectRoot $BuildDirectory }
if (![IO.Path]::IsPathRooted($OutputDirectory)) { $OutputDirectory = Join-Path $projectRoot $OutputDirectory }
$stage = Join-Path $OutputDirectory "Item-Lock-$releaseVersion-runtime"
$symbols = Join-Path $OutputDirectory "Item-Lock-$releaseVersion-symbols"
$runtimeZip = Join-Path $OutputDirectory "Item-Lock-$releaseVersion.zip"
$symbolsZip = Join-Path $OutputDirectory "Item-Lock-$releaseVersion-symbols.zip"
foreach ($destination in @($stage, $symbols, $runtimeZip, $symbolsZip)) {
    if (Test-Path -LiteralPath $destination) { throw "Output already exists: $destination" }
}
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'SKSE/Plugins'), (Join-Path $symbols 'SKSE/Plugins') | Out-Null
Copy-Item -LiteralPath (Join-Path $BuildDirectory 'Release/KeepsakesNG.dll') -Destination (Join-Path $stage 'SKSE/Plugins')
Copy-Item -LiteralPath (Join-Path $projectRoot 'Data/SKSE/Plugins/KeepsakesNG.ini') -Destination (Join-Path $stage 'SKSE/Plugins')
foreach ($document in @('README.md', 'CHANGELOG.md', 'SOURCE.txt', 'LICENSE', 'THIRD_PARTY_NOTICES.md')) {
    Copy-Item -LiteralPath (Join-Path $projectRoot $document) -Destination $stage
}
Copy-Item -LiteralPath (Join-Path $projectRoot 'licenses') -Destination $stage -Recurse
Copy-Item -LiteralPath (Join-Path $BuildDirectory 'Release/KeepsakesNG.pdb') -Destination (Join-Path $symbols 'SKSE/Plugins')
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $runtimeZip)
[IO.Compression.ZipFile]::CreateFromDirectory($symbols, $symbolsZip)
Get-Item -LiteralPath $runtimeZip, $symbolsZip | Select-Object FullName, Length
