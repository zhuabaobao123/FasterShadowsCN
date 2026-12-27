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
    (Join-Path $stage 'core\SKSE\Plugins'),
    (Join-Path $stage 'lang'),
    (Join-Path $stage 'Source')
) | Out-Null

Copy-Item -LiteralPath (Join-Path $root 'packaging\fomod\info.xml') -Destination (Join-Path $stage 'fomod\info.xml')
Copy-Item -LiteralPath (Join-Path $root 'packaging\fomod\ModuleConfig.xml') -Destination (Join-Path $stage 'fomod\ModuleConfig.xml')

$buildDir = Join-Path $root 'build\windows\x64\releasedbg'
Copy-Item -LiteralPath (Join-Path $buildDir 'FasterShadowsCN.dll') -Destination (Join-Path $stage 'core\SKSE\Plugins\FasterShadowsCN.dll')
Copy-Item -LiteralPath (Join-Path $buildDir 'FasterShadowsCN.pdb') -Destination (Join-Path $stage 'core\SKSE\Plugins\FasterShadowsCN.pdb')

Copy-Item -LiteralPath (Join-Path $root 'packaging\README.txt') -Destination (Join-Path $stage 'core\README.txt')
Copy-Item -LiteralPath (Join-Path $root 'COPYING.txt') -Destination (Join-Path $stage 'core\COPYING.txt')
Copy-Item -LiteralPath (Join-Path $root 'EXCEPTIONS.md') -Destination (Join-Path $stage 'core\EXCEPTIONS.md')

$languages = [ordered]@{
    'en' = 'English'
    'zh-CN' = 'SimplifiedChinese'
    'zh-TW' = 'TraditionalChinese'
    'ja' = 'Japanese'
    'ko' = 'Korean'
    'ru' = 'Russian'
    'de' = 'German'
    'fr' = 'French'
    'es' = 'Spanish'
}
foreach ($language in $languages.GetEnumerator()) {
    $sourceJson = Join-Path (Join-Path $root 'languages') (Join-Path $language.Value 'FasterShadowsCN.json')
    if (-not (Test-Path -LiteralPath $sourceJson -PathType Leaf)) {
        throw "Missing language file: $sourceJson"
    }
    $langDir = Join-Path (Join-Path (Join-Path $stage 'lang') $language.Key) 'SKSE\Plugins'
    New-Item -ItemType Directory -Force -Path $langDir | Out-Null
    Copy-Item -LiteralPath $sourceJson -Destination (Join-Path $langDir 'FasterShadowsCN.json')
}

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

$moduleConfig = [xml](Get-Content -LiteralPath (Join-Path $stage 'fomod\ModuleConfig.xml') -Raw -Encoding UTF8)
$requiredFiles = @($moduleConfig.config.requiredInstallFiles.file)
$languageFiles = @($moduleConfig.config.installSteps.installStep.optionalFileGroups.group.plugins.plugin.files.file)
$declaredFiles = @($requiredFiles + $languageFiles)
foreach ($declared in $declaredFiles) {
    if ([string]::IsNullOrWhiteSpace([string]$declared.destination)) {
        throw "Empty FOMOD destination for source: $($declared.source)"
    }
    $declaredPath = Join-Path $stage ([string]$declared.source)
    if (-not (Test-Path -LiteralPath $declaredPath -PathType Leaf)) {
        throw "FOMOD source not found in package: $($declared.source)"
    }
}

if (Test-Path -LiteralPath $zip) {
    Remove-Item -LiteralPath $zip -Force
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$stageRoot = (Resolve-Path -LiteralPath $stage).Path.TrimEnd('\')
$stagePrefix = $stageRoot + '\'
$archive = [System.IO.Compression.ZipFile]::Open($zip, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    $files = Get-ChildItem -LiteralPath $stageRoot -Recurse -File | Sort-Object FullName
    foreach ($file in $files) {
        if (-not $file.FullName.StartsWith($stagePrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
            throw "Unexpected path outside staging directory: $($file.FullName)"
        }
        $entryName = $file.FullName.Substring($stagePrefix.Length).Replace('\', '/')
        if ($entryName.Contains('\')) {
            throw "Zip entry contains a backslash: $entryName"
        }
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive,
            $file.FullName,
            $entryName,
            [System.IO.Compression.CompressionLevel]::Optimal
        ) | Out-Null
    }
} finally {
    $archive.Dispose()
}

$check = [System.IO.Compression.ZipFile]::OpenRead($zip)
try {
    $entryNames = @($check.Entries | ForEach-Object { $_.FullName })
} finally {
    $check.Dispose()
}

$badEntries = @($entryNames | Where-Object { $_.Contains('\') })
if ($badEntries.Count -gt 0) {
    throw "Zip contains backslash paths: $($badEntries -join ', ')"
}
foreach ($requiredEntry in @('fomod/info.xml', 'fomod/ModuleConfig.xml', 'core/SKSE/Plugins/FasterShadowsCN.dll')) {
    if ($entryNames -notcontains $requiredEntry) {
        throw "Missing required zip entry: $requiredEntry"
    }
}

$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash
$size = (Get-Item -LiteralPath $zip).Length
Write-Host "Packaged: $zip"
Write-Host "Entries: $($entryNames.Count)"
Write-Host "Size: $size bytes"
Write-Host "SHA256: $hash"
