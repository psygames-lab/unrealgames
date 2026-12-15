param([string]$Engine = 'D:\Unreal\UE_5.9', [switch]$BuildOnly, [switch]$Editor, [switch]$Package)
$ErrorActionPreference = 'Stop'
$project = Join-Path $PSScriptRoot 'Rift.uproject'
$plugin = Join-Path $PSScriptRoot 'Plugins\PsyUnreal'
if (!(Test-Path -LiteralPath "$plugin\PsyUnreal.uplugin")) {
    $sdk = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..\..\psyunreal").Path
    if (!(Test-Path "$sdk\PsyUnreal.uplugin")) { throw 'Place psyunreal beside unrealgames.' }
    New-Item -ItemType Directory -Path "$PSScriptRoot\Plugins" -Force | Out-Null
    New-Item -ItemType Junction -Path $plugin -Target $sdk | Out-Null
}
$localSdk = "$PSScriptRoot\..\..\..\.local\UE-SDKs"
if (!$env:UE_SDKS_ROOT -and (Test-Path "$localSdk\HostWin64")) { $env:UE_SDKS_ROOT = (Resolve-Path $localSdk).Path }
& "$Engine\Engine\Build\BatchFiles\Build.bat" RiftEditor Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=2 -NoHotReloadFromIDE -NoUBA
if ($LASTEXITCODE -ne 0) { throw 'Rift build failed' }
if ($Package) {
    & "$Engine\Engine\Build\BatchFiles\Build.bat" Rift Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=2 -NoUBA
    if ($LASTEXITCODE -ne 0) { throw 'Rift game build failed' }
    & "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -platform=Win64 -clientconfig=Development `
        -nop4 -utf8output -unattended -nocompileeditor -skipbuildeditor -skipiostore -nodebuginfo -cook -map=/Engine/Maps/Entry `
        '-AdditionalCookerOptions=-corelimit=4 -NoSound' -stage -pak -package -archive "-archivedirectory=$PSScriptRoot\dist"
    if ($LASTEXITCODE -ne 0) { throw 'Rift packaging failed' }
    $bridge = "$PSScriptRoot\..\..\..\psybridge\dist\PsyBridge"
    if (Test-Path -LiteralPath "$bridge\PsyBridge.exe") {
        foreach ($target in 'Saved\StagedBuilds\Windows', 'dist\Windows') {
            Copy-Item -LiteralPath $bridge -Destination "$PSScriptRoot\$target" -Recurse -Force
        }
    }
} elseif (!$BuildOnly) {
    $options = @('"' + $project + '"')
    if (!$Editor) { $options += '-game -windowed -ResX=1440 -ResY=810 -NoSplash -NoLiveCoding -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' }
    Start-Process "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $options
}
