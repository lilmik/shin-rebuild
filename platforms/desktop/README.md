# Linux / macOS desktop port (0.3.37)

Uses SDL2, SDL2_mixer and the shared OpenGL GPU presenter. Gameplay, maps, FLAC decoding, save unlock rules, three filters and opening artwork use the existing portable game code. This entry point shares behaviour with the Switch SDL host, not the Windows-specific audio/window backend.

## Linux

Debian/Ubuntu build dependencies: `build-essential cmake pkg-config libsdl2-dev libsdl2-mixer-dev`. Build: `cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release -DSHIN_FETCH_SDL=ON`, then `cmake --build build/linux --parallel 3 --target shin_portable`. Run `build/linux/platforms/desktop/SHIN --assets /path/to/assets`.

Run `bash platforms/desktop/build_appimage.sh` on x86_64 or aarch64 with the dependencies above, curl and squashfs-tools. CI uses native Ubuntu 24.04 runners. The AppImage includes static SDL2 and SDL2_mixer, and requires a compatible glibc, OpenGL 3.3 and system audio drivers. Use `--appimage-extract-and-run` on a system without FUSE.

## macOS Universal

Requires a Mac with Xcode Command Line Tools, CMake and network access for pinned SDL2 2.30.11 / SDL2_mixer 2.8.1 source archives. Run `bash platforms/desktop/build_macos.sh`. Both SDL dependencies and SHIN compile as `arm64;x86_64`; `lipo -verify_arch` checks the executable. Minimum deployment target: macOS 11.0. The application requests a macOS-compatible 3.2 core OpenGL context and GLSL 150.

Output is `build/macos-universal/platforms/desktop/SHIN.app`. The script includes the assets before signing the entire bundle ad hoc. No Apple notarization or Developer ID signature is provided. Both architectures require further gameplay testing.

## Assets and controls

Both packages include the runtime assets. For development, pass `--assets /path/to/assets`. Keep `RESOURCE.RES`, `RESOURCE/`, `bgm/`, `_inmm.ini`, and `overrides/` together.

Press F9 (Fn + F9 on some Macs) or the left shoulder button on an SDL controller to toggle the cheat menu. Up and Down select an option. Navigation skips disabled rows and includes Back. Press Enter or A to confirm or cycle the points per extra life. Left and Right also change the interval. Esc or B closes the dialog. Confirming the unlock option twice saves all stages and minigames. Transformations are disabled in stages 3 and 4.

Arrow keys move/select; Space attacks/flips/strikes; Enter confirms/pauses; F6 exits a minigame; F10 switches GPU nearest/linear/xBRZ; F11 toggles fullscreen; Esc returns from menus. Controllers use SDL mappings and the right trigger switches filters. macOS function keys may need Fn.

`--stage 1..7`, `--boss-stage 1..7` (10 of each weapon), `--fresh-start`, `--windowed`, `--frames N`, `--scene menu`, `--verify-assets`, `--help` are supported. Fresh starts and debug stage entries keep progress in memory and leave existing saves untouched. Settings and logs use SDL's per-user application directory; saves are not written beside the executable.

GPU is required for normal play. `SHIN_ALLOW_SOFTWARE_GPU=1` is an explicit software-renderer test override, not a hardware performance claim. No changes to Windows/Switch release packages are implied by this port.
