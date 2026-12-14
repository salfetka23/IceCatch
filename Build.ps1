param([string]$Engine="C:/Program Files/Epic Games/UE_5.8/Engine")
$ErrorActionPreference="Stop"
Push-Location $PSScriptRoot
try {
 $project = "$PSScriptRoot/IceCatch.uproject"
 foreach ($target in 'IceCatchEditor','IceCatch') {
  & "$Engine/Build/BatchFiles/Build.bat" $target Win64 Development "-Project=$project" -WaitMutex "-UBARootDir=$PSScriptRoot/Saved/UBA" -MaxParallelActions=5
  if ($LASTEXITCODE) {throw "Build failed for $target"}
 }
 & "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -run=cook -targetplatform=Windows -Map=/Engine/Maps/Entry -unattended -NoSound -nosplash -SkipZenStore -NoZenAutoLaunch -ddc=InstalledNoZenLocalFallback -stdout
 if ($LASTEXITCODE) {throw "Cook failed"}
 & "$Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -nocompileeditor -skipcook -SkipZenStore -stage -pak -archive "-archivedirectory=$PSScriptRoot/Builds" -unattended -utf8output
 if ($LASTEXITCODE) {throw "Staging failed"}
} finally { Pop-Location }
