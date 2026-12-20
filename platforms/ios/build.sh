#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${SHIN_IOS_TEAM:?Set your Apple development team ID}"
: "${SHIN_IOS_DEVICE:?Set your paired iPhone or iPad UDID}"
mkdir -p build/ios/icons
for scale in 2 3; do
 n=$((60*scale))
 sips -z "$n" "$n" platforms/desktop/AppIcon.png --out "build/ios/icons/Icon60@${scale}x.png" >/dev/null
done
cmake -S . -B build/ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DCMAKE_OSX_ARCHITECTURES=arm64 \
 -DSHIN_FETCH_SDL=ON -DSHIN_IOS_TEAM="$SHIN_IOS_TEAM" "$@"
xcodebuild -project build/ios/shin_reconstruction.xcodeproj -scheme shin_portable \
 -configuration Release -destination "id=$SHIN_IOS_DEVICE" -allowProvisioningUpdates -jobs 6 build
app=build/ios/platforms/desktop/Release-iphoneos/SHIN.app
test -s "$app/assets/RESOURCE.RES"
test -s "$app/Icon60@2x.png"
diff -qr assets "$app/assets"
codesign --verify --deep --strict "$app"
mkdir -p build/dist
stage=$(mktemp -d "$PWD/build/ios/package.XXXXXX")
mkdir "$stage/Payload"
ditto "$app" "$stage/Payload/SHIN.app"
ditto -c -k --norsrc --keepParent "$stage/Payload" build/dist/SHIN_iOS_0.3.39_arm64_development.ipa

# Public releases must exclude the device list and development signature.
public=$(mktemp -d "$PWD/build/ios/public.XXXXXX")
bundle="$public/Payload/SHIN.app"
mkdir -p "$bundle"
cp "$app"/{SHIN,Info.plist,PkgInfo,LICENSE,THIRD_PARTY.md,Icon60*.png} "$bundle/"
ditto "$app/assets" "$bundle/assets"
codesign --remove-signature "$bundle/SHIN"
if codesign -d "$bundle/SHIN" 2>/dev/null; then exit 1; fi
ditto -c -k --norsrc --keepParent "$public/Payload" build/dist/SHIN_iOS_iPadOS_0.3.39_arm64_unsigned.ipa
