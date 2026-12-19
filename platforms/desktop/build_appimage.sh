#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
arch=$(uname -m)
case "$arch" in
  x86_64) digest=617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46 ;;
  aarch64) digest=9a72a744d221576c9347ec074243acc5c3c7568896b12714e0e82e9f0bf47900 ;;
  *) echo "Unsupported architecture: $arch" >&2; exit 1 ;;
esac
build="build/linux-$arch"
mkdir -p "$build" dist
app=$(mktemp -d "$build/AppDir.XXXXXX")
cmake -S . -B "$build" -DSHIN_FETCH_SDL=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --parallel 3 --target shin_portable
mkdir -p "$app/usr/bin" "$app/usr/share/licenses/shin"
cp "$build/platforms/desktop/SHIN" "$app/usr/bin/"
cp -R assets "$app/usr/bin/"
cp LICENSE THIRD_PARTY.md src/graphics/gpu/xbrz-freescale.glsl "$app/usr/share/licenses/shin/"
cp "$build/_deps/sdl2-src/LICENSE.txt" "$app/usr/share/licenses/shin/SDL2.txt"
cp "$build/_deps/sdl2_mixer-src/LICENSE.txt" "$app/usr/share/licenses/shin/SDL2_mixer.txt"
cp platforms/desktop/AppIcon.png "$app/shin.png"
ln -s shin.png "$app/.DirIcon"
cat > "$app/shin.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=蜡笔小新1-重构版
Exec=SHIN
Icon=shin
Categories=Game;
Terminal=false
EOF
cat > "$app/AppRun" <<'EOF'
#!/bin/sh
exec "$(dirname "$0")/usr/bin/SHIN" "$@"
EOF
chmod +x "$app/AppRun"
ldd "$app/usr/bin/SHIN" | tee "$build/ldd.txt"
if grep -Eq 'not found|libSDL2' "$build/ldd.txt"; then exit 1; fi
runtime="$build/runtime"
curl -fLsS --retry 4 "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-$arch" -o "$runtime"
echo "$digest  $runtime" | sha256sum -c -
mksquashfs "$app" "$build/image.sqfs" -noappend -all-root -no-progress -comp gzip
out="dist/SHIN_Linux_0.3.37-$arch.AppImage"
cat "$runtime" "$build/image.sqfs" > "$out"
chmod +x "$out"
"$out" --appimage-extract-and-run --help
"$out" --appimage-extract-and-run --verify-assets
