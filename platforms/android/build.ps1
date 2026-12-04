param([string]$Assets="",[string]$JavaHome="")
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
if ($JavaHome) { $env:JAVA_HOME=$JavaHome }
elseif (-not $env:JAVA_HOME -and (Test-Path 'C:/Program Files/Android/Android Studio/jbr')) { $env:JAVA_HOME='C:/Program Files/Android/Android Studio/jbr' }
if ($Assets) { python "$root/tools/prepare_mobile.py" --platform android --assets $Assets }
else { python "$root/tools/prepare_mobile.py" --platform android }
if ($LASTEXITCODE) { throw 'Asset preparation failed' }
& "$PSScriptRoot/gradlew.bat" -p $PSScriptRoot :app:assembleRelease --console=plain
if ($LASTEXITCODE) { throw 'Android build failed' }
Copy-Item "$PSScriptRoot/app/build/outputs/apk/release/app-release.apk" "$root/../SHIN_Android_0.3.34-arm64.apk"
