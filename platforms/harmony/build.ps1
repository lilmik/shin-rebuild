param([string]$Assets="",[string]$Hvigor="hvigorw")
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
if (-not (Get-Command $Hvigor -ErrorAction SilentlyContinue)) { throw 'Install DevEco Studio / HarmonyOS SDK, then supply -Hvigor path/to/hvigorw.bat. Configure the Huawei debug signature in DevEco before installing on a device.' }
if ($Assets) { python "$root/tools/prepare_mobile.py" --platform harmony --assets $Assets }
else { python "$root/tools/prepare_mobile.py" --platform harmony }
if ($LASTEXITCODE) { throw 'Asset preparation failed' }
Push-Location $PSScriptRoot
try { & $Hvigor --mode module -p product=default -p buildMode=debug assembleHap; if ($LASTEXITCODE) { throw 'HarmonyOS build failed' } }
finally { Pop-Location }
