$ErrorActionPreference = 'Stop'

$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$version = '1.0.0'
$stageName = "FasterShadowsCN-MultiLanguage-$version"
$dist = Join-Path $root 'dist'
$stage = Join-Path $dist $stageName
$zip = Join-Path $dist "$stageName.zip"

if (Test-Path -LiteralPath $stage) {
    $resolvedStage = (Resolve-Path -LiteralPath $stage).Path
    if (-not $resolvedStage.StartsWith($dist, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to remove unexpected path: $resolvedStage"
    }
    Remove-Item -LiteralPath $resolvedStage -Recurse -Force
}

New-Item -ItemType Directory -Force -Path @(
    (Join-Path $stage 'fomod'),
    (Join-Path $stage 'SKSE\Plugins'),
    (Join-Path $stage 'FasterShadowsCN'),
    (Join-Path $stage 'Source')
) | Out-Null

Copy-Item -LiteralPath (Join-Path $root 'packaging\fomod\info.xml') -Destination (Join-Path $stage 'fomod\info.xml')
Copy-Item -LiteralPath (Join-Path $root 'packaging\fomod\ModuleConfig.xml') -Destination (Join-Path $stage 'fomod\ModuleConfig.xml')

$buildDir = Join-Path $root 'build\windows\x64\releasedbg'
Copy-Item -LiteralPath (Join-Path $buildDir 'FasterShadowsCN.dll') -Destination (Join-Path $stage 'SKSE\Plugins\FasterShadowsCN.dll')
Copy-Item -LiteralPath (Join-Path $buildDir 'FasterShadowsCN.pdb') -Destination (Join-Path $stage 'SKSE\Plugins\FasterShadowsCN.pdb')

Copy-Item -LiteralPath (Join-Path $root 'languages') -Destination (Join-Path $stage 'Languages') -Recurse

Copy-Item -LiteralPath (Join-Path $root 'packaging\README.txt') -Destination (Join-Path $stage 'FasterShadowsCN\README.txt')
Copy-Item -LiteralPath (Join-Path $root 'COPYING.txt') -Destination (Join-Path $stage 'FasterShadowsCN\COPYING.txt')
Copy-Item -LiteralPath (Join-Path $root 'EXCEPTIONS.md') -Destination (Join-Path $stage 'FasterShadowsCN\EXCEPTIONS.md')

$sourceDir = Join-Path $stage 'Source'
Copy-Item -LiteralPath (Join-Path $root 'xmake.lua') -Destination (Join-Path $sourceDir 'xmake.lua')
if (Test-Path -LiteralPath (Join-Path $root 'xmake-requires.lock')) {
    Copy-Item -LiteralPath (Join-Path $root 'xmake-requires.lock') -Destination (Join-Path $sourceDir 'xmake-requires.lock')
}
Copy-Item -LiteralPath (Join-Path $root 'src') -Destination (Join-Path $sourceDir 'src') -Recurse
Copy-Item -LiteralPath (Join-Path $root 'include') -Destination (Join-Path $sourceDir 'include') -Recurse
if (Test-Path -LiteralPath (Join-Path $root 'third_party')) {
    Copy-Item -LiteralPath (Join-Path $root 'third_party') -Destination (Join-Path $sourceDir 'third_party') -Recurse
}
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination (Join-Path $sourceDir 'data') -Recurse
Copy-Item -LiteralPath (Join-Path $root 'languages') -Destination (Join-Path $sourceDir 'languages') -Recurse
Copy-Item -LiteralPath (Join-Path $root 'COPYING.txt') -Destination (Join-Path $sourceDir 'COPYING.txt')
Copy-Item -LiteralPath (Join-Path $root 'EXCEPTIONS.md') -Destination (Join-Path $sourceDir 'EXCEPTIONS.md')
Copy-Item -LiteralPath (Join-Path $root 'README.txt') -Destination (Join-Path $sourceDir 'README.txt')

if (Test-Path -LiteralPath $zip) {
    Remove-Item -LiteralPath $zip -Force
}
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal

$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash
$size = (Get-Item -LiteralPath $zip).Length
Write-Host "Packaged: $zip"
Write-Host "Size: $size bytes"
Write-Host "SHA256: $hash"
