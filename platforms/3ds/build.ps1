$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
Push-Location $root
function Get-VerifiedTool($name, $url, $digest, $relativeExe, $exeDigest) {
    $target = "build/ctr/$name"
    $exe = Join-Path $target $relativeExe
    if (!(Test-Path -LiteralPath $exe)) {
        $archive = "$target.zip"
        Invoke-WebRequest -Uri $url -OutFile $archive
        if ((Get-FileHash -LiteralPath $archive).Hash -ne $digest) { throw "$name download checksum mismatch" }
        Expand-Archive -LiteralPath $archive -DestinationPath $target -Force
    }
    if ((Get-FileHash -LiteralPath $exe).Hash -ne $exeDigest) { throw "$name executable checksum mismatch" }
    return (Resolve-Path -LiteralPath $exe).Path
}

try {
    New-Item -ItemType Directory -Force -Path build/ctr | Out-Null
    $dsp = "build/ctr/OpenDSP"
    $commit = "5629b9108aa479180bc54d9f4a42cfa1466b4b59"
    if (!(Test-Path -LiteralPath $dsp)) {
        git init -q $dsp
        if ($LASTEXITCODE) { throw "OpenDSP repository setup failed" }
        git -C $dsp fetch --depth=1 https://github.com/Cellenseres/OpenDSP.git $commit
        if ($LASTEXITCODE) { throw "OpenDSP download failed" }
        git -C $dsp checkout --detach $commit
        if ($LASTEXITCODE) { throw "OpenDSP checkout failed" }
    }
    if ((git -C $dsp rev-parse HEAD) -ne $commit) { throw "Expected OpenDSP $commit in $dsp" }
    $makerom = Get-VerifiedTool "makerom" "https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-win_x86_64.zip" "88df4455e60556374e202d507f54ee03fac7493ec9554ab853157524b6d69db0" "makerom.exe" "4cf0431e7c0a4fa82c85863e9f9411b120d9d7b208cb2b9a074a28ae02d3a787"
    $banner = Get-VerifiedTool "bannertool" "https://github.com/carstene1ns/3ds-bannertool/releases/download/1.2.3/bannertool-1.2.3-windows.zip" "d0f277bd875e2ad411844378155d27afe124780fcccbd81d9a594e886e2dd3c4" "bannertool-1.2.3-windows/bannertool.exe" "2a3e0cfb57b51f4101f3c0af3e606d6d6062549fc2230bfe9753eb511983e2e7"
    python platforms/3ds/prepare.py
    if ($LASTEXITCODE) { throw "3DS staging failed" }
    $image = "devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5"
    docker run --rm -v "$root/src:/work/src:ro" -v "$root/platforms/3ds:/work/platforms/3ds:ro" -v "$root/build/ctr:/work/build/ctr" -w /work $image make -j4 -f platforms/3ds/Makefile package
    if ($LASTEXITCODE) { throw "3DS compilation failed" }
    Push-Location build/ctr
    try {
        & $banner makebanner -i banner.png -a banner.wav -o SHIN.bnr
        if ($LASTEXITCODE) { throw "3DS banner creation failed" }
        # First installable release. CIA's four-bit micro field cannot hold 36.
        & $makerom -f cia -o SHIN.cia -target t -exefslogo -rsf ../../platforms/3ds/shin.rsf -elf SHIN.elf -icon SHIN.smdh -banner SHIN.bnr -DAPP_ROMFS=romfs -ver 1
        if ($LASTEXITCODE) { throw "CIA packaging failed" }
    } finally {
        Pop-Location
    }
    python platforms/3ds/verify.py --cia
    if ($LASTEXITCODE) { throw "3DS package verification failed" }
    foreach ($ext in "3dsx","cia") {
        Copy-Item -LiteralPath "build/ctr/SHIN.$ext" -Destination "../SHIN_3DS_0.3.36.$ext"
    }
} finally {
    Pop-Location
}
