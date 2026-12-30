#requires -Version 5.1
[CmdletBinding()]
param([string]$EngineRoot = $env:UE_ROOT, [switch]$CheckOnly, [switch]$Review)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'unreal/LUCID.uproject'
$version = (Get-Content -LiteralPath $project -Raw | ConvertFrom-Json).EngineAssociation
$required = @('unreal/Build/Windows/Application.ico','unreal/Source/LUCID.Target.cs',
    'unreal/Content/BayCity_04/EastMarket.umap','unreal/Content/Survey/Residents.bin',
    'unreal/Content/Survey/depths.bin','unreal/Content/Survey/shelters.bin',
    'unreal/Content/Splash/Splash.bmp','scripts/PackageWindows.ps1','release/Windows/Compatibility.cmd',
    'release/Windows/PLAY.txt','release/TERMS.txt','release/Credits.md','LICENSE')
foreach ($i in 0..6) { $required += "unreal/Content/Survey/Guide/$i.jpg" }
foreach ($item in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $root $item) -PathType Leaf)) { throw "Missing $item. Extract the complete kit." }
}
Write-Host "Bay City source and game data found for Unreal $version."
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT -or ![Environment]::Is64BitOperatingSystem) {
    throw 'A 64-bit Windows build host is required. The source kit cannot produce an exe on this host.'
}
if (!$EngineRoot) {
    $key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version"
    $EngineRoot = Get-ItemPropertyValue -LiteralPath $key -Name InstalledDirectory -ErrorAction SilentlyContinue
    if (!$EngineRoot) {
        $EngineRoot = Join-Path $env:ProgramFiles "Epic Games/UE_$version"
    }
}
$engine = Join-Path $EngineRoot 'Engine'
foreach ($file in @('Build/Build.version','Build/BatchFiles/Build.bat','Build/BatchFiles/RunUAT.bat',
                    'Binaries/Win64/UnrealEditor-Cmd.exe','Extras/Redist/en-us/vc_redist.x64.exe')) {
    if (!(Test-Path -LiteralPath (Join-Path $engine $file))) {
        throw "Missing $file in $engine. Install Unreal Engine $version with Windows support or set UE_ROOT to its folder."
    }
}
$actual = Get-Content -LiteralPath "$engine/Build/Build.version" -Raw | ConvertFrom-Json
if ("$($actual.MajorVersion).$($actual.MinorVersion)" -ne $version) { throw "Use Unreal Engine $version for these assets." }
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (Test-Path -LiteralPath $vswhere) {
    $vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Install the Visual Studio C++ x64 tools and Windows SDK described in WINDOWS.md.' }
    Write-Host "C++ tools: $vs"
}
$build = Join-Path $engine 'Build/BatchFiles/Build.bat'
$uat = Join-Path $engine 'Build/BatchFiles/RunUAT.bat'
Write-Host "Engine: $engine"
if ($CheckOnly) { Write-Host 'Preflight complete. UnrealBuildTool validates compiler and SDK versions during the build.'; return }

# Each run gets its own archive and output, even if the previous release is in use.
$id = (Get-Date -Format 'yyyyMMdd-HHmmss') + "-$PID"
$work = Join-Path $root "build/win/$id"
$archive = Join-Path $work 'stage'
$output = Join-Path $root "dist/$id"
[void][IO.Directory]::CreateDirectory($work)
Push-Location -LiteralPath $root
try {
    Write-Host 'Building the editor module for the city cook...'
    & $build LUCIDEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
    if ($LASTEXITCODE -ne 0) { throw "Editor build failed ($LASTEXITCODE). See the UnrealBuildTool log above." }
    if ($Review) {
        # Render real input and UI with an isolated profile, once per targeted renderer.
        foreach ($rhi in @('dx12','dx11')) {
            Write-Host "Checking city interactions on $rhi..."
            $log = Join-Path $work "review-$rhi.log"
            $options = @(('"' + $project + '"'), '/Game/BayCity_04/EastMarket', '-game', "-$rhi",
                '-windowed','-ResX=1280','-ResY=720','-NoTextureStreaming','-NoSplash','-RenderOffscreen',
                '-UseFixedTimeStep','-fps=30','-FrontReview','-NoScreenMessages','-NoSound','-unattended',
                '-ini:Engine:[DevOptions.Shaders]:bAllowAsynchronousShaderCompiling=False', ('-abslog="' + $log + '"'))
            $run = Start-Process -FilePath "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -PassThru -Wait
            if ($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $log) -or
                !(Select-String -LiteralPath $log -SimpleMatch 'LUCID FRONT PASS' -Quiet)) {
                throw "City review failed on $rhi. See $log"
            }
        }
    }
    Write-Host 'Compiling Shipping and cooking DirectX 12 and DirectX 11 game data...'
    & $uat BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Shipping -build -cook -map=/Game/BayCity_04/EastMarket -stage -pak -iostore -compressed -prereqs -archive -nodebuginfo "-archivedirectory=$archive"
    if ($LASTEXITCODE -ne 0) { throw "Packaging failed ($LASTEXITCODE). See the AutomationTool log above." }
    $games = @(Get-ChildItem -LiteralPath $archive -Recurse -File -Filter LUCID.exe)
    if ($games.Count -ne 1) { throw "Expected one staged LUCID.exe in $archive." }
    & "$PSScriptRoot/PackageWindows.ps1" -Stage $games[0].DirectoryName -Engine $engine -Output $output
    Write-Host "Ready for a Windows play check. Open $output"
}
finally { Pop-Location }
