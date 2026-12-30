#requires -Version 5.1
# Called by BuildWindows.ps1 on an unplayed UAT archive.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Stage, [Parameter(Mandatory)][string]$Engine,
      [Parameter(Mandatory)][string]$Output)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = Split-Path -Parent $PSScriptRoot
$versionLine = Get-Content -LiteralPath "$root/unreal/Config/DefaultGame.ini" | Where-Object { $_ -match '^ProjectVersion=' }
if ($versionLine -notmatch '^ProjectVersion=(\d+\.\d+\.\d+)$') { throw 'Invalid project version.' }
$version = $Matches[1]
$name = "LUCID-Bay-City-$version-Windows-x64"
$stageRoot = (Get-Item -LiteralPath $Stage).FullName
if (Test-Path -LiteralPath $Output) { throw "Use a new output folder. Already exists: $Output" }
$game = Join-Path $Output $name
function Assert-File([string]$Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf) -or (Get-Item -LiteralPath $Path).Length -eq 0) {
        throw "Missing or empty runtime file: $Path"
    }
}
foreach ($file in @('LUCID.exe','LUCID/Binaries/Win64/LUCID-Win64-Shipping.exe',
                     'Engine/Extras/Redist/en-us/vc_redist.x64.exe','LUCID/Content/Paks/global.utoc',
                     'LUCID/Content/Paks/global.ucas')) { Assert-File "$stageRoot/$file" }
foreach ($suffix in @('pak','utoc','ucas')) {
    $found = @(Get-ChildItem -LiteralPath "$stageRoot/LUCID/Content/Paks" -File -Filter "LUCID-*.$suffix")
    if (!$found.Count) { throw "Missing cooked LUCID $suffix file." }
    foreach ($part in $found) { Assert-File $part.FullName }
}
$manifest = @(Get-ChildItem -LiteralPath $stageRoot -File -Filter 'Manifest_UFSFiles_*.txt')
if ($manifest.Count -ne 1) { throw 'Missing Windows cook manifest.' }
$paths = @{}
foreach ($line in Get-Content -LiteralPath $manifest[0].FullName) {
    $entry = $line.Split([char]9)[0].Replace('\','/') -replace '^\./',''
    if ($entry -match '^LUCID/(Saved|Source|Tools|Content/Developers)/') { throw "Unwanted cook data: $entry" }
    $paths[$entry] = $true
}
$expected = @('BayCity_04/EastMarket.umap','Survey/depths.bin','Survey/shelters.bin','Survey/Residents.bin')
foreach ($i in 0..6) { $expected += "Survey/Guide/$i.jpg" }
foreach ($asset in $expected) {
    if (!$paths.ContainsKey("LUCID/Content/$asset")) { throw "Cook missed $asset." }
}
# Keep the bootstrap, shipped modules, dependency DLLs, redistributables and IoStore containers.
# UAT records, development files and player data never enter the player ZIP.
[void][IO.Directory]::CreateDirectory("$game/Notices")
foreach ($item in Get-ChildItem -LiteralPath $stageRoot -File -Recurse -Force) {
    $rel = $item.FullName.Substring($stageRoot.Length+1).Replace('\','/')
    if ($rel -match '^(Manifest_.*\.txt|NOTICES\.txt|UECommandLine\.txt)$') { continue }
    if ($rel -match '(^|/)(Saved|Intermediate|Source|DerivedDataCache|Developers|Screenshots)/|\.(pdb|map|log|obj|cpp|h|ipdb|iobj|uproject|sln|lib|exp)$') {
        throw "Review unexpected files in the stage: $rel"
    }
    if ($rel -notmatch '^(Engine/|LUCID/|LUCID\.exe$|[^/]+\.dll$)') { throw "Review new runtime dependency: $rel" }
    $target = Join-Path $game $rel
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
    [IO.File]::Copy($item.FullName,$target)
}
[void][IO.Directory]::CreateDirectory("$game/LUCID/Content/Splash")
Copy-Item -LiteralPath "$root/unreal/Content/Splash/Splash.bmp" -Destination "$game/LUCID/Content/Splash/Splash.bmp" -Force
Copy-Item -LiteralPath "$root/release/Windows/Compatibility.cmd","$root/release/Windows/PLAY.txt" -Destination $game
Copy-Item -LiteralPath "$root/LICENSE" -Destination "$game/Notices/LUCID-LICENSE.txt"
$licenses = "$Engine/Source/ThirdParty/Licenses"
Assert-File "$licenses/NOTICES.txt"
Copy-Item -LiteralPath "$licenses/NOTICES.txt" -Destination "$game/Notices/"
[IO.Compression.ZipFile]::CreateFromDirectory($licenses,"$game/Notices/UnrealThirdParty.zip")
$utf8 = New-Object System.Text.UTF8Encoding($false)
foreach ($doc in @('TERMS.txt','Credits.md')) {
    $content = [IO.File]::ReadAllText("$root/release/$doc").Replace('Linux','Windows').Replace('UnrealThirdParty.tar.gz','UnrealThirdParty.zip')
    if (!$content.Contains($version)) { throw "Update the version in $doc." }
    $dest = if ($doc -eq 'Credits.md') { "$game/Notices/$doc" } else { "$game/$doc" }
    [IO.File]::WriteAllText($dest,$content,$utf8)
}
# Compress once and check every entry against the source before naming the result.
$partial = "$Output/$name.partial"
$zip = "$Output/$name.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($game,$partial,[IO.Compression.CompressionLevel]::Optimal,$true)
$archive = [IO.Compression.ZipFile]::OpenRead($partial)
try {
    $seen = 0
    foreach ($entry in $archive.Entries) {
        if (!$entry.Name) { continue }
        $path = Join-Path $Output $entry.FullName
        $stream = $entry.Open()
        try { $digest = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
        finally { $stream.Dispose() }
        if ($digest -ne (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash) { throw "Corrupt archive entry: $path" }
        $seen++
    }
    if ($seen -ne @(Get-ChildItem -LiteralPath $game -File -Force -Recurse).Count) { throw 'Incomplete player archive.' }
}
finally { $archive.Dispose() }
[IO.File]::Move($partial,$zip)
$sha = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$zip.sha256","$sha  $name.zip" + [Environment]::NewLine,$utf8)
Write-Host "Verified archive: $zip"
