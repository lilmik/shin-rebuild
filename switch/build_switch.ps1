param([string]$Assets="$PSScriptRoot/../assets",[switch]$Rebuild)
$ErrorActionPreference='Stop'
$switchRoot=$PSScriptRoot
$srcRoot=(Resolve-Path -LiteralPath (Join-Path $switchRoot '../src')).Path
$assetRoot=(Resolve-Path -LiteralPath $Assets).Path
$romAssets=Join-Path $switchRoot 'romfs/assets'
New-Item -ItemType Directory -Force $romAssets|Out-Null
foreach($name in @('RESOURCE.RES','_inmm.ini','RESOURCE','bgm')){Copy-Item -LiteralPath (Join-Path $assetRoot $name) -Destination $romAssets -Recurse -Force}
# Optional manually edited overlays remain external to the original RESOURCE.RES.
$overlays=Join-Path $assetRoot 'overrides'
if(Test-Path -LiteralPath $overlays){Copy-Item -LiteralPath $overlays -Destination $romAssets -Recurse -Force}
# Drop obsolete lossy music from previous staging runs, never from source assets.
$stagedBgm=Join-Path $romAssets 'bgm'
if(Test-Path -LiteralPath $stagedBgm){
 $resolvedBgm=(Resolve-Path -LiteralPath $stagedBgm).Path
 if($resolvedBgm -ne [IO.Path]::GetFullPath($stagedBgm)){throw 'Unexpected staged music path'}
 Get-ChildItem -LiteralPath $resolvedBgm -Filter '*.mp3' -File | Remove-Item
}
# Synchronize audio formats with the chosen source; WAV and FLAC tests are independent.
foreach($folder in @('bgm','RESOURCE')){
 $audioDir=Join-Path $romAssets $folder
 $sourceDir=Join-Path $assetRoot $folder
 if(Test-Path -LiteralPath $audioDir){Get-ChildItem -LiteralPath $audioDir -File | Where-Object {$_.Extension -in @('.wav','.flac','.mp3')} | ForEach-Object {
  if(!(Test-Path -LiteralPath (Join-Path $sourceDir $_.Name))){Remove-Item -LiteralPath $_.FullName}
 }}
}
$forceRebuild=if($Rebuild){'1'}else{'0'}
docker run --rm -e "SHIN_FORCE_REBUILD=$forceRebuild" --mount "type=bind,source=$switchRoot,target=/work/shin_rebuild/switch" --mount "type=bind,source=$srcRoot,target=/work/shin_rebuild/src,readonly" -w /work/shin_rebuild/switch devkitpro/devkita64@sha256:1fc388c3a0d34bd2045a6dadcb1020e069d5f876a187fd705de14b4440c00282 bash -lc 'set -e; export PATH=/opt/devkitpro/portlibs/switch/bin:$PATH; if [ "$SHIN_FORCE_REBUILD" = 1 ]; then make -B -j4; else make -j4; fi; make -j4 CONFIG_JSON=npdm.json; mkdir -p package/exefs package/control dist; cp SHIN_MVP.nso package/exefs/main; cp SHIN_MVP.npdm package/exefs/main.npdm; cp SHIN_MVP.nacp package/control/control.nacp; cp icon.jpg package/control/icon_AmericanEnglish.dat; mv SHIN_MVP.nsp SHIN_MVP.exefs.pfs0'
if($LASTEXITCODE -ne 0){throw 'Switch compilation failed'}
python (Join-Path $switchRoot 'verify_build.py')
if($LASTEXITCODE -ne 0){throw 'Switch binary verification failed'}
